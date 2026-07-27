from machine import ADC 
import time

pot = ADC(27) 
while True: 
    print(pot.read_u16()) 
    time.sleep(0.2) 


#VR is the single pin next to potentiometer