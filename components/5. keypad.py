from machine import Pin
from time import sleep

# Rows
rows = [
    Pin(2, Pin.OUT),
    Pin(3, Pin.OUT),
    Pin(4, Pin.OUT),
    Pin(5, Pin.OUT)
]

# Columns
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

while True:
    for r in range(4):

        # Make all rows HIGH
        for row in rows:
            row.value(1)

        # Drive one row LOW
        rows[r].value(0)

        # Check each column
        for c in range(4):
            if cols[c].value() == 0:
                print(keys[r][c])

                # Wait until key is released
                while cols[c].value() == 0:
                    pass

                sleep(0.2)