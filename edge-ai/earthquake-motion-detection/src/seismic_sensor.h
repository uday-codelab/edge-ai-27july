#ifndef SEISMIC_SENSOR_H_
#define SEISMIC_SENSOR_H_

#include <zephyr/kernel.h>
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    float ax;                  /* Linear acceleration X (m/s^2) */
    float ay;                  /* Linear acceleration Y (m/s^2) */
    float az;                  /* Linear acceleration Z (m/s^2) */
    float amag;                /* Dynamic acceleration vector magnitude (m/s^2) */
    float sensitivity_factor;  /* Potentiometer Richter sensitivity scale (0.2x to 3.0x) */
    uint16_t raw_adc;          /* Raw 12-bit ADC value (0 - 4095) */
    int64_t timestamp_ms;      /* Timestamp in ms */
} seismic_reading_t;

/**
 * @brief Initialize MPU6050 IMU and ADC0 Potentiometer
 * @return 0 on success, negative errno on failure
 */
int seismic_sensor_init(void);

/**
 * @brief Read live MPU6050 and ADC Potentiometer data
 * @param reading Output pointer to seismic reading structure
 * @return 0 on success, negative errno on failure
 */
int seismic_sensor_read(seismic_reading_t *reading);

#ifdef __cplusplus
}
#endif

#endif /* SEISMIC_SENSOR_H_ */
