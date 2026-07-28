from machine import Pin
from time import sleep_ms, sleep_us

STEP = Pin(2, Pin.OUT)
DIR = Pin(3, Pin.OUT)
ENABLE = Pin(4, Pin.OUT)
RESET = Pin(5, Pin.OUT)
SLEEP = Pin(6, Pin.OUT)
MS1 = Pin(7, Pin.OUT)
MS2 = Pin(8, Pin.OUT)
MS3 = Pin(9, Pin.OUT)

# Initialize Driver
ENABLE.value(0)   # Enable driver (LOW = enabled)
RESET.value(1)    # Driver active
SLEEP.value(1)    # Wake driver

# Full-step mode
MS1.value(0)
MS2.value(0)
MS3.value(0)

STEP.value(0)
sleep_ms(500)

# Function to Rotate Motor
def rotate(direction, steps, pulse_delay=1000):
    if direction:
        print("Clockwise")
        DIR.value(1)
    else:
        print("Counter Clockwise")
        DIR.value(0)

    # Allow DIR signal to settle
    sleep_ms(10)

    for _ in range(steps):
        STEP.high()
        sleep_us(pulse_delay)
        STEP.low()
        sleep_us(pulse_delay)

# Main Loop
while True:
    rotate(True, 400)
    sleep_ms(1000)

    rotate(False, 400)
    sleep_ms(1000)