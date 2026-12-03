#include "seismic_sensor.h"
#include <zephyr/drivers/sensor.h>
#include <zephyr/drivers/adc.h>
#include <zephyr/logging/log.h>
#include <math.h>

LOG_MODULE_REGISTER(seismic_sensor, LOG_LEVEL_INF);

#define STANDARD_GRAVITY 9.80665f

static const struct device *const mpu6050_dev = DEVICE_DT_GET_ANY(invensense_mpu6050);
static const struct device *const adc_dev = DEVICE_DT_GET(DT_NODELABEL(adc));

#define ADC_CHANNEL 0
#define ADC_RESOLUTION 12

static int16_t adc_sample_buffer[1];

static struct adc_channel_cfg channel_cfg = {
    .gain = ADC_GAIN_1,
    .reference = ADC_REF_INTERNAL,
    .acquisition_time = ADC_ACQ_TIME_DEFAULT,
    .channel_id = ADC_CHANNEL,
};

static const struct adc_sequence sequence = {
    .channels = BIT(ADC_CHANNEL),
    .buffer = adc_sample_buffer,
    .buffer_size = sizeof(adc_sample_buffer),
    .resolution = ADC_RESOLUTION,
};

int seismic_sensor_init(void)
{
    int ret;

    // 1. Check MPU-6050 IMU
    if (!device_is_ready(mpu6050_dev)) {
        LOG_ERR("MPU-6050 device not ready on I2C0");
        return -ENODEV;
    }
    LOG_INF("MPU-6050 6-Axis Motion Sensor ready");

    // 2. Check and configure ADC for Potentiometer (GP26 / ADC0)
    if (!device_is_ready(adc_dev)) {
        LOG_ERR("ADC device not ready");
        return -ENODEV;
    }

    ret = adc_channel_setup(adc_dev, &channel_cfg);
    if (ret < 0) {
        LOG_ERR("Failed to setup ADC Channel %d: %d", ADC_CHANNEL, ret);
        return ret;
    }
    LOG_INF("ADC0 Potentiometer Sensitivity Calibrator ready on GP26");

    return 0;
}

int seismic_sensor_read(seismic_reading_t *reading)
{
    int ret;
    struct sensor_value accel[3];

    if (reading == NULL) {
        return -EINVAL;
    }

    // 1. Fetch MPU-6050 accelerometer samples
    ret = sensor_sample_fetch(mpu6050_dev);
    if (ret < 0) {
        LOG_ERR("Failed to fetch MPU-6050 sample: %d", ret);
        return ret;
    }

    sensor_channel_get(mpu6050_dev, SENSOR_CHAN_ACCEL_XYZ, accel);

    reading->ax = (float)sensor_value_to_double(&accel[0]);
    reading->ay = (float)sensor_value_to_double(&accel[1]);
    reading->az = (float)sensor_value_to_double(&accel[2]);

    // Calculate dynamic vector magnitude (subtracting 1g static gravity)
    float total_magnitude = sqrtf((reading->ax * reading->ax) +
                                  (reading->ay * reading->ay) +
                                  (reading->az * reading->az));
    reading->amag = fabsf(total_magnitude - STANDARD_GRAVITY);

    // 2. Read Potentiometer ADC (GP26 / ADC0)
    ret = adc_read(adc_dev, &sequence);
    if (ret == 0) {
        int16_t raw_val = adc_sample_buffer[0];
        if (raw_val < 0) raw_val = 0;
        if (raw_val > 4095) raw_val = 4095;
        reading->raw_adc = (uint16_t)raw_val;

        // Map 0 - 4095 to 0.2x (Low sensitivity) to 3.0x (High Richter sensitivity)
        reading->sensitivity_factor = 0.2f + (((float)raw_val / 4095.0f) * 2.8f);
    } else {
        reading->raw_adc = 2048;
        reading->sensitivity_factor = 1.0f; // Default 1.0x
    }

    reading->timestamp_ms = k_uptime_get();
    return 0;
}
