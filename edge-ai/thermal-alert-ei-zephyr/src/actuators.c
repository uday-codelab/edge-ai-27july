#include "actuators.h"
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(actuators, LOG_LEVEL_INF);

/* Output DeviceTree specs */
static const struct gpio_dt_spec led_green   = GPIO_DT_SPEC_GET(DT_ALIAS(led_green), gpios);
static const struct gpio_dt_spec led_yellow  = GPIO_DT_SPEC_GET(DT_ALIAS(led_yellow), gpios);
static const struct gpio_dt_spec led_red     = GPIO_DT_SPEC_GET(DT_ALIAS(led_red), gpios);
static const struct gpio_dt_spec buzzer      = GPIO_DT_SPEC_GET(DT_ALIAS(buzzer), gpios);
static const struct gpio_dt_spec fan_in1     = GPIO_DT_SPEC_GET(DT_ALIAS(fan_in1), gpios);
static const struct gpio_dt_spec fan_in2     = GPIO_DT_SPEC_GET(DT_ALIAS(fan_in2), gpios);
static const struct gpio_dt_spec fan_en12    = GPIO_DT_SPEC_GET(DT_ALIAS(fan_en12), gpios);

static alert_level_t current_alert = ALERT_LEVEL_NORMAL;
static uint32_t tick_counter = 0;
static uint8_t current_fan_speed = 0;
static bool current_fan_enable = false;

int actuators_init(void)
{
    int ret;

    if (!gpio_is_ready_dt(&led_green) || !gpio_is_ready_dt(&led_yellow) ||
        !gpio_is_ready_dt(&led_red) || !gpio_is_ready_dt(&buzzer) ||
        !gpio_is_ready_dt(&fan_in1) || !gpio_is_ready_dt(&fan_in2) ||
        !gpio_is_ready_dt(&fan_en12)) {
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

    ret = gpio_pin_configure_dt(&fan_in1, GPIO_OUTPUT_INACTIVE);
    if (ret < 0) return ret;

    ret = gpio_pin_configure_dt(&fan_in2, GPIO_OUTPUT_INACTIVE);
    if (ret < 0) return ret;

    ret = gpio_pin_configure_dt(&fan_en12, GPIO_OUTPUT_INACTIVE);
    if (ret < 0) return ret;

    /* Set default forward direction for DC Fan */
    gpio_pin_set_dt(&fan_in1, 1);
    gpio_pin_set_dt(&fan_in2, 0);

    /* Initial state: Green LED ON, Fan OFF */
    actuators_set_alert(ALERT_LEVEL_NORMAL);

    LOG_INF("Actuators (LEDs, Buzzer, L293D Fan Motor) initialized successfully");
    return 0;
}

void actuators_set_fan(bool enable, uint8_t speed_pct)
{
    current_fan_enable = enable;
    current_fan_speed = (speed_pct > 100) ? 100 : speed_pct;

    if (!enable || current_fan_speed == 0) {
        gpio_pin_set_dt(&fan_en12, 0);
    } else if (current_fan_speed >= 90) {
        gpio_pin_set_dt(&fan_en12, 1); // 100% full on
    }
}

void actuators_set_alert(alert_level_t level)
{
    current_alert = level;

    switch (level) {
    case ALERT_LEVEL_NORMAL:
        gpio_pin_set_dt(&led_green, 1);
        gpio_pin_set_dt(&led_yellow, 0);
        gpio_pin_set_dt(&led_red, 0);
        gpio_pin_set_dt(&buzzer, 0);
        actuators_set_fan(false, 0);
        break;

    case ALERT_LEVEL_LOAD_HEATING:
        gpio_pin_set_dt(&led_green, 0);
        gpio_pin_set_dt(&led_yellow, 1);
        gpio_pin_set_dt(&led_red, 0);
        gpio_pin_set_dt(&buzzer, 0);
        actuators_set_fan(true, 40); // 40% speed for Yellow mode
        break;

    case ALERT_LEVEL_OVERHEATING:
        gpio_pin_set_dt(&led_green, 0);
        actuators_set_fan(true, 75);
        break;

    case ALERT_LEVEL_RUNAWAY:
        gpio_pin_set_dt(&led_green, 0);
        gpio_pin_set_dt(&led_yellow, 0);
        actuators_set_fan(true, 100); // 100% full speed for Red Runaway
        break;

    case ALERT_LEVEL_ANOMALY:
        gpio_pin_set_dt(&led_green, 0);
        actuators_set_fan(true, 50);
        break;
    }
}

void actuators_process_tick(void)
{
    tick_counter++;

    /* Software PWM for Fan Speed Throttling */
    if (current_fan_enable) {
        if (current_fan_speed >= 90) {
            gpio_pin_set_dt(&fan_en12, 1); // 100% continuous
        } else if (current_fan_speed > 0) {
            // 10-step software PWM cycle
            uint8_t duty_threshold = current_fan_speed / 10; // e.g. 4 for 40%
            int pwm_state = (tick_counter % 10) < duty_threshold;
            gpio_pin_set_dt(&fan_en12, pwm_state);
        }
    } else {
        gpio_pin_set_dt(&fan_en12, 0);
    }

    /* Dynamic blinking & siren sound patterns */
    if (current_alert == ALERT_LEVEL_RUNAWAY) {
        /* Red LED flashing fast + Pulsing Alarm Buzzer */
        int state = (tick_counter % 2) == 0;
        gpio_pin_set_dt(&led_red, state);
        gpio_pin_set_dt(&buzzer, state);
    } else if (current_alert == ALERT_LEVEL_OVERHEATING) {
        int blink = (tick_counter % 6) < 3;
        gpio_pin_set_dt(&led_yellow, 1);
        gpio_pin_set_dt(&led_red, blink);
        gpio_pin_set_dt(&buzzer, (tick_counter % 12) == 0 ? 1 : 0);
    } else if (current_alert == ALERT_LEVEL_ANOMALY) {
        int toggle = (tick_counter % 4) < 2;
        gpio_pin_set_dt(&led_yellow, toggle);
        gpio_pin_set_dt(&led_red, !toggle);
        gpio_pin_set_dt(&buzzer, 0);
    }
}
