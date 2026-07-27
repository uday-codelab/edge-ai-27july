from machine import ADC 
from time import sleep_ms 
 
# Initialize LDR sensor on ADC pin GP26 
ldr = ADC(26) 
while True: 
    # Read analog value (0 - 65535) 
    value = ldr.read_u16()
    
    # higher value - less light, lower value - more light
    # More light → lower LDR resistance → higher ADC value
    # Less light → higher LDR resistance → lower ADC value
     
    # Display the value on Serial Monitor 
    print("LDR Value:", value) 
    sleep_ms(300)
