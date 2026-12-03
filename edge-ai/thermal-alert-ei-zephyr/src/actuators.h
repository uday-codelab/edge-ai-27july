#ifndef ACTUATORS_H_
#define ACTUATORS_H_

#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    ALERT_LEVEL_NORMAL = 0,    /* Safe: Green LED ON, Fan OFF, Buzzer OFF */
    ALERT_LEVEL_LOAD_HEATING,  /* Normal Working Heat: Yellow LED ON, Fan Low, Buzzer OFF */
    ALERT_LEVEL_OVERHEATING,   /* Warning: Yellow+Red Blink, Fan High, Buzzer Periodic Beep */
    ALERT_LEVEL_RUNAWAY,       /* Emergency: Red Flashing, Fan MAX (100%), Buzzer Siren */
    ALERT_LEVEL_ANOMALY        /* Sensor Anomaly: Alternating Colors, Fan Moderate */
} alert_level_t;

/**
 * @brief Initialize all output actuators (LEDs, Buzzer, L293D Fan Motor)
 * @return 0 on success, negative errno on failure
 */
int actuators_init(void);

/**
 * @brief Apply an alert level state to all actuators
 * @param level Current system alert level
 */
void actuators_set_alert(alert_level_t level);

/**
 * @brief Directly control the DC Cooling Fan
 * @param enable 1 to turn fan on, 0 to turn off
 * @param speed_pct Speed percentage (0 - 100)
 */
void actuators_set_fan(bool enable, uint8_t speed_pct);

/**
 * @brief Periodic actuator tick for blinking patterns and buzzer sirens (call at e.g. 50ms)
 */
void actuators_process_tick(void);

#ifdef __cplusplus
}
#endif

#endif /* ACTUATORS_H_ */
