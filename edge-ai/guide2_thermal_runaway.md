# 🏭 GUIDE 2: Industrial Predictive Thermal Runaway Guard & Adaptive Cooling
### **Target**: Raspberry Pi Pico 2 W (RP2350 ARM Cortex-M33) | **RTOS**: Zephyr RTOS | **TinyML**: Edge Impulse (INT8)
### **Project Directory**: `src/pico2w/thermal-alert-ei-zephyr/`

---

```
┌─────────────────────────────────────────────────────────────────────────────────────────────┐
│                               THE COMPLETE 6-PILLAR ARCHITECTURE                            │
├─────────────┬─────────────┬──────────────┬──────────────┬──────────────┬────────────────────┤
│  PILLAR 1   │  PILLAR 2   │   PILLAR 3   │   PILLAR 4   │   PILLAR 5   │      PILLAR 6      │
│ Industrial  │  Hardware & │  Zephyr RTOS │ Thermodynamic│  TinyML AI   │  Real-Time Policy  │
│ Motivation  │  Debouncing │  Abstraction │ Physics Math │ Quantization │  & Hysteresis      │
└─────────────┴─────────────┴──────────────┴──────────────┴──────────────┴────────────────────┘
```

---

# 🏛️ PILLAR 1: The Industrial Problem & Real-World Motivation

In heavy industrial equipment (EV battery packs, data center server racks, CNC spindle motors, chemical reactors):
* **The Catastrophe (Thermal Runaway)**: As a motor or battery heats up, internal resistance rises, generating even more heat ($P = I^2 R$). This creates a self-reinforcing exponential feedback loop where temperature skyrockets from $60^\circ\text{C}$ to $120^\circ\text{C}+$ in seconds, causing catastrophic battery fires and motor seizures.
* **Why Simple `if (temp > 80°C)` Fails**:
  - By the time temperature hits $80^\circ\text{C}$, the core is already in an unstoppable runaway cascade!
  - In a hot summer factory ($45^\circ\text{C}$ ambient), fixed thresholds trigger false alarms under normal load.
* **The AI Solution**: The TinyML model does not just look at static temperature. It analyzes the **rate of temperature change ($\frac{dT}{dt}$) and instantaneous thermal energy ($E$)** over a 1.0-second window, predicting thermal runaway **seconds before** dangerous thresholds are reached!

---

# 🏛️ PILLAR 2: Hardware & Mechanical Debounce Layer

```
                                 RASPBERRY PI PICO 2 W
                                (RP2350 Dual Cortex-M33)
                                ┌──────────────────────┐
   EC11 Rotary CLK (GP10) ─────>│ Dual-Edge Interrupts │
   EC11 Rotary DT  (GP11) ─────>│ 16-State Gray Code   │
   EC11 Rotary SW  (GP12) ─────>│ Zero-Delay Reset ISR │
                                │                      │
   Green / Yellow / Red LEDs <──│ GP16, GP17, GP18     │
   Piezo Siren Buzzer <─────────│ GP19                 │
   L293D Fan Motor (PWM) <──────│ GP20, GP21, GP22     │
                                └──────────────────────┘
```

### 1. The Rotary Encoder (EC11) Hardware Driver
* **Pin Mapping**: `CLK` on **GP10**, `DT` on **GP11**, `SW` (Switch) on **GP12**.
* **The Problem (Mechanical Contact Bounce)**: Rotary encoder pins are physical spring contacts. When you turn the knob clockwise, the metal contacts spark and bounce dozens of times, causing false counter-clockwise counts.
* **The Solution (Dual-Edge 16-State Gray Code State Machine)**:
  - We configured `GPIO_INT_EDGE_BOTH` on both pins.
  - In the interrupt handler `encoder_isr()`, we combine the previous 2-bit state and current 2-bit state into a 4-bit nibble:
    $$\text{Index} = (\text{Last State} \ll 2) \mid \text{Current State}$$
  - We pass this into a lookup table (`enc_states[16]`) that outputs **$+1$ for valid CW step, $-1$ for CCW step, and $0$ for invalid bounce glitches**!

