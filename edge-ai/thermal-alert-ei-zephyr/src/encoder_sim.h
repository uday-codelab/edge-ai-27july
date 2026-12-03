#ifndef ENCODER_SIM_H_
#define ENCODER_SIM_H_

#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    float temperature;       /* Current estimated temperature in °C */
    float dT_dt;             /* Rate of temperature change in °C/second */
    float thermal_energy;    /* Instantaneous rotational thermal energy / jitter */
    int32_t raw_pulses;      /* Cumulative raw encoder pulse count */
    int64_t last_update_ms;  /* Timestamp of last calculation in ms */
} thermal_state_t;

/**
 * @brief Initialize the rotary encoder GPIOs and interrupts
 * @return 0 on success, negative errno on failure
 */
int encoder_sim_init(void);

/**
 * @brief Periodic update function to calculate thermal physics (call at e.g., 20 Hz / 50ms)
 * @param state Output pointer to current thermal state
 */
void encoder_sim_update(thermal_state_t *state);

/**
 * @brief Reset the simulated thermal state to ambient (25.0 °C)
 */
void encoder_sim_reset(void);

/**
 * @brief Check if the emergency reset button was pressed since last check
 * @return true if button was pressed, false otherwise
 */
bool encoder_sim_check_reset_event(void);

/**
 * @brief Get the latest thermal state
 */
void encoder_sim_get_state(thermal_state_t *state);

#ifdef __cplusplus
}
#endif

#endif /* ENCODER_SIM_H_ */
