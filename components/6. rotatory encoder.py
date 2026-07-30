from machine import Pin
import time

clk = Pin(18, Pin.IN, Pin.PULL_UP)
dt = Pin(19, Pin.IN, Pin.PULL_UP)
sw = Pin(20, Pin.IN, Pin.PULL_UP)

last_clk = clk.value()

while True:
    current = clk.value()

    if current != last_clk:
        if dt.value() != current:
            print("Clockwise")
        else:
            print("Counter Clockwise")

        last_clk = current

    if sw.value() == 0:
        print("Button Pressed")
        time.sleep(0.3)

    time.sleep_ms(5)
    
    
'''
from machine import Pin
import time

clk = Pin(18, Pin.IN, Pin.PULL_UP)
dt = Pin(19, Pin.IN, Pin.PULL_UP)
sw = Pin(20, Pin.IN, Pin.PULL_UP)

last_clk = clk.value()
while True:
    current = clk.value()

    # Detect only falling edge of CLK
    if last_clk == 1 and current == 0:
        if dt.value() == 1:
            print("Clockwise")
        else:
            print("Counter Clockwise")

    last_clk = current

    if sw.value() == 0:
        print("Button Pressed")
        time.sleep(0.3)

    time.sleep_ms(5)
'''
