#ifndef SEISMIC_ACTUATORS_H_
#define SEISMIC_ACTUATORS_H_

#include <zephyr/kernel.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    SEISMIC_ALERT_QUIET = 0,     /* Ambient Background: Green LED ON, Buzzer OFF, Valve Open */
    SEISMIC_ALERT_TRAFFIC,       /* Urban Traffic/Vibration: Yellow LED ON, Buzzer OFF, Valve Open */
    SEISMIC_ALERT_TREMOR,        /* Primary P-Wave Warning: Yellow+Red Blink, Intermittent Beep */
    SEISMIC_ALERT_EARTHQUAKE     /* Major S-Wave Emergency: Red LED Flash, Siren Alarm, Valve Lock */
} seismic_alert_t;

/**
 * @brief Initialize all seismic indicator GPIOs (LEDs, Siren Buzzer, Valve Isolator)
 * @return 0 on success, negative errno on failure
 */
int seismic_actuators_init(void);

/**
 * @brief Set current seismic alert state
 * @param alert Desired seismic alert level
 */
void seismic_actuators_set(seismic_alert_t alert);

/**
 * @brief Periodic tick function for visual blinking patterns and acoustic sirens
 */
void seismic_actuators_process_tick(void);

#ifdef __cplusplus
}
#endif

#endif /* SEISMIC_ACTUATORS_H_ */
