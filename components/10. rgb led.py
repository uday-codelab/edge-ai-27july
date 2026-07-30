from machine import Pin
from time import sleep

# RGB LED pins
red = Pin(15, Pin.OUT)
green = Pin(14, Pin.OUT)
blue = Pin(13, Pin.OUT)

while True:

    # Red
    red.on()
    green.off()
    blue.off()
    sleep(1)

    # Green
    red.off()
    green.on()
    blue.off()
    sleep(1)

    # Blue
    red.off()
    green.off()
    blue.on()
    sleep(1)

    # Yellow (Red + Green)
    red.on()
    green.on()
    blue.off()
    sleep(1)

    # Cyan (Green + Blue)
    red.off()
    green.on()
    blue.on()
    sleep(1)

    # Magenta (Red + Blue)
    red.on()
    green.off()
    blue.on()
    sleep(1)

    # White (All ON)
    red.on()
    green.on()
    blue.on()
    sleep(1)

    # OFF
    red.off()
    green.off()
    blue.off()
    sleep(1)