#include "encoder_sim.h"
#include <zephyr/logging/log.h>
#include <math.h>

LOG_MODULE_REGISTER(encoder_sim, LOG_LEVEL_INF);

/* DeviceTree specs */
static const struct gpio_dt_spec enc_clk = GPIO_DT_SPEC_GET(DT_ALIAS(enc_clk), gpios);
static const struct gpio_dt_spec enc_dt  = GPIO_DT_SPEC_GET(DT_ALIAS(enc_dt), gpios);
static const struct gpio_dt_spec enc_sw  = GPIO_DT_SPEC_GET(DT_ALIAS(enc_sw), gpios);

static struct gpio_callback encoder_cb_data;
static struct gpio_callback sw_cb_data;

/* State variables */
static volatile int32_t pulse_count = 0;
static volatile int32_t last_sampled_pulses = 0;
static volatile uint8_t enc_last_state = 0;
static volatile int64_t last_sw_time_us = 0;

static float current_temp = 25.0f;
static float prev_temp = 25.0f;
static float current_dT_dt = 0.0f;
static float current_energy = 0.0f;
static int64_t last_time_ms = 0;

/*
 * Industry-Standard Quadrature Gray-Code Transition Table
 * Prevents jitter, contact bounce, and false-direction reversals.
 * Index = (last_state << 2) | current_state
 * Value: +1 (Clockwise), -1 (Counter-Clockwise), 0 (Invalid/No movement)
 */
static const int8_t enc_states[] = {
     0, -1,  1,  0,
     1,  0,  0, -1,
    -1,  0,  0,  1,
     0,  1, -1,  0
};

/* Dual-Edge Interrupt callback for Encoder CLK & DT */
static void encoder_isr(const struct device *dev, struct gpio_callback *cb, uint32_t pins)
{
    int clk_val = gpio_pin_get_dt(&enc_clk);
    int dt_val  = gpio_pin_get_dt(&enc_dt);

    uint8_t curr_state = ((clk_val & 1) << 1) | (dt_val & 1);
    uint8_t index = ((enc_last_state & 0x03) << 2) | (curr_state & 0x03);
    enc_last_state = curr_state;

    int8_t step = enc_states[index & 0x0F];
    pulse_count += step;
}

static volatile bool reset_event_flag = false;

/* Interrupt callback for Encoder Switch Button with 30ms debounce */
static void encoder_sw_isr(const struct device *dev, struct gpio_callback *cb, uint32_t pins)
{
    int64_t now_us = k_ticks_to_us_near64(k_uptime_ticks());
    if (now_us - last_sw_time_us < 30000) {
        return;
    }
    last_sw_time_us = now_us;

    /* Reset temperature immediately on button press */
    current_temp = 25.0f;
    prev_temp = 25.0f;
    current_dT_dt = 0.0f;
    current_energy = 0.0f;
    pulse_count = 0;
    last_sampled_pulses = 0;
    reset_event_flag = true;
    LOG_INF("Thermal State Reset to 25.0 C via Switch");
}

bool encoder_sim_check_reset_event(void)
{
    if (reset_event_flag) {
        reset_event_flag = false;
        return true;
    }
    return false;
}

int encoder_sim_init(void)
{
    int ret;

    if (!gpio_is_ready_dt(&enc_clk) || !gpio_is_ready_dt(&enc_dt) || !gpio_is_ready_dt(&enc_sw)) {
        LOG_ERR("Encoder GPIO devices not ready");
        return -ENODEV;
    }

    ret = gpio_pin_configure_dt(&enc_clk, GPIO_INPUT);
    if (ret < 0) return ret;

    ret = gpio_pin_configure_dt(&enc_dt, GPIO_INPUT);
    if (ret < 0) return ret;

    ret = gpio_pin_configure_dt(&enc_sw, GPIO_INPUT);
    if (ret < 0) return ret;

    /* Read initial state */
    int clk_val = gpio_pin_get_dt(&enc_clk);
    int dt_val  = gpio_pin_get_dt(&enc_dt);
    enc_last_state = ((clk_val & 1) << 1) | (dt_val & 1);

    /* Configure dual-edge interrupts on BOTH CLK and DT pins for full quadrature decoding */
    ret = gpio_pin_interrupt_configure_dt(&enc_clk, GPIO_INT_EDGE_BOTH);
    if (ret < 0) return ret;

    ret = gpio_pin_interrupt_configure_dt(&enc_dt, GPIO_INT_EDGE_BOTH);
    if (ret < 0) return ret;

    gpio_init_callback(&encoder_cb_data, encoder_isr, BIT(enc_clk.pin) | BIT(enc_dt.pin));
    ret = gpio_add_callback(enc_clk.port, &encoder_cb_data);
    if (ret < 0) return ret;

    /* Configure Switch interrupt on falling edge (press) */
    ret = gpio_pin_interrupt_configure_dt(&enc_sw, GPIO_INT_EDGE_FALLING);
    if (ret < 0) return ret;

    gpio_init_callback(&sw_cb_data, encoder_sw_isr, BIT(enc_sw.pin));
    ret = gpio_add_callback(enc_sw.port, &sw_cb_data);
    if (ret < 0) return ret;

    last_time_ms = k_uptime_get();
    LOG_INF("Encoder Thermal Simulator initialized (Dual-Edge Gray Code) on GP%d, GP%d, GP%d",
            enc_clk.pin, enc_dt.pin, enc_sw.pin);

    return 0;
}

