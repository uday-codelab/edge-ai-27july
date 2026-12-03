/*
 * Seismic Wave & Earthquake Motion Guard - Edge AI Firmware
 * Board: Raspberry Pi Pico 2 W (RP2350 Cortex-M33)
 * Framework: Zephyr RTOS + Edge Impulse TinyML (Spectral Analysis + Quantized INT8 NN)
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
#include "seismic_sensor.h"
#include "seismic_actuators.h"

// --- Edge Impulse SDK includes ---
#include "edge-impulse-sdk/classifier/ei_run_classifier.h"

LOG_MODULE_REGISTER(main, LOG_LEVEL_INF);

// Sampling parameters (50 Hz -> 20ms period)
#define SAMPLING_RATE_HZ            50
#define SAMPLING_PERIOD_MS          (1000 / SAMPLING_RATE_HZ)

// Sliding window parameters: Run AI inference every 10 new samples (every 200 ms)
#define SLIDE_SAMPLES               10

// Compile-time check for expected 5 sensor axes (ax, ay, az, amag, sensitivity)
#if EI_CLASSIFIER_RAW_SAMPLES_PER_FRAME != 5
#error "Expected 5 sensor axes: ax, ay, az, amag, sensitivity."
#endif

#define NUM_SAMPLES_PER_INFERENCE   (EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE / EI_CLASSIFIER_RAW_SAMPLES_PER_FRAME)

// Rolling buffer to hold features for one inference window (50 samples * 5 axes = 250 floats)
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
    seismic_reading_t reading;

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
    printk("\033[1;36m  Seismic Wave & Earthquake Motion Guard (Edge AI TinyML)     \033[0m\n");
    printk("\033[1;36m  Board: Raspberry Pi Pico 2 W (RP2350 Cortex-M33)           \033[0m\n");
    printk("\033[1;36m  Sensors: MPU-6050 (50Hz) + ADC0 Potentiometer (Richter Dial)\033[0m\n");
    printk("\033[1;36m  RTOS: Zephyr RTOS v3.7+ | TinyML: Edge Impulse EON (INT8)  \033[0m\n");
    printk("\033[1;36m==============================================================\033[0m\n\n");

    // 2. Initialize Sensors & Actuators
    ret = seismic_sensor_init();
    if (ret < 0) {
        LOG_ERR("Failed to initialize seismic sensor: %d", ret);
        return ret;
    }

    ret = seismic_actuators_init();
    if (ret < 0) {
        LOG_ERR("Failed to initialize seismic actuators: %d", ret);
        return ret;
    }

    printk("[+] Hardware Drivers, MPU-6050 & ADC Calibrator Ready.\n");
    printk("[+] Model Window: %d samples (%d ms) | Slide: %d samples (%d ms)\n",
           NUM_SAMPLES_PER_INFERENCE, (int)(NUM_SAMPLES_PER_INFERENCE * SAMPLING_PERIOD_MS),
           SLIDE_SAMPLES, (int)(SLIDE_SAMPLES * SAMPLING_PERIOD_MS));
    printk("[+] Starting continuous real-time seismic inference loop...\n\n");

    // Pre-fill buffer with initial quiet baseline
    for (size_t i = 0; i < NUM_SAMPLES_PER_INFERENCE; i++) {
        features_buffer[i * 5 + 0] = 0.0f;    // ax
        features_buffer[i * 5 + 1] = 0.0f;    // ay
        features_buffer[i * 5 + 2] = 9.806f;  // az
        features_buffer[i * 5 + 3] = 0.0f;    // amag
        features_buffer[i * 5 + 4] = 1.0f;    // sensitivity
    }

    size_t new_samples_since_inference = 0;
    signal_t signal;
    signal.total_length = EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE;
    signal.get_data = &raw_feature_get_data;
    ei_impulse_result_t result = { 0 };

    seismic_alert_t current_ai_state = SEISMIC_ALERT_QUIET;
    int earthquake_confirm_count = 0;

    while (1) {
        int64_t loop_start = k_uptime_get();

        // 1. Read live MPU6050 & Potentiometer ADC
        ret = seismic_sensor_read(&reading);
        seismic_actuators_process_tick();

        if (ret == 0) {
            // 2. Shift buffer by 1 sample (5 floats) and append new sample
            memmove(features_buffer,
                    features_buffer + 5,
                    (EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE - 5) * sizeof(float));

            size_t last_idx = (NUM_SAMPLES_PER_INFERENCE - 1) * 5;
            features_buffer[last_idx + 0] = reading.ax;
            features_buffer[last_idx + 1] = reading.ay;
            features_buffer[last_idx + 2] = reading.az;
            features_buffer[last_idx + 3] = reading.amag;
            features_buffer[last_idx + 4] = reading.sensitivity_factor;

            new_samples_since_inference++;
        }

        // 3. Trigger Edge AI inference every SLIDE_SAMPLES (200 ms)
        if (new_samples_since_inference >= SLIDE_SAMPLES) {
            new_samples_since_inference = 0;

            EI_IMPULSE_ERROR res = run_classifier(&signal, &result, false);
            if (res == EI_IMPULSE_OK) {
                float prob_quiet = 0.0f;
                float prob_traffic = 0.0f;
                float prob_earthquake = 0.0f;

                for (size_t ix = 0; ix < EI_CLASSIFIER_LABEL_COUNT; ix++) {
                    if (strcmp(result.classification[ix].label, "ambient_quiet") == 0) {
                        prob_quiet = result.classification[ix].value;
                    } else if (strcmp(result.classification[ix].label, "traffic_vibration") == 0) {
                        prob_traffic = result.classification[ix].value;
                    } else if (strcmp(result.classification[ix].label, "seismic_earthquake") == 0) {
                        prob_earthquake = result.classification[ix].value;
                    }
                }

                // 4. Temporal Confirmation & Potentiometer Sensitivity Scaling
                float effective_earthquake_score = prob_earthquake * (reading.sensitivity_factor / 1.0f);

                if (prob_earthquake > 0.50f || effective_earthquake_score > 0.65f) {
                    earthquake_confirm_count++;
                } else if (earthquake_confirm_count > 0) {
                    earthquake_confirm_count--;
                }

                // Decision Policy:
                // - Major Earthquake: Confirmed across 2 frames OR strong amplitude
                // - Urban Traffic: Low-amplitude filtered vibration
                // - Quiet: Ambient state
                if (earthquake_confirm_count >= 2 || (prob_earthquake > 0.75f && reading.amag > 3.0f)) {
                    current_ai_state = SEISMIC_ALERT_EARTHQUAKE;
                } else if (current_ai_state == SEISMIC_ALERT_EARTHQUAKE && reading.amag > 1.5f) {
                    current_ai_state = SEISMIC_ALERT_EARTHQUAKE; // Retain lock while ground still oscillates
                } else if (prob_traffic > 0.45f || (reading.amag > 1.0f && reading.amag < 3.5f)) {
                    current_ai_state = SEISMIC_ALERT_TRAFFIC;
                } else {
                    current_ai_state = SEISMIC_ALERT_QUIET;
                }

                // Apply to hardware actuators
                seismic_actuators_set(current_ai_state);

                // 5. Formatted Live Telemetry Printout
                if (current_ai_state == SEISMIC_ALERT_EARTHQUAKE) {
                    printk("\033[1;31m[AI: SEISMIC EARTHQUAKE %3.0f%%]\033[0m Amag: \033[1;31m%5.2f m/s²\033[0m | Dial: \033[1;33m%4.2fx\033[0m | Siren: \033[1;31mON \033[0m | Valve: \033[1;31mLOCKED \033[0m | DSP: %dms | NN: %dms\n",
                           (double)(prob_earthquake * 100.0f),
                           (double)reading.amag,
                           (double)reading.sensitivity_factor,
                           result.timing.dsp,
                           result.timing.classification);
                } else if (current_ai_state == SEISMIC_ALERT_TRAFFIC) {
                    printk("\033[1;33m[AI: TRAFFIC VIBRATION  %3.0f%%]\033[0m Amag: \033[1;33m%5.2f m/s²\033[0m | Dial: \033[1;33m%4.2fx\033[0m | Siren: OFF | Valve: OPEN   | DSP: %dms | NN: %dms\n",
                           (double)(prob_traffic * 100.0f),
                           (double)reading.amag,
                           (double)reading.sensitivity_factor,
                           result.timing.dsp,
                           result.timing.classification);
                } else {
                    printk("\033[1;32m[AI: AMBIENT QUIET      %3.0f%%]\033[0m Amag: \033[1;32m%5.2f m/s²\033[0m | Dial: \033[1;33m%4.2fx\033[0m | Siren: OFF | Valve: OPEN   | DSP: %dms | NN: %dms\n",
                           (double)(prob_quiet * 100.0f),
                           (double)reading.amag,
                           (double)reading.sensitivity_factor,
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
