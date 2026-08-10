## 1. Difficulty Classification

| Tier | Zephyr RTOS | Edge AI | Physical AI |
|---|---|---|---|
| **Easy** | Single new subsystem, single/two-thread pattern, one peripheral | Data collection, preprocessing, feature extraction, threshold detection, single pretrained-model inference | Simple sense→act rule, single sensor, single actuator |
| **Medium** | Multiple subsystems combined, RTOS mechanisms + peripherals + basic comms | Model training, quantization, TinyML deployment, camera classification, AI + notification | Multi-sensor fusion, closed-loop (PID) control, vision-guided single-behavior systems |
| **Hard** | Multi-peripheral, networked, real-time-constrained, fault-tolerant, or power-aware systems | Predictive maintenance, multi-sensor AI fusion, real-time object detection, AI + actuation + networking | Full autonomous SPDA-loop systems, multi-node coordination, AI-driven adaptive control |

---

## 2. Zephyr RTOS Programs (36)

*Existing mentor repository reference: 01_led_blink … 18_smart_room_indicator. "Builds Upon" references these where applicable, or a program in this proposal (Z-E#, Z-M#, Z-H#).*

### 2.1 Zephyr — Easy (12)

| ID | Program | Platform | What You Build | Time |
|---|---|---|---|---|
| Z-E1 | UART Shell Console Command Interface | Pico 2 W | Zephyr shell over UART for querying system state and issuing commands | 2 hrs |
| Z-E2 | I2C Temperature Sensor Read | Pico 2 W | Read a digital temperature sensor over I2C and display readings periodically | 2 hrs |
| Z-E3 | SPI TFT Status Text Display | Pico 2 W | Drive a TFT over SPI and display system status information | 2 hrs |
| Z-E4 | ADC-Based Analog Sensor Reading | Pico 2 W | Read LDR/potentiometer values using the ADC | 1.5 hrs |
| Z-E5 | RTC Time-Stamped Event Logger | Pico 2 W | Record GPIO events with real-time timestamps | 2 hrs |
| Z-E6 | Watchdog Timer Fault Recovery | Pico 2 W | Detect a simulated system hang and automatically recover using a watchdog | 2 hrs |
| Z-E7 | Device Tree Overlay Custom Pin Config | Pico 2 W | Configure custom GPIO/peripheral mappings using Device Tree overlays | 2 hrs |
| Z-E8 | Debounced Button Finite-State Input | Pico 2 W | Implement reliable button input with debouncing and a simple state machine | 1.5 hrs |
| Z-E9 | PWM Buzzer Tone Generator | Pico 2 W | Generate different buzzer tones and alarm patterns using PWM | 1.5 hrs |
| Z-E10 | Low-Power Sleep Mode Basics | Pico 2 W | Put the MCU into a low-power state and wake it using GPIO/timer events | 2 hrs |
| Z-E11 | Multi-Level Logging Configuration | Pico 2 W | Implement structured logs with different severity levels | 1.5 hrs |
| Z-E12 | Rule-Based Traffic Light State Machine | Pico 2 W | Implement a timed traffic-light sequence with pedestrian override | 2 hrs |

### 2.2 Zephyr — Medium (12)

| ID | Program | Platform | What You Build | Time |
|---|---|---|---|---|
| Z-M1 | Multi-Sensor Aggregation with Thread Sync | Pico 2 W | Combine I2C and SPI sensor data safely across multiple threads | 3 hrs |
| Z-M2 | UART Sensor Telemetry to PC Dashboard | Pico 2 W | Stream sensor data to a PC dashboard using UART | 3 hrs |
| Z-M3 | Wi-Fi MQTT Sensor Publisher | Pico 2 W | Publish sensor readings to an MQTT broker over Wi-Fi | 3.5 hrs |
| Z-M4 | ISR + Work Queue Deferred Processing | Pico 2 W | Handle fast interrupts and defer heavy processing to a work queue | 2.5 hrs |
| Z-M5 | Tickless Idle + Sensor Duty Cycling | Pico 2 W | Periodically sample sensors while maximizing MCU sleep time | 3 hrs |
| Z-M6 | Multi-Priority Industrial Alarm Scheduler | Pico 2 W | Schedule critical and non-critical alarms using thread priorities | 3 hrs |
| Z-M7 | Ring-Buffer Data Logging to Flash | Pico 2 W | Store sensor data in flash using a circular buffer | 3 hrs |
| Z-M8 | Custom UART Protocol (Modbus-style) | Pico 2 W | Implement a lightweight request/response industrial communication protocol | 3 hrs |
| Z-M9 | Stepper Precision Position Control with PID | Pico 2 W | Control stepper positioning using feedback and PID correction | 3.5 hrs |
| Z-M10 | Priority Messaging via Message Queues | Pico 2 W | Implement priority-based message passing between tasks | 3 hrs |
| Z-M11 | RTC-Scheduled Relay Automation | Pico 2 W | Trigger relay-controlled devices according to an RTC schedule | 2.5 hrs |
| Z-M12 | Dual-Sensor Redundancy Voting System | Pico 2 W | Compare redundant sensors and detect disagreement/faults | 3 hrs |

### 2.3 Zephyr — Hard (12)
| ID | Program | Platform | What You Build | Time |
|---|---|---|---|---|
| Z-H1 | Wi-Fi Sensor Node with MQTT Cloud Integration | Pico 2 W | Build a reliable Wi-Fi sensor node with MQTT telemetry and retry logic | 4 hrs |
| Z-H2 | Real-Time Motor Condition Monitoring | Pico 2 W | Continuously monitor vibration/current and detect machine anomalies | 4 hrs |
| Z-H3 | On-Device Predictive-Maintenance Data Pipeline | Pico 2 W | Build a sensor → buffer → feature-extraction pipeline for AI | 4.5 hrs |
| Z-H4 | BLE Sensor Node for Wearable Health Monitoring | Pico 2 W | Stream sensor data over Bluetooth Low Energy | 4 hrs |
| Z-H5 | Kernel Fault Hooks + Safe-State Recovery | Pico 2 W | Detect kernel faults and force the system into a defined safe state | 3.5 hrs |
| Z-H6 | Priority Inversion Demonstration & Mitigation | Pico 2 W | Demonstrate priority inversion and mitigate it using priority inheritance | 4 hrs |
| Z-H7 | Power-Aware Multi-Sensor IoT Node | Pico 2 W | Build a battery-oriented multi-sensor node with wake-on-event operation | 4.5 hrs |
| Z-H8 | Secure OTA-Style Firmware Update Simulation | Pico 2 W | Simulate firmware updates with rollback after update failure | 4.5 hrs |
| Z-H9 | Real-Time Safety Interlock for Machinery | Pico 2 W | Implement a deterministic emergency-stop safety interlock | 4.5 hrs |
| Z-H10 | Master–Slave Two-Node Zephyr Network | Pico 2 W ×2 | Coordinate two Zephyr nodes using a custom communication link | 4.5 hrs |
| Z-H11 | Smart-Grid Energy Monitoring Node | Pico 2 W | Monitor energy usage, log measurements, and publish the data | 4 hrs |
| Z-H12 | Autonomous Environmental Control Closed Loop | Pico 2 W | Use multiple sensors to automatically control fans, HVAC, or irrigation | 5 hrs |



---

## 3. Edge AI Programs (36)

*Platforms used per program are chosen based on workload: Pico 2 W for TinyML/sensor-based inference, Arduino UNO Q for camera/CV and heavier Linux-based workloads. "Builds Upon" references another program in this proposal (A-E#, A-M#, A-H#) or prior departmental experience (camera monitoring / Telegram alerting).*

### 3.1 Edge AI — Easy (12)

| ID | Program | Platform | What You Build | Time |
|---|---|---|---|---|
| A-E1 | Sensor Dataset Collection Pipeline | Pico 2 W | Collect and label IMU sensor data for machine-learning datasets | 2 hrs |
| A-E2 | On-Device Data Preprocessing & Normalization | Pico 2 W | Normalize and window raw sensor data for ML processing | 2 hrs |
| A-E3 | Feature Extraction from Accelerometer Signals | Pico 2 W | Calculate statistical and frequency-domain vibration features | 2.5 hrs |
| A-E4 | Threshold-Based Vibration Anomaly Detection | Pico 2 W | Detect vibration anomalies using statistical thresholds | 2 hrs |
| A-E5 | Rule-Based Activity Classifier | Pico 2 W | Classify rest, walking, and falling using IMU rules | 2.5 hrs |
| A-E6 | Pretrained TFLite Micro Model Inference | Pico 2 W | Deploy a small pretrained ML model and run inference on-device | 3 hrs |
| A-E7 | Camera Capture & Basic Preprocessing | Arduino UNO Q | Capture camera frames and perform resizing/grayscale preprocessing | 2 hrs |
| A-E8 | Color-Based Object Detection | Arduino UNO Q | Detect objects based on color using OpenCV | 2.5 hrs |
| A-E9 | Light/Sound Pattern Threshold Recognition | Pico 2 W | Detect simple light or sound patterns using threshold logic | 2 hrs |
| A-E10 | Edge Impulse Data Forwarder Integration | Pico 2 W | Stream labeled sensor data into Edge Impulse Studio | 2 hrs |
| A-E11 | Basic Gesture Recognition via IMU Rules | Pico 2 W | Recognize simple gestures using IMU signal rules | 2.5 hrs |
| A-E12 | Keyword/Pattern Spotting via Amplitude Thresholds | Pico 2 W | Detect simple sound patterns such as claps or loud events | 2 hrs |


### 3.2 Edge AI — Medium (12)

| ID | Program | Platform | What You Build | Time |
|---|---|---|---|---|
| A-M1 | TinyML Gesture Classifier | Pico 2 W | Train and deploy a quantized gesture-classification model | 3.5 hrs |
| A-M2 | Motion Activity Classification | Pico 2 W | Classify walking, running, and idle states using TinyML | 3.5 hrs |
| A-M3 | Real-Time Camera Object Classification | Arduino UNO Q | Classify objects from a live camera feed | 4 hrs |
| A-M4 | AI Anomaly Detection + IoT Alert Notification | Pico 2 W + UNO Q | Detect anomalies and send alerts through Wi-Fi/Telegram | 4 hrs |
| A-M5 | TinyML Environmental Sound Classification | Pico 2 W | Classify machine/environment sounds using TinyML | 3.5 hrs |
| A-M6 | Model Quantization Comparison | Pico 2 W | Compare Float32 and INT8 models for latency, memory, and accuracy | 3 hrs |
| A-M7 | Face Detection on Camera Feed | Arduino UNO Q | Detect faces in real-time camera video | 3.5 hrs |
| A-M8 | Real-Time Multi-Sensor Classification Pipeline | Pico 2 W | Combine temperature and vibration data for machine-state classification | 4 hrs |
| A-M9 | Edge AI People/Object Counting | Arduino UNO Q | Detect and count people or objects crossing a camera line | 4 hrs |
| A-M10 | TinyML Fall Detection with Buzzer Alert | Pico 2 W | Detect falls using TinyML and trigger a local buzzer | 4 hrs |
| A-M11 | Motion-Triggered Snapshot + Telegram Notification | Arduino UNO Q | Capture an image on motion and send it through Telegram | 3.5 hrs |
| A-M12 | Gesture-Controlled Device Interface | Pico 2 W | Use classified gestures to control connected hardware | 3.5 hrs |


### 3.3 Edge AI — Hard (12)

| ID | Program | Platform | What You Build | Time |
|---|---|---|---|---|
| A-H1 | Predictive Maintenance: Multi-Sensor AI Model | Pico 2 W | Predict machine failure risk using vibration, temperature, and current data | 5 hrs |
| A-H2 | Real-Time Object Detection for Intrusion Monitoring | Arduino UNO Q | Detect objects in live video and generate intrusion alerts | 5.5 hrs |
| A-H3 | Multi-Sensor Fusion Fall/Anomaly Detection | Pico 2 W + UNO Q | Combine multiple sensor signals and generate networked safety alerts | 5 hrs |
| A-H4 | Vision-Based Sorting System | Arduino UNO Q + Pico 2 W | Identify objects and control a servo to sort them automatically | 5.5 hrs |
| A-H5 | Resource-Constrained Inference Optimization | Pico 2 W | Optimize an ML model for MCU memory and latency constraints | 4.5 hrs |
| A-H6 | Edge AI Traffic Monitoring | Arduino UNO Q | Detect, classify, and count vehicles using computer vision | 5.5 hrs |
| A-H7 | AI-Based Worker Safety Monitoring | Arduino UNO Q | Detect unsafe posture or missing PPE using computer vision | 5.5 hrs |
| A-H8 | Networked Edge AI Sensor Mesh | Pico 2 W ×2+ | Run local AI inference across multiple connected sensor nodes | 5.5 hrs |
| A-H9 | Autonomous Anomaly-Triggered Decision System | Pico 2 W | Detect anomalies with AI and automatically trigger a relay/motor response | 5.5 hrs |
| A-H10 | Edge AI Energy Load Classification | Pico 2 W | Identify active electrical loads from current signatures | 5 hrs |
| A-H11 | Agricultural Pest/Leaf-Disease Detection | Arduino UNO Q | Classify healthy and diseased leaves using computer vision | 5.5 hrs |
| A-H12 | End-to-End Edge AI Pipeline | Arduino UNO Q / Pico 2 W | Train, optimize, deploy, and continuously run an edge AI model | 6 hrs |


---

## 4. Physical AI Programs (36)

*Every Physical AI program follows Sense → Perceive → Decide → Act (SPDA). "Perceive" ranges from simple thresholding (Easy) to CV/AI models (Medium/Hard).*

### 4.1 Physical AI — Easy (12)

| ID | Program | Platform | What You Build | Time |
|---|---|---|---|---|
| P-E1 | Obstacle Sensing with Ultrasonic/IR Avoidance | Pico 2 W | Detect obstacles and automatically stop or turn a robot | 2.5 hrs |
| P-E2 | Light-Seeking Behavior | Pico 2 W | Use LDR sensors to make a robot move toward the brightest direction | 2.5 hrs |
| P-E3 | Touch-Sensor Safety Stop | Pico 2 W | Immediately stop a running motor when a touch sensor is activated | 2 hrs |
| P-E4 | Joystick-Teleoperated Servo/Arm Base | Pico 2 W | Control a servo or arm using a joystick | 2 hrs |
| P-E5 | Line-Following Robot | Pico 2 W | Follow a physical line using an IR sensor array | 2.5 hrs |
| P-E6 | Temperature-Responsive Fan Control | Pico 2 W | Automatically activate/control a fan based on temperature | 2 hrs |
| P-E7 | Motion-Triggered Buzzer Alert | Pico 2 W | Detect motion and trigger an audible alarm | 1.5 hrs |
| P-E8 | Light-Direction-Responsive Servo Pan | Pico 2 W | Rotate a servo toward the stronger light source | 2.5 hrs |
| P-E9 | Keypad Access Control with Relay Lock | Pico 2 W | Unlock a relay-controlled system when the correct code is entered | 2.5 hrs |
| P-E10 | Rule-Based Traffic Signal | Pico 2 W | Control traffic lights with a pedestrian-triggered override | 2 hrs |
| P-E11 | Stepper Positioning with Limit-Switch Feedback | Pico 2 W | Home a stepper motor using a limit switch | 2.5 hrs |
| P-E12 | Threshold-Based Smart Irrigation | Pico 2 W | Automatically activate a pump when moisture falls below a threshold | 2 hrs |


### 4.2 Physical AI — Medium (12)

| ID | Program | Platform | What You Build | Time |
|---|---|---|---|---|
| P-M1 | IMU Tilt-Responsive Stabilization Platform | Pico 2 W | Use IMU feedback to keep a servo platform level | 3.5 hrs |
| P-M2 | Multi-Sensor Obstacle Avoidance Robot | Pico 2 W | Combine multiple sensors for more reliable obstacle avoidance | 3.5 hrs |
| P-M3 | Vision-Guided Object Following | Arduino UNO Q | Use camera vision to make a robot follow a target | 4 hrs |
| P-M4 | Adaptive Motor Speed Control | Pico 2 W | Adjust motor speed using current/load feedback | 3.5 hrs |
| P-M5 | Smart Access: Face Recognition + Servo Lock | UNO Q + Pico 2 W | Recognize authorized faces and control a servo lock | 4.5 hrs |
| P-M6 | Closed-Loop PID Position Control | Pico 2 W | Precisely control motor position using feedback and PID | 4 hrs |
| P-M7 | Adaptive Greenhouse Environmental Control | Pico 2 W | Use multiple sensors to automatically control fan, light, and pump | 4 hrs |
| P-M8 | Gesture-Controlled Robotic Actuator | Pico 2 W | Use gesture recognition to control a robotic actuator | 4 hrs |
| P-M9 | Autonomous Night-Time Security Light | Pico 2 W | Turn on security lighting only when darkness and motion are detected | 3.5 hrs |
| P-M10 | Sensor-Fusion Smart Machinery Interlock | Pico 2 W | Combine vibration and temperature data to trigger machine shutdown | 4 hrs |
| P-M11 | Camera-Based Line/Path Following Robot | Arduino UNO Q | Use computer vision to follow a path | 4.5 hrs |
| P-M12 | Adaptive Traffic Density Control | Pico 2 W | Adjust traffic-signal timing based on detected vehicle density | 4 hrs |


### 4.3 Physical AI — Hard (12)

| ID | Program | Platform | What You Build | Time |
|---|---|---|---|---|
| P-H1 | Vision-Guided Autonomous Navigation Robot | UNO Q + Pico 2 W | Navigate autonomously using camera-based perception and real-time control | 6 hrs |
| P-H2 | AI Robotic Perception for Warehouse Automation | UNO Q + Pico 2 W | Detect objects and coordinate robotic pick/actuation actions | 6 hrs |
| P-H3 | Autonomous Environmental Control with Prediction | Pico 2 W | Predict environmental trends and adjust actuators before thresholds are crossed | 5.5 hrs |
| P-H4 | Intelligent Access Control with Anti-Tailgating | UNO Q + Pico 2 W | Combine face recognition and sensors to detect unauthorized entry attempts | 6 hrs |
| P-H5 | AI-Controlled Adaptive Motor for Smart Machinery | Pico 2 W | Use AI-predicted risk to automatically reduce speed or stop machinery | 6 hrs |
| P-H6 | Autonomous Mobile Robot: Full SPDA Loop | UNO Q + Pico 2 W | Integrate sensing, perception, decision-making, and real-time actuation | 6.5 hrs |
| P-H7 | Worker Safety Autonomous Monitoring System | UNO Q + Pico 2 W | Combine camera-based safety monitoring with wearable IMU data | 6 hrs |
| P-H8 | Vision + IMU Fused Autonomous Leveling Platform | Pico 2 W + UNO Q | Autonomously stabilize a platform using IMU and optional camera input | 5.5 hrs |
| P-H9 | Intelligent Traffic Monitoring & Adaptive Signal Control | UNO Q + Pico 2 W | Detect traffic using AI and autonomously adjust signal timing | 6.5 hrs |
| P-H10 | Autonomous Agricultural Monitoring & Actuation Robot | UNO Q + Pico 2 W | Combine crop vision and environmental sensing for autonomous irrigation/alerts | 6.5 hrs |
| P-H11 | Multi-Node Coordination for Warehouse Automation | Pico 2 W ×2 + UNO Q | Coordinate multiple nodes for a distributed warehouse task | 6.5 hrs |
| P-H12 | Full Closed-Loop Predictive-Maintenance Control | Pico 2 W + UNO Q | Predict failures, control machinery, log events, and send alerts automatically | 7 hrs |

---


## 5. Suggested Learning Progression

The 108 programs are intended to be sequenced across the semester roughly as follows, interleaving domains rather than completing one domain before starting the next — this reinforces the connections between RTOS fundamentals, AI pipelines, and physical actuation:

1. **Weeks 1–3 (Foundations):** Complete mentor repo 01–18 (if not already done), then Zephyr Easy (Z-E1–12) in parallel with Edge AI Easy data/feature programs (A-E1–6) and Physical AI Easy sense→act programs (P-E1–6).
2. **Weeks 4–6 (Extending Perception):** Remaining Edge AI Easy (A-E7–12, camera/UNO Q introduction) alongside Physical AI Easy (P-E7–12) and remaining Zephyr Easy.
3. **Weeks 7–9 (Integration — Medium tier):** Zephyr Medium (Z-M1–12), Edge AI Medium (A-M1–12: training, quantization, camera classification), Physical AI Medium (P-M1–12: fusion and closed-loop control), interleaved so students apply RTOS concepts inside AI and Physical AI experiments as they go.
4. **Weeks 10–13 (System-Level — Hard tier):** Zephyr Hard (Z-H1–12), Edge AI Hard (A-H1–12: predictive maintenance, object detection, autonomous decisions), Physical AI Hard (P-H1–12: full SPDA-loop autonomous systems).
5. **Weeks 14–15 (Capstone):** Students select or are assigned one Hard-tier Physical AI program (or a mentor-approved combination, e.g., P-H12) as a capstone demonstration integrating RTOS, Edge AI, and Physical AI concepts.

## 6. Recommended Demonstration Programs

For open house, department review, or accreditation demonstrations, the following subset showcases the curriculum's breadth with manageable setup time:

| Purpose | Recommended Program | Why |
|---|---|---|
| RTOS depth | Z-H9 (Real-Time Safety Interlock) | Demonstrates deterministic real-time behavior with visible actuation |
| RTOS + networking | Z-H1 (Wi-Fi MQTT Cloud Node) | Shows live cloud telemetry, easy to project on a dashboard |
| TinyML on MCU | A-M1 (TinyML Gesture Classifier) | Compact, visually intuitive, quick to demo |
| Camera-based Edge AI | A-H2 (Real-Time Object Detection) | High visual impact, clear industrial framing (intrusion monitoring) |
| Predictive maintenance | A-H1 / P-H5 | Directly addresses a named, recognizable industrial use case |
| Full Physical AI loop | P-H1 or P-H6 | End-to-end Sense→Perceive→Decide→Act, most compelling live demo |
