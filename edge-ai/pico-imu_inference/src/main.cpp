/*
 * SPDX-License-Identifier: Apache-2.0
 */

// --- Zephyr RTOS includes ---
#include <zephyr/kernel.h>
#include <zephyr/sys/util.h>
#include <string.h>
#include <zephyr/usb/usb_device.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/sys/printk.h>

#include <zephyr/drivers/gpio.h>

// --- Edge Impulse SDK includes ---
#include "edge-impulse-sdk/classifier/ei_run_classifier.h"

// --- Constants and Macros ---
#define STANDARD_GRAVITY 9.80665f

// Sampling parameters
#define SAMPLING_RATE_HZ            104
#define SAMPLING_PERIOD_MS          (1000 / SAMPLING_RATE_HZ)

// GPIO Feedback Pins (RP2350 GPIO numbers)
#define PIN_LED_GREEN   16 // Pico Pin 21 -> Green LED
#define PIN_LED_YELLOW  17 // Pico Pin 22 -> Yellow LED
#define PIN_LED_RED     18 // Pico Pin 24 -> Red LED
#define PIN_BUZZER      19 // Pico Pin 25 -> Buzzer
#define PIN_LED_BLUE    20 // Pico Pin 26 -> RGB Blue LED

// Compile-time check for expected sensor axis count
#if EI_CLASSIFIER_RAW_SAMPLES_PER_FRAME != 3
#error "This implementation assumes 3-axis accelerometer data."
#endif

// Calculate the number of samples needed per inference window
#define NUM_SAMPLES_PER_INFERENCE   (EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE / EI_CLASSIFIER_RAW_SAMPLES_PER_FRAME)

// --- Global Variables and Device Definitions ---

// Static buffer to hold the features for one inference window
static float features_buffer[EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE];

// Assert that the console is configured to use USB CDC ACM
BUILD_ASSERT(DT_NODE_HAS_COMPAT(DT_CHOSEN(zephyr_console), zephyr_cdc_acm_uart),
             "Console device is not ACM CDC UART device");

// Get the console device handle from the device tree for Edge Impulse SDK porting layer.
const struct device *uart = DEVICE_DT_GET(DT_CHOSEN(zephyr_console));

// Get the MPU-6050 sensor device handle from the device tree
static const struct device *const mpu6050 = DEVICE_DT_GET_ANY(invensense_mpu6050);

// Get the GPIO0 controller device handle
static const struct device *const gpio0_dev = DEVICE_DT_GET(DT_NODELABEL(gpio0));

// --- Function Prototypes ---
static void setup_mpu6050(void);
static void setup_feedback_gpio(void);
static void beep_1khz(int duration_ms);
int raw_feature_get_data(size_t offset, size_t length, float *out_ptr);

// Generates a soft 1 kHz tone with reduced duty cycle (gentle volume)
static void beep_1khz(int duration_ms)
{
    int cycles = duration_ms; // 1000 Hz = 1 cycle per ms
    for (int i = 0; i < cycles; i++) {
        gpio_pin_set(gpio0_dev, PIN_BUZZER, 1);
        k_busy_wait(40); // 40us HIGH (~4% duty cycle for comfortable volume)
        gpio_pin_set(gpio0_dev, PIN_BUZZER, 0);
        k_busy_wait(960); // 960us LOW
    }
}

