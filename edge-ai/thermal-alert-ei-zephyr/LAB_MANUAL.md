# EXPERIMENT NO. 02
## DEPARTMENT OF COMPUTER SCIENCE & ENGINEERING / ELECTRONICS & COMMUNICATION
### EMBEDDED SYSTEMS & EDGE AI LABORATORY

---

# TITLE:
### Predictive Industrial Motor Thermal Runaway Guard & Adaptive Cooling Using Edge AI (TinyML) on Raspberry Pi Pico 2 W (RP2350) and Zephyr RTOS

---

## 1. AIM & OBJECTIVE
To design, train, and deploy an on-device Edge AI predictive thermal guard on the **Raspberry Pi Pico 2 W (RP2350 ARM Cortex-M33)** running **Zephyr RTOS**. The system models non-linear thermal physics via rotary encoder quadrature interrupts, captures live multi-variate telemetry (`temperature`, $\frac{dT}{dt}$, `thermal_energy`), trains an **INT8 Quantized Neural Network with Spectral DSP Feature Extraction** in Edge Impulse, and executes a real-time sliding-window inference loop to dynamically throttle a DC cooling fan and alert system with sub-10ms latency.

---

## 2. APPARATUS & SPECIFICATIONS

### A. Hardware Components:
1. **Target Board**: Raspberry Pi Pico 2 W (Dual-Core ARM Cortex-M33 @ 150 MHz, 520 KB SRAM, 4 MB Flash).
2. **Rotary Encoder**: 3-pin Quadrature Rotary Encoder (EC11) with integrated Push-Button Switch.
3. **Visual Indicators**: 3× Discrete LEDs (Green = Normal, Yellow = Warning, Red = Runaway).
4. **Acoustic Actuator**: 1× Passive Piezoelectric Buzzer.
5. **Motor Actuator**: 1× 5V DC Motor with Fan Blade driven via L293D H-Bridge Motor Driver.
6. **Connecting Accessories**: Solderless Breadboard, Male-to-Male / Male-to-Female Jumper Wires, Micro-USB Cable.

### B. Software & Development Tools:
1. **Operating System & Toolchain**: Zephyr RTOS v3.7+, `west` meta-tool, CMake 3.20+, Ninja build system.
2. **Compiler**: GNU ARM Embedded Toolchain (`arm-none-eabi-gcc` 15.3.1).
3. **ML Platform**: Edge Impulse Studio (EON Compiler, TensorFlow Lite for Microcontrollers).
4. **Data Logger**: Python 3.12 (`pyserial`).
5. **Serial Monitor**: Thonny / VS Code Serial Monitor (115200 baud, 8-N-1).

---

## 3. PIN CONNECTION & INTERFACING TABLE

| Peripheral Component | Component Pin | Pico 2 W GPIO Pin | Devicetree Node Alias | Pin Function / Mode |
| :--- | :--- | :--- | :--- | :--- |
| **Rotary Encoder** | CLK (Phase A) | **GP10** | `enc-clk` | GPIO Input with Internal Pull-Up, Dual-Edge Interrupt |
| **Rotary Encoder** | DT (Phase B) | **GP11** | `enc-dt` | GPIO Input with Internal Pull-Up, Dual-Edge Interrupt |
| **Rotary Encoder** | SW (Push Switch)| **GP12** | `enc-sw` | GPIO Input with Internal Pull-Up, Falling-Edge Reset |
| **Status LED** | Green Anode | **GP16** | `led-green` | GPIO Output Active High (Normal Operation) |
| **Status LED** | Yellow Anode | **GP17** | `led-yellow` | GPIO Output Active High (Normal Load Heating) |
| **Status LED** | Red Anode | **GP18** | `led-red` | GPIO Output Active High (Emergency Thermal Runaway) |
| **Piezo Buzzer** | Positive (+) | **GP19** | `buzzer` | GPIO Output Active High (Pulsed Acoustic Siren) |
| **L293D Motor Driver**| IN1 | **GP20** | `fan-in1` | GPIO Output Active High (Direction Forward) |
| **L293D Motor Driver**| IN2 | **GP21** | `fan-in2` | GPIO Output Active Low (Grounded) |
| **L293D Motor Driver**| EN12 (Enable/PWM) | **GP22** | `fan-en12` | GPIO Output (Software PWM Speed Throttling) |

---

## 4. THEORETICAL BACKGROUND