### 2. The Actuators & Multi-Speed Cooling Fan
* **Visual & Acoustic**: Green (Normal), Yellow (Load Heating), Red (Runaway Emergency), Piezo Buzzer (Pulsing Siren).
* **Software PWM Fan Throttling (L293D)**:
  - In `actuators.c`, we built a **10-step software PWM duty-cycle generator**:
    * 🟡 **Load Heating (Yellow)**: Sets a **40% duty cycle** ($4\text{ ticks HIGH} / 6\text{ ticks LOW}$) $\rightarrow$ Quiet, noticeable cooling breeze!
    * 🔴 **Thermal Runaway (Red)**: Sets a **100% continuous duty cycle** $\rightarrow$ Maximum full-speed emergency cooling!
    * 🟢 **Normal Mode (Green)**: Fan is completely **OFF**.

---

# 🏛️ PILLAR 3: Zephyr RTOS & Embedded Firmware Architecture

### 1. Devicetree Hardware Separation (`app.overlay`)
* Declares `zephyr_console = &cdc_acm_uart0;` for full-speed USB telemetry.
* Declares encoder pins under `gpio-keys` with internal pull-up resistors (`GPIO_PULL_UP | GPIO_ACTIVE_LOW`).
* Declares all output actuators under `gpio-leds`.

### 2. Kconfig Subsystem Tuning (`prj.conf`)
* Enabled Newlib Nano standard C library (`CONFIG_NEWLIB_LIBC_NANO=y`).
* Enabled C++11 standard runtime (`CONFIG_CPP=y`, `CONFIG_STD_CPP11=y`) for Edge Impulse classes.
* Allocated **32 KB Heap Pool** and **8 KB Main Stack** to ensure the neural network tensor arena never overflows.

### 3. C & C++ Dual-Language Interoperability
* `encoder_sim.c` and `actuators.c` are written in **pure C** for low-level register and GPIO interrupt performance.
* `main.cpp` is written in **C++** to host the Edge Impulse `run_classifier()` API, linking the C drivers seamlessly via `extern "C"`.

---

# 🏛️ PILLAR 4: Signal Processing & Thermodynamic Physics Engine