// --- Main Application Entry Point ---
extern "C" int main(void)
{
    // 1. Initialize USB and wait for a connection
    const struct device *const console_dev = DEVICE_DT_GET(DT_CHOSEN(zephyr_console));
    uint32_t dtr = 0;

    if (usb_enable(NULL) != 0) {
        return 0;
    }

    // Wait for the USB CDC ACM console to be opened by the host before any printk
    while (!dtr) {
        uart_line_ctrl_get(console_dev, UART_LINE_CTRL_DTR, &dtr);
        k_sleep(K_MSEC(100));
    }

    // Small delay for terminal connection to stabilize
    k_sleep(K_MSEC(200));
    printk("\n======================================================\n");
    printk("   Smart Vehicle Telematics & Driver Behavior Demo    \n");
    printk("   Raspberry Pi Pico 2 W (RP2350) + Zephyr RTOS       \n");
    printk("======================================================\n\n");

    // 2. Set up the sensor and GPIO actuators
    setup_mpu6050();
    setup_feedback_gpio();

    struct sensor_value accel[3];

    // 3. Prime the initial 2.0s buffer (208 samples)
    printk("Priming initial 2.0-second motion window (%d samples)...\n", NUM_SAMPLES_PER_INFERENCE);

    for (uint32_t i = 0; i < NUM_SAMPLES_PER_INFERENCE; i++) {
        int64_t start_time_ms = k_uptime_get();

        if (sensor_sample_fetch(mpu6050) == 0) {
            sensor_channel_get(mpu6050, SENSOR_CHAN_ACCEL_XYZ, accel);

            size_t current_index = i * EI_CLASSIFIER_RAW_SAMPLES_PER_FRAME;
            features_buffer[current_index + 0] = (float)sensor_value_to_double(&accel[0]) / STANDARD_GRAVITY;
            features_buffer[current_index + 1] = (float)sensor_value_to_double(&accel[1]) / STANDARD_GRAVITY;
            features_buffer[current_index + 2] = (float)sensor_value_to_double(&accel[2]) / STANDARD_GRAVITY;
        } else {
            if (i > 0) {
                i--;
            }
            k_sleep(K_MSEC(SAMPLING_PERIOD_MS));
            continue;
        }

        int64_t processing_time_ms = k_uptime_get() - start_time_ms;
        int sleep_time_ms = SAMPLING_PERIOD_MS - (int)processing_time_ms;
        if (sleep_time_ms > 0) {
            k_sleep(K_MSEC(sleep_time_ms));
        }
    }

    printk("Buffer primed! Real-time continuous stream active (Updates every 250ms):\n\n");

    // 4. Continuous Real-Time Sliding Window Loop (Slides by 26 samples = ~250ms)
    #define SLIDE_SAMPLES 26

    while (1) {
        // Collect 26 new samples (~250ms of new motion) and shift the buffer left
        for (uint32_t s = 0; s < SLIDE_SAMPLES; s++) {
            int64_t start_time_ms = k_uptime_get();

            if (sensor_sample_fetch(mpu6050) == 0) {
                sensor_channel_get(mpu6050, SENSOR_CHAN_ACCEL_XYZ, accel);

                // Shift buffer left by 1 sample (3 floats)
                memmove(features_buffer, features_buffer + 3, (EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE - 3) * sizeof(float));

                // Append the newest sample at the end of the buffer
                features_buffer[EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE - 3] = (float)sensor_value_to_double(&accel[0]) / STANDARD_GRAVITY;
                features_buffer[EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE - 2] = (float)sensor_value_to_double(&accel[1]) / STANDARD_GRAVITY;
                features_buffer[EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE - 1] = (float)sensor_value_to_double(&accel[2]) / STANDARD_GRAVITY;
            } else {
                if (s > 0) {
                    s--;
                }
                k_sleep(K_MSEC(SAMPLING_PERIOD_MS));
                continue;
            }

            int64_t processing_time_ms = k_uptime_get() - start_time_ms;
            int sleep_time_ms = SAMPLING_PERIOD_MS - (int)processing_time_ms;
            if (sleep_time_ms > 0) {
                k_sleep(K_MSEC(sleep_time_ms));
            }
        }

        // Run inference on the rolling 2.0-second window
        signal_t features_signal;
        features_signal.total_length = EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE;
        features_signal.get_data = &raw_feature_get_data;

        ei_impulse_result_t result = {0};
        EI_IMPULSE_ERROR res = run_classifier(&features_signal, &result, false);

        if (res == EI_IMPULSE_OK) {
            size_t best_ix = 0;
            float best_val = result.classification[0].value;

            for (size_t ix = 0; ix < EI_CLASSIFIER_LABEL_COUNT; ix++) {
                if (result.classification[ix].value > best_val) {
                    best_val = result.classification[ix].value;
                    best_ix = ix;
                }
            }

            // Trigger feedback if confidence is strong (>= 60%)
            if (device_is_ready(gpio0_dev) && best_val >= 0.60f) {
                gpio_pin_set(gpio0_dev, PIN_LED_GREEN, 0);
                gpio_pin_set(gpio0_dev, PIN_LED_YELLOW, 0);
                gpio_pin_set(gpio0_dev, PIN_LED_RED, 0);
                gpio_pin_set(gpio0_dev, PIN_LED_BLUE, 0);
                gpio_pin_set(gpio0_dev, PIN_BUZZER, 0);

                const char* label = result.classification[best_ix].label;

                if (strcmp(label, "idle") == 0) {
                    gpio_pin_set(gpio0_dev, PIN_LED_GREEN, 1);
                    printk("\033[1;32m >>> [STATUS (%.0f%%)] VEHICLE STOPPED / IDLING -> Green LED ON\033[0m\n", best_val * 100.0f);
                } else if (strcmp(label, "updown") == 0) {
                    gpio_pin_set(gpio0_dev, PIN_LED_YELLOW, 1);
                    printk("\033[1;33m >>> [ALERT (%.0f%%)] SPEED BREAKER / POTHOLE DETECTED -> Yellow LED ON\033[0m\n", best_val * 100.0f);
                } else if (strcmp(label, "circle") == 0) {
                    gpio_pin_set(gpio0_dev, PIN_LED_BLUE, 1);
                    printk("\033[1;36m >>> [ALERT (%.0f%%)] ROUNDABOUT / SHARP CORNERING -> Blue LED ON\033[0m\n", best_val * 100.0f);
                } else if (strcmp(label, "flick") == 0) {
                    gpio_pin_set(gpio0_dev, PIN_LED_RED, 1);
                    printk("\033[1;31m >>> [EMERGENCY (%.0f%%)] HARSH BRAKING / IMPACT! -> Red LED + Buzzer ON\033[0m\n", best_val * 100.0f);
                    beep_1khz(300);
                }
            }
        }
    }

    return 0; // Should not be reached
}