### A. Non-Linear Thermal Runaway Physics
In heavy industrial machinery (electric vehicles, CNC spindles, battery storage systems), heat generation does not follow static linear steps. It is governed by **Joule's Heating ($P = I^2 R$)** and **Frictional Power ($P = \tau \cdot \omega$)**:
$$\frac{dT}{dt} = \dot{Q}_{\text{in}}(\omega^2) - k \cdot (T - T_{\text{ambient}})$$
* **Low Speed Rotation (Normal Load)**: Generates steady linear heat ($\Delta T \approx +1.0^\circ\text{C}/\text{s} \text{ to } +3.0^\circ\text{C}/\text{s}$).
* **High Speed Rotation (Thermal Runaway Surge)**: Quadratic power dissipation ($\Delta T \propto \text{speed}^2$), accelerating heat up to $+30.0^\circ\text{C}/\text{s}$.
* **Newton's Cooling**: Radiates heat back to room temperature ($25^\circ\text{C}$) at a rate of 3%/second.

### B. Why Machine Learning is Superior to Rule-Based `if-else`
* **Static Thresholds Fail**: A hardcoded `temp > 60°C` causes false alarms in hot climates ($45^\circ\text{C}$ ambient) and reacts dangerously late in cold climates ($0^\circ\text{C}$ ambient).
* **Intent vs. Failure**: An ML classifier evaluates the **temporal trajectory waveform** over a 1.0-second window, distinguishing between planned heavy torque curves and catastrophic friction bearing failure.

### C. Edge Impulse TinyML Architecture
```
┌─────────────────┐      ┌─────────────────────────┐      ┌─────────────────────────┐      ┌──────────────────┐
│  3-Axis Signal  │ ───> │  Spectral Analysis DSP  │ ───> │ INT8 Quantized Neural   │ ───> │ Class Output &   │
│  (T, dT/dt, E)  │      │  (Mean, RMS, FFT Power) │      │ Network (3 Dense Layers)│      │ Policy Actuation │
└─────────────────┘      └─────────────────────────┘      └─────────────────────────┘      └──────────────────┘
```

---

## 5. SYSTEM ARCHITECTURE & FLOWCHART

```
                      ┌────────────────────────────────────────┐
                      │             SYSTEM STARTUP             │
                      │  Init Zephyr RTOS, USB CDC-ACM, GPIOs  │
                      └──────────────────┬─────────────────────┘
                                         │
                                         ▼
                      ┌────────────────────────────────────────┐
                      │       20 Hz PERIODIC SAMPLE LOOP       │
                      │  Read Encoder State & Update Physics   │
                      │     (T, dT/dt, E) every 50ms tick      │
                      └──────────────────┬─────────────────────┘
                                         │
                                         ▼
                      ┌────────────────────────────────────────┐
                      │    CONTINUOUS SLIDING WINDOW BUFFER    │
                      │  Append new sample, shift old (memmove)│
                      │     Buffer Size: 20 samples (1.0s)     │
                      └──────────────────┬─────────────────────┘
                                         │
                                         ▼
                            [ Is 200ms Slide Reached? ]
                                   │              │
                                  YES             NO ──> (Wait for next 50ms tick)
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
                      │     TEMPORAL HYSTERESIS & ACTUATION    │
                      │ • Normal  (>60%): Green LED, Fan OFF   │
                      │ • Heating (>50%): Yellow LED, Fan 40%  │
                      │ • Runaway (>55%): Red LED, Fan 100%,   │
                      │                   Buzzer Siren ON      │
                      └──────────────────┬─────────────────────┘
                                         │
                                         ▼
                      ┌────────────────────────────────────────┐
                      │        INSTANT EMERGENCY RESET         │
                      │ If SW Pressed: Flush Buffer, Reset 25°C│
                      └────────────────────────────────────────┘
```

---

## 6. SOURCE CODE IMPLEMENTATION

