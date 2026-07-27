from machine import ADC, Pin
from time import sleep_ms

# Microphone on GP26 (ADC0)
mic = ADC(Pin(26))

print("Calibrating... Keep the room quiet.")

# Find background (baseline)
baseline = 0

for i in range(200):
    baseline += mic.read_u16()
    sleep_ms(5)

baseline = baseline // 200

print("Baseline =", baseline)
print("Now clap within 10 cm...\n")

THRESHOLD = 120  # Increase to 100 or 120 if too sensitive

while True:
    value = mic.read_u16()
    diff = abs(value - baseline)

    # Ignore background noise
    if diff < THRESHOLD:
        print(0)

    else:
        # Amplify the sound
        amplified = (diff - THRESHOLD) * 50
        print(amplified)

    # Slowly update the baseline
    baseline = (baseline * 99 + value) // 100

    sleep_ms(10)