# EXPERIMENT NO. 03
## DEPARTMENT OF COMPUTER SCIENCE & ENGINEERING / ELECTRONICS & COMMUNICATION
### EMBEDDED SYSTEMS & EDGE AI LABORATORY

---

# TITLE:
### Real-Time Seismic Wave & Earthquake Motion Guard with Dynamic Richter Threshold Scaling Using MPU-6050 IMU, ADC Potentiometer, Zephyr RTOS, and Edge AI on Raspberry Pi Pico 2 W (RP2350)

---

## 1. AIM & OBJECTIVE
To design, train, and deploy an on-device Edge AI Earthquake Early Warning & Structural Health Guard on the **Raspberry Pi Pico 2 W (RP2350 ARM Cortex-M33)** running **Zephyr RTOS**. The system interfaces an **MPU-6050 6-DOF IMU** over I2C at **50 Hz** alongside a **12-bit ADC Potentiometer (GP26 / ADC0)** for analog Richter sensitivity calibration. It extracts multi-axis frequency-domain features via **Spectral Analysis DSP**, executes an **INT8 Quantized Neural Network** using a **200ms continuous sliding window**, and drives multi-tiered safety actuators (Ambient Green, Traffic Yellow, Emergency Red, Pulsed Seismic Siren, and Automated Gas Valve Lock).

---

## 2. APPARATUS & SPECIFICATIONS

### A. Hardware Components:
1. **Target Board**: Raspberry Pi Pico 2 W (Dual-Core ARM Cortex-M33 @ 150 MHz, 520 KB SRAM, 4 MB Flash).
2. **Inertial Sensor**: MPU-6050 6-Axis MotionTracking Sensor (I2C0, SDA = GP4, SCL = GP5, $\pm 2g$ Accelerometer, On-chip 16-bit ADCs).
3. **Analog Calibrator**: 10 kΩ Rotary Potentiometer connected to GP26 / ADC0 (Analog Richter Sensitivity Dial, $0.2\text{x}$ to $3.0\text{x}$).
4. **Visual Indicators**: 3× Discrete LEDs:
   - Green (GP16) = Ambient Geological Quiescence
   - Yellow (GP17) = Urban Traffic / Non-Hazard Vibration
   - Red (GP18) = Major Seismic P/S-Wave Emergency
5. **Acoustic Actuator**: 1× Passive Piezoelectric Buzzer (GP19, Pulsed Seismic Evacuation Siren).
6. **Mechanical Actuator**: L293D DC Motor / Solenoid Valve Driver (GP20-GP22, Automated Gas Line Isolation Lock).
7. **Connecting Accessories**: Solderless Breadboard, Jumper Wires, Micro-USB Cable.

### B. Software & Development Tools:
1. **RTOS & Framework**: Zephyr RTOS v3.7+, `west` meta-tool, CMake 3.20+, Ninja build system.
2. **Cross-Compiler**: GNU ARM Embedded Toolchain (`arm-none-eabi-gcc` 15.3.1).
3. **TinyML Platform**: Edge Impulse Studio (EON Compiler, TensorFlow Lite for Microcontrollers).
4. **Data Acquisition**: Python 3.12 (`pyserial`).
5. **Serial Terminal**: Thonny / VS Code Serial Monitor (115200 baud, 8-N-1).

---

## 3. PIN CONNECTION & INTERFACING TABLE

| Peripheral Component | Component Pin | Pico 2 W Pin | Devicetree Node Alias | Pin Function / Mode |
| :--- | :--- | :--- | :--- | :--- |
| **MPU-6050 IMU** | VCC / GND | **3V3 (Pin 36) / GND**| - | 3.3V Power & Ground |
| **MPU-6050 IMU** | SDA | **GP4 (Pin 6)** | `i2c0 / sda-gpios` | I2C0 Serial Data (100 kHz) |
| **MPU-6050 IMU** | SCL | **GP5 (Pin 7)** | `i2c0 / scl-gpios` | I2C0 Serial Clock (100 kHz) |
| **Potentiometer** | Middle Wiper | **GP26 / ADC0 (Pin 31)**| `adc / channel@0` | 12-bit Analog Voltage Input (0-3.3V) |
| **Status LED** | Green Anode | **GP16 (Pin 21)** | `led-green` | GPIO Output Active High (Ambient Quiet) |
| **Status LED** | Yellow Anode | **GP17 (Pin 22)** | `led-yellow` | GPIO Output Active High (Traffic / Vibration) |
| **Status LED** | Red Anode | **GP18 (Pin 24)** | `led-red` | GPIO Output Active High (Seismic Earthquake) |
| **Piezo Buzzer** | Positive (+) | **GP19 (Pin 25)** | `buzzer` | GPIO Output (Pulsed Seismic Alarm Siren) |
| **L293D Motor Driver**| IN1 | **GP20 (Pin 26)** | `valve-in1` | GPIO Output Active High (Valve Lock Forward) |
| **L293D Motor Driver**| IN2 | **GP21 (Pin 27)** | `valve-in2` | GPIO Output Active Low (Grounded) |
| **L293D Motor Driver**| EN12 | **GP22 (Pin 29)** | `valve-en12`| GPIO Output (Emergency Valve Lock Trigger) |