### A. Devicetree Overlay (`app.overlay`)
```devicetree
/ {
	chosen {
		zephyr,console = &cdc_acm_uart0;
	};

	aliases {
		enc-clk = &enc_clk;
		enc-dt = &enc_dt;
		enc-sw = &enc_sw;
		led-green = &led_green;
		led-yellow = &led_yellow;
		led-red = &led_red;
		buzzer = &buzzer_pin;
		fan-in1 = &fan_in1_pin;
		fan-in2 = &fan_in2_pin;
		fan-en12 = &fan_en12_pin;
	};

	thermal_inputs {
		compatible = "gpio-keys";
		enc_clk: enc_clk { gpios = <&gpio0 10 (GPIO_ACTIVE_LOW | GPIO_PULL_UP)>; };
		enc_dt: enc_dt   { gpios = <&gpio0 11 (GPIO_ACTIVE_LOW | GPIO_PULL_UP)>; };
		enc_sw: enc_sw   { gpios = <&gpio0 12 (GPIO_ACTIVE_LOW | GPIO_PULL_UP)>; };
	};

	thermal_outputs {
		compatible = "gpio-leds";
		led_green: led_green   { gpios = <&gpio0 16 GPIO_ACTIVE_HIGH>; };
		led_yellow: led_yellow { gpios = <&gpio0 17 GPIO_ACTIVE_HIGH>; };
		led_red: led_red       { gpios = <&gpio0 18 GPIO_ACTIVE_HIGH>; };
		buzzer_pin: buzzer_pin { gpios = <&gpio0 19 GPIO_ACTIVE_HIGH>; };
		fan_in1_pin: fan_in1   { gpios = <&gpio0 20 GPIO_ACTIVE_HIGH>; };
		fan_in2_pin: fan_in2   { gpios = <&gpio0 21 GPIO_ACTIVE_HIGH>; };
		fan_en12_pin: fan_en12 { gpios = <&gpio0 22 GPIO_ACTIVE_HIGH>; };
	};
};

&zephyr_udc0 {
	cdc_acm_uart0: cdc_acm_uart0 {
		compatible = "zephyr,cdc-acm-uart";
	};
};
```

---

