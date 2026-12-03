#include "seismic_actuators.h"
#include <zephyr/drivers/gpio.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(seismic_actuators, LOG_LEVEL_INF);

/* Output DeviceTree specs */
static const struct gpio_dt_spec led_green   = GPIO_DT_SPEC_GET(DT_ALIAS(led_green), gpios);
static const struct gpio_dt_spec led_yellow  = GPIO_DT_SPEC_GET(DT_ALIAS(led_yellow), gpios);
static const struct gpio_dt_spec led_red     = GPIO_DT_SPEC_GET(DT_ALIAS(led_red), gpios);
static const struct gpio_dt_spec buzzer      = GPIO_DT_SPEC_GET(DT_ALIAS(buzzer), gpios);
static const struct gpio_dt_spec valve_in1   = GPIO_DT_SPEC_GET(DT_ALIAS(valve_in1), gpios);
static const struct gpio_dt_spec valve_in2   = GPIO_DT_SPEC_GET(DT_ALIAS(valve_in2), gpios);
static const struct gpio_dt_spec valve_en12  = GPIO_DT_SPEC_GET(DT_ALIAS(valve_en12), gpios);

static seismic_alert_t current_alert = SEISMIC_ALERT_QUIET;
static uint32_t tick_counter = 0;

int seismic_actuators_init(void)
{
    int ret;

    if (!gpio_is_ready_dt(&led_green) || !gpio_is_ready_dt(&led_yellow) ||
        !gpio_is_ready_dt(&led_red) || !gpio_is_ready_dt(&buzzer) ||
        !gpio_is_ready_dt(&valve_in1) || !gpio_is_ready_dt(&valve_in2) ||
        !gpio_is_ready_dt(&valve_en12)) {
        LOG_ERR("One or more actuator GPIOs not ready");
        return -ENODEV;
    }

    ret = gpio_pin_configure_dt(&led_green, GPIO_OUTPUT_INACTIVE);
    if (ret < 0) return ret;

    ret = gpio_pin_configure_dt(&led_yellow, GPIO_OUTPUT_INACTIVE);
    if (ret < 0) return ret;

    ret = gpio_pin_configure_dt(&led_red, GPIO_OUTPUT_INACTIVE);
    if (ret < 0) return ret;

    ret = gpio_pin_configure_dt(&buzzer, GPIO_OUTPUT_INACTIVE);
    if (ret < 0) return ret;

    ret = gpio_pin_configure_dt(&valve_in1, GPIO_OUTPUT_INACTIVE);
    if (ret < 0) return ret;

    ret = gpio_pin_configure_dt(&valve_in2, GPIO_OUTPUT_INACTIVE);
    if (ret < 0) return ret;

    ret = gpio_pin_configure_dt(&valve_en12, GPIO_OUTPUT_INACTIVE);
    if (ret < 0) return ret;

    /* Set default valve motor direction */
    gpio_pin_set_dt(&valve_in1, 1);
    gpio_pin_set_dt(&valve_in2, 0);

    /* Initial state: Green LED ON, Valve Open, Buzzer OFF */
    seismic_actuators_set(SEISMIC_ALERT_QUIET);

    LOG_INF("Seismic Actuators & Indicators initialized successfully");
    return 0;
}

void seismic_actuators_set(seismic_alert_t alert)
{
    current_alert = alert;

    switch (alert) {
    case SEISMIC_ALERT_QUIET:
        gpio_pin_set_dt(&led_green, 1);
        gpio_pin_set_dt(&led_yellow, 0);
        gpio_pin_set_dt(&led_red, 0);
        gpio_pin_set_dt(&buzzer, 0);
        gpio_pin_set_dt(&valve_en12, 0); // Normal: Valve open (Motor idle)
        break;

    case SEISMIC_ALERT_TRAFFIC:
        gpio_pin_set_dt(&led_green, 0);
        gpio_pin_set_dt(&led_yellow, 1);
        gpio_pin_set_dt(&led_red, 0);
        gpio_pin_set_dt(&buzzer, 0);
        gpio_pin_set_dt(&valve_en12, 0);
        break;

    case SEISMIC_ALERT_TREMOR:
        gpio_pin_set_dt(&led_green, 0);
        gpio_pin_set_dt(&valve_en12, 0);
        break;

    case SEISMIC_ALERT_EARTHQUAKE:
        gpio_pin_set_dt(&led_green, 0);
        gpio_pin_set_dt(&led_yellow, 0);
        gpio_pin_set_dt(&valve_en12, 1); // Emergency: Activate Gas Valve Isolation Lock!
        break;
    }
}

void seismic_actuators_process_tick(void)
{
    tick_counter++;

    if (current_alert == SEISMIC_ALERT_EARTHQUAKE) {
        /* Red LED flashing fast + Continuous Pulsed Seismic Siren */
        int state = (tick_counter % 2) == 0;
        gpio_pin_set_dt(&led_red, state);
        gpio_pin_set_dt(&buzzer, state);
        gpio_pin_set_dt(&valve_en12, 1);
    } else if (current_alert == SEISMIC_ALERT_TREMOR) {
        /* Yellow LED solid, Red flashing, Intermittent warning chime */
        int blink = (tick_counter % 6) < 3;
        gpio_pin_set_dt(&led_yellow, 1);
        gpio_pin_set_dt(&led_red, blink);
        gpio_pin_set_dt(&buzzer, (tick_counter % 10) == 0 ? 1 : 0);
    }
}
