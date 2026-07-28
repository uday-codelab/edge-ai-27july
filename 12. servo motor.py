from machine import Pin, PWM
from time import sleep_ms

# Servo Pins
servo = PWM(Pin(16)) # IN4
enable = Pin(15, Pin.OUT) # EN34

# Enable driver
enable.high()

# Set servo frequency
servo.freq(50)


# Convert percentage duty cycle to PWM value
def dutycycle(dc):
    return int((dc / 100) * 65535)


# Move servo like windshield wiper
def servo_wiper():
    while True:
        # Left side
        servo.duty_u16(dutycycle(2.5))
        sleep_ms(500)

        # Right side
        servo.duty_u16(dutycycle(12.5))
        sleep_ms(500)


# Run wiper motion
servo_wiper()