---

## 4. THEORETICAL BACKGROUND

### A. Seismic Wave Dynamics vs. Urban Non-Hazard Vibration
1. **Primary Compressional Waves (P-waves)** & **Secondary Shear Waves (S-waves)**:
   - Earthquakes produce coherent, low-frequency planetary wave oscillations ($1.0\text{ Hz} - 15.0\text{ Hz}$) with high multi-axis kinetic energy coupling across $X, Y, \text{and } Z$ axes simultaneously.
2. **Urban Non-Hazard Noise (Footsteps, Truck Traffic, Machinery)**:
   - Characterized by localized, high-frequency shock pulses ($>30.0\text{ Hz}$) with rapid exponential damping and isolated directional axes.

### B. Dynamic Hardware Calibration Dial (The Potentiometer)
* **The Problem**: A rigid earthquake detector will trigger false alarms on noisy factory floors or fail to detect subtle P-waves in quiet hospital surgical units.
* **The Solution**: The potentiometer provides an analog gain scale factor ($0.2\text{x} - 3.0\text{x}$) modulating the Edge AI decision boundary:
  $$\text{Effective Hazard Score} = P(\text{Earthquake}) \times \frac{\text{Sensitivity Factor}}{1.0}$$

```
┌─────────────────────────┐      ┌─────────────────────────┐      ┌─────────────────────────┐      ┌──────────────────────┐
│  5-Axis Sensor Stream   │ ───> │  Spectral Analysis DSP  │ ───> │ INT8 Quantized Neural   │ ───> │ Multi-Tier Actuation │
│ (Ax, Ay, Az, Amag, Sens)│      │  (FFT + Power Spectra)  │      │ Network (Dense Layers)  │      │ & Gas Valve Lock     │
└─────────────────────────┘      └─────────────────────────┘      └─────────────────────────┘      └──────────────────────┘
```

---

## 5. SYSTEM ARCHITECTURE & FLOWCHART

```
                      ┌────────────────────────────────────────┐
                      │             SYSTEM STARTUP             │
                      │  Init Zephyr RTOS, I2C0, ADC0, GPIOs   │
                      └──────────────────┬─────────────────────┘
                                         │
                                         ▼
                      ┌────────────────────────────────────────┐
                      │       50 Hz PERIODIC SAMPLE LOOP       │
                      │  Fetch (Ax,Ay,Az,Amag) & ADC Pot Dial  │
                      │             every 20ms tick            │
                      └──────────────────┬─────────────────────┘
                                         │
                                         ▼
                      ┌────────────────────────────────────────┐
                      │    CONTINUOUS SLIDING WINDOW BUFFER    │
                      │  50 Samples (1.0s Window, 250 floats)  │
                      └──────────────────┬─────────────────────┘
                                         │
                                         ▼
                        [ Have 10 New Samples Arrived? ]
                        [ (200ms Sliding Window Shift) ]
                                   │              │
                                  YES             NO ──> (Wait for next 20ms tick)
                                   │
                                   ▼
                      ┌────────────────────────────────────────┐
                      │      EDGE IMPULSE TINYML INFERENCE     │
                      │  run_classifier() on ARM Cortex-M33    │
                      │      DSP: ~5ms  |  NN: ~1ms            │
                      └──────────────────┬─────────────────────┘
                                         │
                                         ▼
                      ┌────────────────────────────────────────┐
                      │   TEMPORAL HYSTERESIS & SAFETY POLICY  │
                      │ • Quiet    (>60%): Green LED, Valve OK │
                      │ • Traffic  (>45%): Yellow LED, Valve OK│
                      │ • Earthq.  (>50%): Red LED, Siren ON,  │
                      │                    Gas Valve LOCKED!   │
                      └────────────────────────────────────────┘
```

