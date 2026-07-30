from machine import Pin, PWM
from time import sleep

# Motor Pins
IN1 = Pin(2, Pin.OUT)
IN2 = Pin(3, Pin.OUT)

ENA = PWM(Pin(4))
ENA.freq(1000)

def forward(speed=65535):
    IN1.high()
    IN2.low()
    ENA.duty_u16(speed)

def reverse(speed=65535):
    IN1.low()
    IN2.high()
    ENA.duty_u16(speed)

def stop():
    ENA.duty_u16(0)
    IN1.low()
    IN2.low()


while True:
    print("Forward")
    forward(50000)
    sleep(3)

    print("Stop")
    stop()
    sleep(2)

    print("Reverse")
    reverse(50000)
    sleep(3)

    print("Stop")
    stop()
    sleep(2)