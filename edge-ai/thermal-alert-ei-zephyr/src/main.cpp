/*
 * Industrial Predictive Thermal Runaway Guard - Edge AI Firmware
 * Board: Raspberry Pi Pico 2 W (RP2350 Cortex-M33)
 * Framework: Zephyr RTOS + Edge Impulse TinyML
 */

// --- Zephyr RTOS includes ---
#include <zephyr/kernel.h>
#include <zephyr/sys/util.h>
#include <string.h>
#include <zephyr/usb/usb_device.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/device.h>
#include <zephyr/sys/printk.h>
#include <zephyr/logging/log.h>

// --- Project drivers ---
#include "encoder_sim.h"
#include "actuators.h"

// --- Edge Impulse SDK includes ---
#include "edge-impulse-sdk/classifier/ei_run_classifier.h"

LOG_MODULE_REGISTER(main, LOG_LEVEL_INF);

// Sampling parameters (20 Hz -> 50ms period)
#define SAMPLING_RATE_HZ            20
#define SAMPLING_PERIOD_MS          (1000 / SAMPLING_RATE_HZ)

// Sliding window parameters: Run AI inference every 4 new samples (every 200 ms)
#define SLIDE_SAMPLES               4

// Compile-time check for expected 3 sensor axes (temperature, dT_dt, thermal_energy)
#if EI_CLASSIFIER_RAW_SAMPLES_PER_FRAME != 3
#error "Expected 3 sensor axes: temperature, dT_dt, thermal_energy."
#endif

#define NUM_SAMPLES_PER_INFERENCE   (EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE / EI_CLASSIFIER_RAW_SAMPLES_PER_FRAME)

// Rolling buffer to hold features for one inference window (20 samples * 3 axes = 60 floats)
static float features_buffer[EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE];

// Assert USB CDC-ACM console
BUILD_ASSERT(DT_NODE_HAS_COMPAT(DT_CHOSEN(zephyr_console), zephyr_cdc_acm_uart),
             "Console device is not ACM CDC UART device");

const struct device *uart = DEVICE_DT_GET(DT_CHOSEN(zephyr_console));

// Callback function to provide raw features to Edge Impulse SDK
static int raw_feature_get_data(size_t offset, size_t length, float *out_ptr)
{
    memcpy(out_ptr, features_buffer + offset, length * sizeof(float));
    return 0;
}

