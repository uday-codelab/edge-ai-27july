from machine import Pin, PWM
from time import sleep

buzzer = PWM(Pin(18))
# vcc - 5V not 3V3
while True:
    buzzer.freq(50)          # 1 kHz tone
    buzzer.duty_u16(32768)     # 50% duty cycle
    sleep(1)

    buzzer.duty_u16(0)         # Turn off
    sleep(1)