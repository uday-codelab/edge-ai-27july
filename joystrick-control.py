from machine import Pin, ADC
from time import sleep

xAxis = ADC(26)
yAxis = ADC(27)
button = Pin(16, Pin.IN, Pin.PULL_UP)

DEADZONE = 5000

print("Keep joystick CENTERED...")
sleep(2)

x_center = xAxis.read_u16()
y_center = yAxis.read_u16()

print("X center =", x_center)
print("Y center =", y_center)

direction = "CENTER"

while True:

    x = xAxis.read_u16()
    y = yAxis.read_u16()
    sw = button.value()

    dx = x - x_center
    dy = y - y_center

    # -------------------------
    # BUTTON
    # -------------------------

    if sw == 0:
        direction = "BUTTON"

    # -------------------------
    # JOYSTICK CENTER
    # -------------------------

    elif abs(dx) < DEADZONE and abs(dy) < DEADZONE:
        direction = "CENTER"

    # -------------------------
    # NEW MOVEMENT
    # Only choose direction when
    # joystick was previously centered
    # -------------------------

    elif direction == "CENTER":

        if abs(dx) > abs(dy):

            if dx > DEADZONE:
                direction = "RIGHT"

            elif dx < -DEADZONE:
                direction = "LEFT"

        else:

            if dy > DEADZONE:
                direction = "DOWN"

            elif dy < -DEADZONE:
                direction = "UP"

    # -------------------------
    # PRINT
    # -------------------------

    print(
        "X =", x,
        "Y =", y,
        "DX =", dx,
        "DY =", dy,
        "Direction =", direction
    )

    sleep(0.1)
