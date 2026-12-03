#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <zephyr/logging/log.h>
#include <zephyr/usb/usb_device.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/device.h>
#include "seismic_sensor.h"
#include "seismic_actuators.h"

LOG_MODULE_REGISTER(main, LOG_LEVEL_INF);

/* 50 Hz loop (20ms period) for high-resolution seismic waveform capture */
#define LOOP_INTERVAL_MS 20

int main(void)
{
    int ret;
    seismic_reading_t reading;
    uint32_t report_counter = 0;

    // 1. Initialize USB CDC-ACM Serial Console
    const struct device *const console_dev = DEVICE_DT_GET(DT_CHOSEN(zephyr_console));
    uint32_t dtr = 0;

    if (usb_enable(NULL) != 0) {
        return 0;
    }

    // Wait for USB terminal to connect
    while (!dtr) {
        uart_line_ctrl_get(console_dev, UART_LINE_CTRL_DTR, &dtr);
        k_sleep(K_MSEC(100));
    }
    k_sleep(K_MSEC(200));

    printk("\n======================================================\n");
    printk("  Seismic Wave & Earthquake Motion Guard (Edge AI)     \n");
    printk("  Board: Raspberry Pi Pico 2 W (RP2350 Cortex-M33)     \n");
    printk("  Sensors: MPU-6050 (100Hz I2C) + Potentiometer (ADC0) \n");
    printk("  Sampling: 50 Hz (20ms interval)                      \n");
    printk("======================================================\n\n");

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

    printk("Seismic Hardware & Potentiometer Calibrator Ready.\n");
    printk("CSV_HEADER: ax,ay,az,amag,sensitivity\n\n");

    while (1) {
        int64_t loop_start = k_uptime_get();

        ret = seismic_sensor_read(&reading);
        seismic_actuators_process_tick();

        if (ret == 0) {
            float scaled_impact = reading.amag * reading.sensitivity_factor;

            /* Baseline Rule-Based Actuation (To be replaced with Edge Impulse TinyML) */
            if (scaled_impact > 8.0f) {
                seismic_actuators_set(SEISMIC_ALERT_EARTHQUAKE);
            } else if (scaled_impact > 2.0f) {
                seismic_actuators_set(SEISMIC_ALERT_TRAFFIC);
            } else {
                seismic_actuators_set(SEISMIC_ALERT_QUIET);
            }

            /* Stream pure CSV data line for Edge Impulse (50 Hz) */
            printk("%.3f,%.3f,%.3f,%.3f,%.2f\n",
                   (double)reading.ax,
                   (double)reading.ay,
                   (double)reading.az,
                   (double)reading.amag,
                   (double)reading.sensitivity_factor);
        }

        report_counter++;
        int64_t elapsed = k_uptime_get() - loop_start;
        if (elapsed < LOOP_INTERVAL_MS) {
            k_msleep(LOOP_INTERVAL_MS - elapsed);
        }
    }

    return 0;
}