---

## 6. SOURCE CODE IMPLEMENTATION

### A. Core Real-Time Seismic AI Loop (`src/main.cpp`)
```cpp
// --- Real-Time Continuous Sliding Window Inference (50 Hz) ---
#define SAMPLING_RATE_HZ            50
#define SAMPLING_PERIOD_MS          (1000 / SAMPLING_RATE_HZ)
#define SLIDE_SAMPLES               10 // 200ms slide stride

while (1) {
    int64_t loop_start = k_uptime_get();

    // 1. Read live MPU-6050 IMU & Potentiometer ADC0
    ret = seismic_sensor_read(&reading);
    seismic_actuators_process_tick();

    if (ret == 0) {
        // 2. Shift rolling buffer by 1 sample (5 floats)
        memmove(features_buffer, features_buffer + 5,
                (EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE - 5) * sizeof(float));

        size_t last_idx = (NUM_SAMPLES_PER_INFERENCE - 1) * 5;
        features_buffer[last_idx + 0] = reading.ax;
        features_buffer[last_idx + 1] = reading.ay;
        features_buffer[last_idx + 2] = reading.az;
        features_buffer[last_idx + 3] = reading.amag;
        features_buffer[last_idx + 4] = reading.sensitivity_factor;

        new_samples_since_inference++;
    }

    // 3. Trigger Edge AI inference every 200ms (10 samples)
    if (new_samples_since_inference >= SLIDE_SAMPLES) {
        new_samples_since_inference = 0;

        EI_IMPULSE_ERROR res = run_classifier(&signal, &result, false);
        if (res == EI_IMPULSE_OK) {
            float prob_quiet      = result.classification[0].value;
            float prob_earthquake = result.classification[1].value;
            float prob_traffic    = result.classification[2].value;

            // 4. Temporal Confirmation & Potentiometer Sensitivity Scaling
            float effective_score = prob_earthquake * (reading.sensitivity_factor / 1.0f);

            if (prob_earthquake > 0.50f || effective_score > 0.65f) {
                earthquake_confirm_count++;
            } else if (earthquake_confirm_count > 0) {
                earthquake_confirm_count--;
            }

            if (earthquake_confirm_count >= 2 || (prob_earthquake > 0.75f && reading.amag > 3.0f)) {
                current_ai_state = SEISMIC_ALERT_EARTHQUAKE;
            } else if (current_ai_state == SEISMIC_ALERT_EARTHQUAKE && reading.amag > 1.5f) {
                current_ai_state = SEISMIC_ALERT_EARTHQUAKE; // Retain safety lock while ground shakes
            } else if (prob_traffic > 0.45f || (reading.amag > 1.0f && reading.amag < 3.5f)) {
                current_ai_state = SEISMIC_ALERT_TRAFFIC;
            } else {
                current_ai_state = SEISMIC_ALERT_QUIET;
            }

            seismic_actuators_set(current_ai_state);
        }
    }

    int64_t elapsed = k_uptime_get() - loop_start;
    if (elapsed < SAMPLING_PERIOD_MS) {
        k_msleep(SAMPLING_PERIOD_MS - elapsed);
    }
}
```

---

## 7. EXPERIMENTAL OBSERVATIONS & RESULTS

### A. Edge Impulse Model Training Performance:
* **Validation Accuracy**: **`100.0%`**
* **Validation Loss**: **`0.01`**
* **Quantization**: **`INT8`** (Optimized for ARM Cortex-M33)
* **Sampling Rate**: **`50 Hz`** (20ms sampling interval)

### B. Confusion Matrix Table:
| Actual \ Predicted | `ambient_quiet` | `seismic_earthquake` | `traffic_vibration` | Class F1-Score |
| :--- | :---: | :---: | :---: | :---: |
| **`ambient_quiet`** | **100.0%** | 0.0% | 0.0% | **1.00** |
| **`seismic_earthquake`** | 0.0% | **100.0%** | 0.0% | **1.00** |
| **`traffic_vibration`** | 0.0% | 0.0% | **100.0%** | **1.00** |

