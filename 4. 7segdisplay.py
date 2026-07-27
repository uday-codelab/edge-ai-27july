from machine import Pin
from time import sleep_us

#make connection to 5V instead of 3V3

DIO = Pin(2, Pin.OPEN_DRAIN)
CLK = Pin(3, Pin.OUT)

digits = [0x3f, 0x06, 0x5b, 0x4f, 0x66, 0x6d, 0x7d, 0x07, 0x7f, 0x6f]

def start():
    DIO.value(1)
    CLK.value(1)
    DIO.value(0)
    CLK.value(0)

def stop():
    CLK.value(0)
    DIO.value(0)
    CLK.value(1)
    DIO.value(1)

def write_byte(b):
    for i in range(8):
        CLK.value(0)
        DIO.value(b & 1)
        sleep_us(50)
        CLK.value(1)
        sleep_us(50)
        b >>= 1

    CLK.value(0)
    DIO.init(Pin.IN)
    CLK.value(1)
    sleep_us(50)
    CLK.value(0)
    DIO.init(Pin.OPEN_DRAIN)

def display(d1, d2, d3, d4):
    start()
    write_byte(0x40)
    stop()

    start()
    write_byte(0xC0)
    write_byte(digits[d1])
    write_byte(digits[d2])
    write_byte(digits[d3])
    write_byte(digits[d4])
    stop()

    start()
    write_byte(0x8A)
    stop()

display(1, 0, 0, 8)