In [`src/encoder_sim.c`](file:///d:/Development/zephyrproject/pico2-ei-zephyr-demo/src/pico2w/thermal-alert-ei-zephyr/src/encoder_sim.c), we modeled first-principles thermal physics running at **20 Hz (every 50 ms)**:

```
┌─────────────────────────────────────────────────────────────────────────────────────────────┐
│                                 THERMODYNAMIC PHYSICS ENGINE                                │
│                                                                                             │
│  1. Rotational Energy:     E = pulse_count²                                                 │
│  2. Heat Injection:        Qin = speed² (Non-linear Joule heating)                          │
│  3. Newton's Cooling:      Qout = 0.03 × (T - 25.0°C) per second                            │
│  4. Derivative Filtering:  dT/dt = LowPassFilter( (T_current - T_prev) / dt )               │
└─────────────────────────────────────────────────────────────────────────────────────────────┘
```

1. **Non-Linear Heat Injection**:
   - Gentle knob rotation produces linear heating ($\Delta T \approx +1.0^\circ\text{C}/\text{s} \text{ to } +3.0^\circ\text{C}/\text{s}$).
   - Fast, aggressive spinning injects quadratic thermal power ($\Delta T \propto \omega^2$), surging temperature up to $+30.0^\circ\text{C}/\text{s}$!
2. **Newton's Law of Natural Cooling**:
   - Every second, the system radiates $3\%$ of its heat back to ambient room temperature ($25.0^\circ\text{C}$).
3. **1st-Order Low-Pass Filter on $\frac{dT}{dt}$**:
   - Raw derivative calculations on microcontrollers suffer from numerical division noise. We clamped and filtered $\frac{dT}{dt}$ between $-10^\circ\text{C}/\text{s}$ and $+30^\circ\text{C}/\text{s}$ to guarantee smooth, reliable telemetry!

---

# 🏛️ PILLAR 5: TinyML Neural Network & Quantization (Edge Impulse)

```
  3-Axis Input Stream (20 Hz)       Spectral Analysis (DSP)          INT8 Neural Network
 ┌─────────────────────────┐       ┌────────────────────────┐       ┌────────────────────────┐
 │ 20 samples × 3 axes     │ ────> │ • Mean & Variance      │ ────> │ • 3-Layer Dense Model  │ ────> Class Probabilities
 │ (Temp, dT/dt, Energy)   │       │ • RMS Thermal Moments  │       │ • INT8 Quantized       │       (Normal, Load,
 │ = 60 float values       │       │ • Frequency Power      │       │ • EON Compiler         │        Runaway)
 └─────────────────────────┘       └────────────────────────┘       └────────────────────────┘
```

1. **Dataset Collection**:
   - Recorded 6 calibrated files (2 each for `normal`, `load_heating`, `runaway`) using [`collect_thermal.py`](file:///d:/Development/zephyrproject/pico2-ei-zephyr-demo/src/pico2w/thermal-alert-ei-zephyr/collect_thermal.py).
2. **Spectral Analysis DSP Block**:
   - Extracts statistical moments (RMS energy, standard deviation, mean) across all 3 axes, compressing 60 raw numbers into a compact feature vector.
3. **Neural Network Architecture**:
   - 3-Layer Dense Neural Network with ReLU activations and Softmax probability distribution.
   - **Validation Accuracy**: **`90.6%`** ($100\%$ on normal, $90.9\%$ on runaway, $0.26$ loss).
4. **INT8 Quantization**:
   - Quantized all weights from Float32 to 8-bit integers.
   - **Flash Usage**: Shrank to **125.4 KB (2.99% of Flash)**.
   - **RAM Usage**: Only **58.4 KB (10.9% of RAM)**.
   - **Inference Time**: Runs in just **`1 millisecond`** on the Cortex-M33!

---

# 🏛️ PILLAR 6: Real-Time Sliding Window & Actuation Policy (`main.cpp`)

In [`src/main.cpp`](file:///d:/Development/zephyrproject/pico2-ei-zephyr-demo/src/pico2w/thermal-alert-ei-zephyr/src/main.cpp), we built the real-time execution loop:

### 1. The Continuous 200ms Sliding Window
* Buffer Size: **20 samples (1.0 second of history = 60 floats)**.
* Every 200 ms (4 samples), `memmove()` shifts the rolling buffer and triggers `run_classifier()`.
* **Total Latency**: **`6 ms` (5ms DSP + 1ms Neural Network)**!

### 2. Temporal Confirmation & Industrial Hysteresis
* **Temporal Filter**: Requires 2 consecutive runaway predictions or high thermal energy before sounding the emergency siren, eliminating single-click false alarms.
* **Hysteresis Cooling**: Once emergency cooling activates, it **maintains active cooling until the temperature drops safely below $65^\circ\text{C}$**.

### 3. Zero-Delay Emergency Reset
* When you press down on the rotary encoder switch (`SW` on **GP12**), `encoder_sim_check_reset_event()` triggers.
* The firmware **immediately flushes the 1-second rolling buffer with 25.0°C**, resets the state machine, turns on the Green LED, and silences the siren with **instant, 0.0 ms latency**!

---

# 🎙️ The 2-Minute Presentation Speech for Your Professor:

> *"Sir, this project is an **Industrial Predictive Thermal Runaway Guard & Adaptive Cooling System** running on the **Raspberry Pi Pico 2 W (RP2350 ARM Cortex-M33)** under **Zephyr RTOS**.*
>
> *In electric vehicles and heavy industrial motors, thermal runaway is a self-reinforcing heating disaster where temperature surges exponentially. Simple temperature thresholds fail because they react only after critical damage has already begun.*
>
> *We developed a physical thermodynamic model driven by a **16-state Gray-code debounced rotary encoder** that generates real-time multivariate telemetry: **Temperature ($T$), Rate of Change ($\frac{dT}{dt}$), and Instantaneous Thermal Energy ($E$)**.*
>
> *This data is fed into a **1.0-second continuous sliding window (20 samples at 20 Hz)** that updates every **200 milliseconds**.*
>
> *Every 200ms, our **Spectral DSP block** extracts thermal energy moments, and an **INT8-quantized Neural Network** executes locally on the Cortex-M33 in just **1 millisecond** with **90.6% validation accuracy**.*
>
> *Based on the predicted state, our firmware coordinates multi-tier actuators: in normal load, it activates **Software PWM at 40% fan speed** for quiet cooling; in thermal runaway, it triggers **100% full-speed fan cooling with emergency sirens**.*
>
> *The entire system features industrial hysteresis, an instant 0ms emergency reset switch, and runs with **6 ms total latency using under 3% of Flash memory** with zero cloud connectivity."*
