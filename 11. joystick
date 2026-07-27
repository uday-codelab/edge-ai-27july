from machine import Pin, ADC
from time import sleep

# Joystick connections
xAxis = ADC(26)   # VRx
yAxis = ADC(27)   # VRy
button = Pin(22, Pin.IN, Pin.PULL_UP)

while True:
    x = xAxis.read_u16()
    y = yAxis.read_u16()
    sw = button.value()

    print("X =", x, " Y =", y, " Button =", "Pressed" if sw == 0 else "Released")

    sleep(0.2)