### B. Core Real-Time AI Inference Loop (`src/main.cpp`)
```cpp
// --- Real-Time Continuous Sliding Window Inference ---
while (1) {
    int64_t loop_start = k_uptime_get();

    // 1. Update simulated thermal physics & actuator ticks
    encoder_sim_update(&state);
    actuators_process_tick();

    // 2. Immediate zero-latency reset handler
    if (encoder_sim_check_reset_event()) {
        for (size_t i = 0; i < NUM_SAMPLES_PER_INFERENCE; i++) {
            features_buffer[i * 3 + 0] = 25.0f;
            features_buffer[i * 3 + 1] = 0.0f;
            features_buffer[i * 3 + 2] = 0.0f;
        }
        runaway_confirm_count = 0;
        current_ai_state = ALERT_LEVEL_NORMAL;
        actuators_set_alert(ALERT_LEVEL_NORMAL);
        printk(">>> [RESET BUTTON] Instant System Reset to 25.0°C! <<<\n");
    }

    // 3. Shift rolling buffer by 1 sample (50ms)
    memmove(features_buffer, features_buffer + 3,
            (EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE - 3) * sizeof(float));

    size_t last_idx = (NUM_SAMPLES_PER_INFERENCE - 1) * 3;
    features_buffer[last_idx + 0] = state.temperature;
    features_buffer[last_idx + 1] = state.dT_dt;
    features_buffer[last_idx + 2] = state.thermal_energy;

    new_samples_since_inference++;

    // 4. Trigger Edge Impulse AI Inference every 200ms (SLIDE_SAMPLES = 4)
    if (new_samples_since_inference >= SLIDE_SAMPLES) {
        new_samples_since_inference = 0;

        EI_IMPULSE_ERROR res = run_classifier(&signal, &result, false);
        if (res == EI_IMPULSE_OK) {
            float prob_normal  = result.classification[1].value;
            float prob_load    = result.classification[0].value;
            float prob_runaway = result.classification[2].value;

            // Temporal Hysteresis & Safety Policy
            if (prob_runaway > 0.55f) {
                runaway_confirm_count++;
            } else if (runaway_confirm_count > 0) {
                runaway_confirm_count--;
            }

            if (runaway_confirm_count >= 2 || (prob_runaway > 0.70f && state.temperature > 50.0f)) {
                current_ai_state = ALERT_LEVEL_RUNAWAY;
            } else if (current_ai_state == ALERT_LEVEL_RUNAWAY && state.temperature > 65.0f) {
                current_ai_state = ALERT_LEVEL_RUNAWAY; // Retain cooling
            } else if (prob_load > 0.45f || state.temperature > 35.0f) {
                current_ai_state = ALERT_LEVEL_LOAD_HEATING;
            } else {
                current_ai_state = ALERT_LEVEL_NORMAL;
            }

            actuators_set_alert(current_ai_state);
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
* **Validation Accuracy**: **`90.6%`**
* **Validation Loss**: **`0.26`**
* **Quantization**: **`INT8`** (Optimized for ARM Cortex-M33)

### B. Confusion Matrix Table:
| Actual \ Predicted | `load_heating` | `normal` | `runaway` | Class F1-Score |
| :--- | :---: | :---: | :---: | :---: |
| **`load_heating`** | **64.3%** | 0.0% | 35.7% | 0.67 |
| **`normal`** | 0.0% | **100.0%** | 0.0% | **1.00** |
| **`runaway`** | 9.1% | 0.0% | **90.9%** | **0.90** |

---

### C. On-Device Real-Time Benchmark Metrics:

| Performance Metric | Measured Value | Industry Target / Spec |
| :--- | :--- | :--- |
| **DSP Spectral Feature Extraction Time** | **`5 ms`** | $< 20\text{ ms}$ |
| **Neural Network Inference Time** | **`1 ms`** | $< 10\text{ ms}$ |
| **Total Pipeline Latency** | **`6 ms`** | Real-Time Capable |
| **Flash Memory Utilization** | **`125.6 KB`** (3.0% of 4MB) | Ultra-Compact |
| **RAM Memory Utilization** | **`58.4 KB`** (10.9% of 520KB) | Low Resource Footprint |
| **Inference Window Size** | **`1000 ms`** (20 samples @ 20Hz) | Continuous Rolling Buffer |
| **Sliding Window Stride** | **`200 ms`** (4 samples) | Fast Dynamic Response |

---

### D. System Telemetry Log:
```text
[AI: NORMAL OPTIMAL   95%] Temp:  25.0°C | Rate:  +0.0°C/s | Fan: OFF       | Siren: OFF | DSP: 5ms | NN: 1ms
[AI: LOAD HEATING     87%] Temp:  42.5°C | Rate:  +3.5°C/s | Fan: 40% (LOW) | Siren: OFF | DSP: 5ms | NN: 1ms
[AI: THERMAL RUNAWAY 100%] Temp:  89.2°C | Rate: +28.8°C/s | Fan: 100%(ROAR)| Siren: ON  | DSP: 5ms | NN: 1ms
>>> [RESET BUTTON PRESSED] Instant System Reset to 25.0°C! <<<
[AI: NORMAL OPTIMAL   99%] Temp:  25.0°C | Rate:  +0.0°C/s | Fan: OFF       | Siren: OFF | DSP: 5ms | NN: 1ms
```

---

## 8. VIVA-VOCE QUESTIONS & ANSWERS

#### Q1: Why is an Edge AI model used instead of a simple `if (temp > 80)` threshold?
**Answer:** Static temperature thresholds fail in dynamic environments (e.g., high ambient summer vs. cold winter). Furthermore, simple thresholds cannot differentiate between planned heavy torque curves and mechanical bearing failures. Edge AI analyzes the multi-variate trajectory ($\text{Temp}$, $\frac{dT}{dt}$, $\text{Energy}$) across a 1.0-second time window, predicting thermal runaway *before* destructive temperature limits are breached.

#### Q2: What is the purpose of the 16-State Gray Code lookup table in the rotary encoder driver?
**Answer:** Mechanical rotary encoders suffer from contact bounce and signal jitter. The Gray Code transition state machine evaluates dual-edge transitions on both CLK and DT pins simultaneously ($(\text{last\_state} \ll 2) \mid \text{curr\_state}$), filtering out invalid contact bounce glitches and guaranteeing unidirectional $+1$ or $-1$ pulse counting.

#### Q3: Why is INT8 Quantization critical for TinyML deployment on ARM Cortex-M33?
**Answer:** INT8 quantization converts 32-bit floating-point weights and activations into 8-bit integers. This reduces model RAM and Flash footprint by $4\times$, eliminates floating-point emulation overhead, and enables SIMD acceleration on the Cortex-M33 core, achieving a 1ms inference latency.

#### Q4: Why does the system implement a 200ms sliding window rather than waiting 1.0s between inferences?
**Answer:** A non-overlapping 1.0-second window would create a 1000ms detection lag. By using a rolling buffer with a 200ms slide stride (`memmove`), the AI updates its prediction 5 times per second, providing instantaneous reaction to thermal runaway events.

#### Q5: How does the software PWM control the DC cooling fan speed in Zephyr RTOS?
**Answer:** The L293D motor driver enable pin (`EN12`) is modulated in `actuators_process_tick()` using a 10-step duty cycle counter. For normal load heating (Yellow), a 40% duty cycle is applied; for thermal runaway (Red), a continuous 100% duty cycle is asserted.

---

## 9. CONCLUSION
The predictive industrial thermal runaway guard was successfully developed and deployed on the Raspberry Pi Pico 2 W using Zephyr RTOS and Edge Impulse. The system demonstrated real-time thermal trajectory perception with an overall validation accuracy of **90.6%** and an inference latency of **6 ms** (5ms DSP + 1ms NN), successfully coordinating multi-tiered visual, acoustic, and motor cooling actuators.