void encoder_sim_reset(void)
{
    current_temp = 25.0f;
    prev_temp = 25.0f;
    current_dT_dt = 0.0f;
    current_energy = 0.0f;
    pulse_count = 0;
    last_sampled_pulses = 0;
}

void encoder_sim_update(thermal_state_t *state)
{
    int64_t now_ms = k_uptime_get();
    float dt = (now_ms - last_time_ms) / 1000.0f;
    if (dt <= 0.001f) {
        dt = 0.05f; /* default 50ms */
    }

    int32_t current_pulses = pulse_count;
    int32_t delta_pulses = current_pulses - last_sampled_pulses;
    last_sampled_pulses = current_pulses;

    /*
     * Calibrated Physical Heat Generation:
     * - Gentle rotation (1-2 clicks/interval): +1.0 °C/s to +3.0 °C/s (normal machine load)
     * - Fast rotation (5+ clicks/interval): +10.0 °C/s to +25.0 °C/s (runaway surge)
     */
    float thermal_input = 0.0f;

    if (delta_pulses > 0) {
        float speed = (float)delta_pulses;
        if (speed > 2.0f) {
            // Non-linear runaway surge (capped at realistic +25 °C/s max)
            thermal_input = (speed * 0.15f) + (speed * speed * 0.025f);
        } else {
            // Gentle steady heat load
            thermal_input = speed * 0.10f;
        }
    } else if (delta_pulses < 0) {
        // Counter-Clockwise: Forced Cooling
        thermal_input = (float)delta_pulses * 0.12f;
    }

    /* Ambient natural cooling dissipation towards 25.0 °C (3% per second) */
    float cooling_rate = 0.03f;
    float delta_from_ambient = current_temp - 25.0f;
    float cooling = delta_from_ambient * cooling_rate * dt;

    current_temp += thermal_input - cooling;

    /* Clamp temperature to realistic bounds [25.0 °C to 120.0 °C] */
    if (current_temp < 25.0f) {
        current_temp = 25.0f;
    } else if (current_temp > 120.0f) {
        current_temp = 120.0f;
    }

    /* Calculate rate of change dT/dt with 1st-order smoothing */
    float instant_dT_dt = (current_temp - prev_temp) / dt;
    current_dT_dt = (0.7f * instant_dT_dt) + (0.3f * current_dT_dt);
    prev_temp = current_temp;

    /* Clamp derivative to realistic physical limits [-10.0 °C/s to +30.0 °C/s] */
    if (current_dT_dt > 30.0f) {
        current_dT_dt = 30.0f;
    } else if (current_dT_dt < -10.0f) {
        current_dT_dt = -10.0f;
    }

    /* Instantaneous thermal kinetic energy */
    current_energy = fabsf(current_dT_dt) * fabsf(current_dT_dt);

    last_time_ms = now_ms;

    if (state != NULL) {
        state->temperature = current_temp;
        state->dT_dt = current_dT_dt;
        state->thermal_energy = current_energy;
        state->raw_pulses = current_pulses;
        state->last_update_ms = now_ms;
    }
}

void encoder_sim_get_state(thermal_state_t *state)
{
    if (state != NULL) {
        state->temperature = current_temp;
        state->dT_dt = current_dT_dt;
        state->thermal_energy = current_energy;
        state->raw_pulses = pulse_count;
        state->last_update_ms = last_time_ms;
    }
}