int main(void)
{
    int ret;
    uint32_t dtr = 0;
    thermal_state_t state;

    // 1. Initialize USB Serial Console
    if (usb_enable(NULL) != 0) {
        return 0;
    }

    while (!dtr) {
        uart_line_ctrl_get(uart, UART_LINE_CTRL_DTR, &dtr);
        k_sleep(K_MSEC(100));
    }
    k_sleep(K_MSEC(200));

    printk("\n\033[1;36m==============================================================\033[0m\n");
    printk("\033[1;36m  Industrial Predictive Thermal Runaway Guard (Edge AI)       \033[0m\n");
    printk("\033[1;36m  Board: Raspberry Pi Pico 2 W (RP2350 Cortex-M33)           \033[0m\n");
    printk("\033[1;36m  RTOS:  Zephyr RTOS v3.7+ | TinyML: Edge Impulse EON (int8) \033[0m\n");
    printk("\033[1;36m==============================================================\033[0m\n\n");

    // 2. Initialize Encoder Simulator & Actuators
    ret = encoder_sim_init();
    if (ret < 0) {
        LOG_ERR("Failed to initialize encoder simulator: %d", ret);
        return ret;
    }

    ret = actuators_init();
    if (ret < 0) {
        LOG_ERR("Failed to initialize actuators: %d", ret);
        return ret;
    }

    printk("[+] Hardware drivers & Actuators ready.\n");
    printk("[+] Model Window: %d samples (%d ms) | Slide: %d samples (%d ms)\n",
           NUM_SAMPLES_PER_INFERENCE, (int)(NUM_SAMPLES_PER_INFERENCE * SAMPLING_PERIOD_MS),
           SLIDE_SAMPLES, (int)(SLIDE_SAMPLES * SAMPLING_PERIOD_MS));
    printk("[+] Starting continuous real-time predictive inference loop...\n\n");

    // Pre-fill buffer with initial ambient baseline (25.0 °C)
    for (size_t i = 0; i < NUM_SAMPLES_PER_INFERENCE; i++) {
        features_buffer[i * 3 + 0] = 25.0f; // temperature
        features_buffer[i * 3 + 1] = 0.0f;  // dT_dt
        features_buffer[i * 3 + 2] = 0.0f;  // thermal_energy
    }

    size_t new_samples_since_inference = 0;
    signal_t signal;
    signal.total_length = EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE;
    signal.get_data = &raw_feature_get_data;
    ei_impulse_result_t result = { 0 };

    // Industrial State Machine & Hysteresis variables
    alert_level_t current_ai_state = ALERT_LEVEL_NORMAL;
    int runaway_confirm_count = 0;

    while (1) {
        int64_t loop_start = k_uptime_get();

        // 1. Read current thermal physical state
        encoder_sim_update(&state);
        actuators_process_tick();

        // 1.5 Instant 0ms Emergency Reset Button check
        if (encoder_sim_check_reset_event()) {
            for (size_t i = 0; i < NUM_SAMPLES_PER_INFERENCE; i++) {
                features_buffer[i * 3 + 0] = 25.0f;
                features_buffer[i * 3 + 1] = 0.0f;
                features_buffer[i * 3 + 2] = 0.0f;
            }
            runaway_confirm_count = 0;
            current_ai_state = ALERT_LEVEL_NORMAL;
            actuators_set_alert(ALERT_LEVEL_NORMAL);
            printk("\033[1;35m>>> [RESET BUTTON PRESSED] Instant System Reset to 25.0°C! <<<\033[0m\n");
        }

        // 2. Shift buffer by 1 sample and append the newest reading
        memmove(features_buffer,
                features_buffer + 3,
                (EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE - 3) * sizeof(float));

        size_t last_idx = (NUM_SAMPLES_PER_INFERENCE - 1) * 3;
        features_buffer[last_idx + 0] = state.temperature;
        features_buffer[last_idx + 1] = state.dT_dt;
        features_buffer[last_idx + 2] = state.thermal_energy;

        new_samples_since_inference++;

        // 3. Trigger Edge AI inference every SLIDE_SAMPLES (200 ms)
        if (new_samples_since_inference >= SLIDE_SAMPLES) {
            new_samples_since_inference = 0;

            EI_IMPULSE_ERROR res = run_classifier(&signal, &result, false);
            if (res == EI_IMPULSE_OK) {
                float prob_normal = 0.0f;
                float prob_load = 0.0f;
                float prob_runaway = 0.0f;

                for (size_t ix = 0; ix < EI_CLASSIFIER_LABEL_COUNT; ix++) {
                    if (strcmp(result.classification[ix].label, "normal") == 0) {
                        prob_normal = result.classification[ix].value;
                    } else if (strcmp(result.classification[ix].label, "load_heating") == 0) {
                        prob_load = result.classification[ix].value;
                    } else if (strcmp(result.classification[ix].label, "runaway") == 0) {
                        prob_runaway = result.classification[ix].value;
                    }
                }

                // 4. Industrial Temporal Filtering & Hysteresis Logic
                if (prob_runaway > 0.55f) {
                    runaway_confirm_count++;
                } else {
                    if (runaway_confirm_count > 0) runaway_confirm_count--;
                }

                // Decision Boundary:
                // - Emergency Runaway: Confirmed across 2 consecutive frames OR high temperature/derivative
                // - Load Heating: Sustained moderate temperature or load probability
                // - Normal: Ambient range and low probability of fault
                if (runaway_confirm_count >= 2 || (prob_runaway > 0.70f && state.temperature > 50.0f) || (state.temperature > 85.0f && state.dT_dt > 5.0f)) {
                    current_ai_state = ALERT_LEVEL_RUNAWAY;
                } else if (current_ai_state == ALERT_LEVEL_RUNAWAY && state.temperature > 65.0f) {
                    // Hysteresis: Keep emergency cooling active while temperature is still critical (>65°C)
                    current_ai_state = ALERT_LEVEL_RUNAWAY;
                } else if (prob_load > 0.45f || state.temperature > 35.0f) {
                    current_ai_state = ALERT_LEVEL_LOAD_HEATING;
                } else {
                    current_ai_state = ALERT_LEVEL_NORMAL;
                }

                // Apply to hardware actuators
                actuators_set_alert(current_ai_state);

                // 5. Formatted Live Telemetry Printout
                if (current_ai_state == ALERT_LEVEL_RUNAWAY) {
                    printk("\033[1;31m[AI: THERMAL RUNAWAY %3.0f%%]\033[0m Temp: \033[1;31m%5.1f°C\033[0m | Rate: %+5.1f°C/s | Fan: \033[1;31m100%% (ROAR)\033[0m | Siren: ON  | DSP: %dms | NN: %dms\n",
                           (double)(prob_runaway * 100.0f),
                           (double)state.temperature,
                           (double)state.dT_dt,
                           result.timing.dsp,
                           result.timing.classification);
                } else if (current_ai_state == ALERT_LEVEL_LOAD_HEATING) {
                    printk("\033[1;33m[AI: LOAD HEATING    %3.0f%%]\033[0m Temp: \033[1;33m%5.1f°C\033[0m | Rate: %+5.1f°C/s | Fan: \033[1;33m 40%% (LOW) \033[0m | Siren: OFF | DSP: %dms | NN: %dms\n",
                           (double)(prob_load * 100.0f),
                           (double)state.temperature,
                           (double)state.dT_dt,
                           result.timing.dsp,
                           result.timing.classification);
                } else {
                    printk("\033[1;32m[AI: NORMAL OPTIMAL  %3.0f%%]\033[0m Temp: \033[1;32m%5.1f°C\033[0m | Rate: %+5.1f°C/s | Fan: \033[1;32m OFF       \033[0m | Siren: OFF | DSP: %dms | NN: %dms\n",
                           (double)(prob_normal * 100.0f),
                           (double)state.temperature,
                           (double)state.dT_dt,
                           result.timing.dsp,
                           result.timing.classification);
                }
            }
        }

        int64_t elapsed = k_uptime_get() - loop_start;
        if (elapsed < SAMPLING_PERIOD_MS) {
            k_msleep(SAMPLING_PERIOD_MS - elapsed);
        }
    }

    return 0;
}