// --- Function Definitions ---

/**
 * @brief Initializes the MPU-6050 sensor.
 */
static void setup_mpu6050(void)
{
    if (!device_is_ready(mpu6050)) {
        printk("MPU-6050: Device is not ready.\n");
        return;
    }
    printk("MPU-6050: Device is ready.\n");
}

/**
 * @brief Initializes the feedback GPIO pins (LEDs and Buzzer).
 */
static void setup_feedback_gpio(void)
{
    if (!device_is_ready(gpio0_dev)) {
        printk("GPIO0: Device is not ready.\n");
        return;
    }

    gpio_pin_configure(gpio0_dev, PIN_LED_GREEN, GPIO_OUTPUT_INACTIVE);
    gpio_pin_configure(gpio0_dev, PIN_LED_YELLOW, GPIO_OUTPUT_INACTIVE);
    gpio_pin_configure(gpio0_dev, PIN_LED_RED, GPIO_OUTPUT_INACTIVE);
    gpio_pin_configure(gpio0_dev, PIN_LED_BLUE, GPIO_OUTPUT_INACTIVE);
    gpio_pin_configure(gpio0_dev, PIN_BUZZER, GPIO_OUTPUT_INACTIVE);

    // Startup LED self-test flash (300ms)
    gpio_pin_set(gpio0_dev, PIN_LED_GREEN, 1);
    gpio_pin_set(gpio0_dev, PIN_LED_YELLOW, 1);
    gpio_pin_set(gpio0_dev, PIN_LED_RED, 1);
    gpio_pin_set(gpio0_dev, PIN_LED_BLUE, 1);
    k_sleep(K_MSEC(300));
    gpio_pin_set(gpio0_dev, PIN_LED_GREEN, 0);
    gpio_pin_set(gpio0_dev, PIN_LED_YELLOW, 0);
    gpio_pin_set(gpio0_dev, PIN_LED_RED, 0);
    gpio_pin_set(gpio0_dev, PIN_LED_BLUE, 0);

    printk("Feedback Actuators (LEDs + Buzzer) initialized.\n");
}

/**
 * @brief Callback function to provide raw sample data to the Edge Impulse SDK.
 *
 * This function is called by the classifier to get slices of the feature buffer.
 *
 * @param offset Starting index of the data to fetch.
 * @param length Number of float values to fetch.
 * @param out_ptr Pointer to the buffer where the data should be copied.
 * @return 0 on success.
 */
int raw_feature_get_data(size_t offset, size_t length, float *out_ptr)
{
    memcpy(out_ptr, features_buffer + offset, length * sizeof(float));
    return 0;
}