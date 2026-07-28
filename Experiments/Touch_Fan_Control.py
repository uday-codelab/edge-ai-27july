from machine import Pin, PWM
from time import sleep

# Motor driver pins
IN1 = Pin(2, Pin.OUT)
IN2 = Pin(3, Pin.OUT)

ENA = PWM(Pin(4))
ENA.freq(1000)

# Touch sensor pin
touch = Pin(6, Pin.IN)

fan_state = False


def fan_on(speed=50000):
    IN1.high()
    IN2.low()
    ENA.duty_u16(speed)


def fan_off():
    ENA.duty_u16(0)
    IN1.low()
    IN2.low() 


while True:
    if touch.value() == 1:
        # Toggle fan state
        fan_state = not fan_state

        if fan_state:
            print("Fan ON")
            fan_on()
        else:
            print("Fan OFF")
            fan_off()

        # Wait until finger is removed
        while touch.value() == 1:
            sleep(0.05)

    sleep(0.05)
