from machine import ADC 
import time 
temp_sensor = ADC(28) # GP28 
while True: 
    temp_value = temp_sensor.read_u16() 
    print("TEMP_RAW =", temp_value) 
    time.sleep(1) 


