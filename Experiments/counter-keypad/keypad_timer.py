# =====================================================
# Keypad + TM1637 4-Digit 7-Segment Countdown Timer
# =====================================================
#
# Components:
# 1. Raspberry Pi Pico
# 2. 4x4 Matrix Keypad
# 3. TM1637 4-Digit 7-Segment Display
# 4. External LED (Timer Finished Indicator)
#
#
# -------------------------
# TM1637 Display Connection
# -------------------------
#
# TM1637 Pin     Pico Pin
# -------------------------
# VCC            3V3
# GND            GND
# CLK            GP10
# DIO            GP11
#
#
# -------------------------
# 4x4 Keypad Connection
# -------------------------
#
# Keypad Pin     Pico Pin
# -------------------------
# Row 1          GP2
# Row 2          GP3
# Row 3          GP4
# Row 4          GP5
#
# Column 1       GP6
# Column 2       GP7
# Column 3       GP8
# Column 4       GP9
#
#
# -------------------------
# LED Connection
# -------------------------
#
# External LED:
#
# LED Long Leg (+)  -> 220 ohm resistor -> GP15
# LED Short Leg (-) -> GND
#
#
# -------------------------
# Controls
# -------------------------
#
# A  -> Select minutes
# B  -> Select seconds
# 1  -> Increase selected value
# 2  -> Decrease selected value
# C  -> Start countdown
# D  -> Reset timer + turn LED OFF
#
#
# -------------------------
# Timer Working
# -------------------------
#
# Example:
#
# Set:
# 03:05
#
# Press C:
#
# 03:05
# 03:04
# 03:03
# ...
# 00:00
#
# When timer reaches 00:00:
# LED turns ON
#
# Press D:
# Timer resets
# LED turns OFF
#
# =====================================================

from machine import Pin
from time import sleep, ticks_ms, ticks_diff
import tm1637


# --------------------
# 7 Segment Display
# --------------------

display = tm1637.TM1637(
    clk=Pin(10),
    dio=Pin(11)
)


# --------------------
# LED
# --------------------

led = Pin(15, Pin.OUT)
led.value(0)


# --------------------
# Keypad
# --------------------

rows = [
    Pin(2, Pin.OUT),
    Pin(3, Pin.OUT),
    Pin(4, Pin.OUT),
    Pin(5, Pin.OUT)
]

cols = [
    Pin(6, Pin.IN, Pin.PULL_UP),
    Pin(7, Pin.IN, Pin.PULL_UP),
    Pin(8, Pin.IN, Pin.PULL_UP),
    Pin(9, Pin.IN, Pin.PULL_UP)
]


keys = [
    ['1', '2', '3', 'A'],
    ['4', '5', '6', 'B'],
    ['7', '8', '9', 'C'],
    ['*', '0', '#', 'D']
]


def read_key():

    for r in range(4):

        for row in rows:
            row.value(1)

        rows[r].value(0)

        for c in range(4):

            if cols[c].value() == 0:

                key = keys[r][c]

                while cols[c].value() == 0:
                    pass

                sleep(0.2)

                return key

    return None



# --------------------
# Timer Variables
# --------------------

minutes = 0
seconds = 0

mode = "minutes"

running = False



def show_time():

    value = "{:02d}{:02d}".format(minutes, seconds)

    display.show(value)



def increase():

    global minutes, seconds

    if mode == "minutes":

        minutes += 1

        if minutes > 99:
            minutes = 0

    else:

        seconds += 1

        if seconds >= 60:
            seconds = 0



def decrease():

    global minutes, seconds

    if mode == "minutes":

        minutes -= 1

        if minutes < 0:
            minutes = 99

    else:

        seconds -= 1

        if seconds < 0:
            seconds = 59



def countdown():

    global minutes, seconds, running

    if seconds > 0:

        seconds -= 1


    elif minutes > 0:

        minutes -= 1
        seconds = 59


    else:

        running = False
        led.value(1)      # Timer finished



def reset_timer():

    global minutes, seconds, running

    minutes = 0
    seconds = 0

    running = False

    led.value(0)



# --------------------
# Main Loop
# --------------------

last = ticks_ms()

show_time()


while True:

    key = read_key()


    if key:

        print(key)


        if key == 'A':

            mode = "minutes"
            print("Minutes selected")


        elif key == 'B':

            mode = "seconds"
            print("Seconds selected")


        elif key == '1':

            increase()


        elif key == '2':

            decrease()


        elif key == 'C':

            running = True
            led.value(0)


        elif key == 'D':

            reset_timer()


        show_time()



    if running:

        if ticks_diff(ticks_ms(), last) >= 1000:

            countdown()

            show_time()

            last = ticks_ms()



    sleep(0.05)

