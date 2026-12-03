#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <zephyr/logging/log.h>
#include <zephyr/usb/usb_device.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/device.h>
#include "encoder_sim.h"
#include "actuators.h"

LOG_MODULE_REGISTER(main, LOG_LEVEL_INF);

/* 20 Hz loop (50ms interval) */
#define LOOP_INTERVAL_MS 50

int main(void)
{
    int ret;
    thermal_state_t state;
    uint32_t report_counter = 0;

    // 1. Initialize USB CDC-ACM Console
    const struct device *const console_dev = DEVICE_DT_GET(DT_CHOSEN(zephyr_console));
    uint32_t dtr = 0;

    if (usb_enable(NULL) != 0) {
        return 0;
    }

    // Wait for USB terminal to be opened on host PC before printing
    while (!dtr) {
        uart_line_ctrl_get(console_dev, UART_LINE_CTRL_DTR, &dtr);
        k_sleep(K_MSEC(100));
    }
    k_sleep(K_MSEC(200));

    printk("\n======================================================\n");
    printk("  Industrial Predictive Thermal Runaway Guard (Edge AI)  \n");
    printk("  Board: Raspberry Pi Pico 2 W (RP2350 Cortex-M33)      \n");
    printk("  RTOS:  Zephyr RTOS v3.7+                              \n");
    printk("======================================================\n\n");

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

    printk("Rotary Encoder & Actuators ready.\n");
    printk("CSV_HEADER: temperature,dT_dt,thermal_energy\n\n");

    while (1) {
        encoder_sim_update(&state);
        actuators_process_tick();

        /* Baseline Rule-Based Actuation (LEDs, Fan, Buzzer) */
        if (state.dT_dt > 4.5f || state.temperature > 85.0f) {
            actuators_set_alert(ALERT_LEVEL_RUNAWAY);
        } else if (state.dT_dt > 2.0f || state.temperature > 60.0f) {
            actuators_set_alert(ALERT_LEVEL_OVERHEATING);
        } else if (state.temperature > 35.0f || state.dT_dt > 0.5f) {
            actuators_set_alert(ALERT_LEVEL_LOAD_HEATING);
        } else {
            actuators_set_alert(ALERT_LEVEL_NORMAL);
        }

        /* Stream pure CSV telemetry (20 Hz) for Edge Impulse Data Forwarder */
        printk("%.2f,%.2f,%.2f\n",
               (double)state.temperature,
               (double)state.dT_dt,
               (double)state.thermal_energy);

        report_counter++;
        k_msleep(LOOP_INTERVAL_MS);
    }

    return 0;
}
