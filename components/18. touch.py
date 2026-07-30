from machine import Pin
from time import sleep

touch = Pin(2, Pin.IN)   # Replace 2 with the GPIO that worked
#works on 5V not 3V3
while True:
    if touch.value() == 1:
        print("Touched")
    else:
        print("Not Touched")

    sleep(0.2)