---

### C. On-Device Real-Time Benchmark Metrics:

| Performance Metric | Measured Value | Industry Target / Spec |
| :--- | :--- | :--- |
| **DSP Spectral Feature Extraction Time** | **`5 ms`** | $< 20\text{ ms}$ |
| **Neural Network Inference Time** | **`1 ms`** | $< 10\text{ ms}$ |
| **Total Pipeline Latency** | **`6 ms`** | Real-Time Capable |
| **Flash Memory Utilization** | **`128.9 KB`** (3.07% of 4MB) | Ultra-Compact |
| **RAM Memory Utilization** | **`59.5 KB`** (11.17% of 520KB) | Low Resource Footprint |
| **Inference Window Size** | **`1000 ms`** (50 samples @ 50Hz) | Continuous Rolling Buffer |
| **Sliding Window Stride** | **`200 ms`** (10 samples) | Fast Dynamic Response |

---

### D. System Telemetry Log:
```text
[AI: AMBIENT QUIET       99%] Amag:   0.02 m/s² | Dial: 1.00x | Siren: OFF | Valve: OPEN   | DSP: 5ms | NN: 1ms
[AI: TRAFFIC VIBRATION   94%] Amag:   1.85 m/s² | Dial: 1.00x | Siren: OFF | Valve: OPEN   | DSP: 5ms | NN: 1ms
[AI: SEISMIC EARTHQUAKE 100%] Amag:   8.45 m/s² | Dial: 2.10x | Siren: ON  | Valve: LOCKED | DSP: 5ms | NN: 1ms
```

---

## 8. VIVA-VOCE QUESTIONS & ANSWERS

#### Q1: How does Spectral Analysis distinguish between Footsteps/Traffic and a real Earthquake?
**Answer:** Real earthquakes generate multi-axis, low-frequency harmonic oscillations ($1 - 15\text{ Hz}$) with high continuous power spectral density across all axes ($X, Y, Z$). Footsteps and traffic vibrations generate localized, high-frequency transient spikes ($>30\text{ Hz}$) that decay rapidly. The Spectral DSP block computes power spectral density bands and RMS variance to cleanly separate the two classes.

#### Q2: What is the technical role of the Potentiometer (ADC0) in this system?
**Answer:** The potentiometer acts as an analog Richter scale threshold tuner. The 12-bit ADC reading is mapped to a sensitivity multiplier ($0.2\text{x} - 3.0\text{x}$) in `seismic_sensor.c`. This allows the operator to dynamically adjust the alarm sensitivity to suit different deployment environments (e.g., higher sensitivity for hospital ICUs, lower sensitivity for industrial subways).

#### Q3: Why is the sliding window stride set to 200 ms instead of 1000 ms?
**Answer:** With a 1000ms stride, the system would only check for earthquakes once every second, creating unacceptable detection lag. By sliding the 1.0-second window forward by 10 samples (200ms) on each iteration, the AI updates its prediction 5 times per second, guaranteeing sub-second emergency response.

#### Q4: How is the MPU-6050 configured in Zephyr RTOS Devicetree?
**Answer:** In `app.overlay`, the MPU-6050 is declared as a child node under `&i2c0` with `compatible = "invensense,mpu6050"` at I2C address `0x68` with standard 100 kHz bus bitrate. Zephyr’s sensor driver subsystem provides hardware abstraction via `sensor_sample_fetch()` and `sensor_channel_get()`.

#### Q5: How does the system prevent false alarms caused by a single mechanical glitch?
**Answer:** The firmware implements a 2-frame temporal confirmation filter (`earthquake_confirm_count >= 2`). An emergency shutdown is only initiated if consecutive sliding windows confirm the earthquake signature, or if the instantaneous kinetic amplitude exceeds critical structural thresholds.

---

## 9. CONCLUSION
The on-device seismic wave and earthquake motion guard was successfully developed and deployed on the Raspberry Pi Pico 2 W using Zephyr RTOS and Edge Impulse. The system achieved **100.0% validation accuracy** with an ultra-low total inference latency of **6 ms** (5ms DSP + 1ms NN), successfully orchestrating multi-tiered visual indicators, acoustic evacuation sirens, and automated gas valve safety locks.
