# This README (Architecture) file is made to show the Power and signal tree. 

## Power Tree
### 72v (Battery)
* The battery is the Main and only power supply of this vehicle. It supplies Hub motor, Controller, 12v regulator, 5v regulator  and chips, basically everything.
### 12v Regulator (10a)
* The 12v regulator is the power supply of stop light, Side lights, Headlights, 5v and 3.3v Regulator and HIGH braking, Horns and alarm system. This one never turns off.
### 5v and 3.3v Regulators, Logic Level Power
* This part of the power works at logic level. It supplies ESP32 modules, PN532 NFC module, Screens, analog switch module, LEDs (small ones), Current viewer breakout board and more.
* It filters the regulated voltage via capacitors and prevents spikes. Also prevents resets on the ESP32 modules.

## Signal Tree
* Every component needs signal to communicate with each other. that might be a data signal, a HIGH/LOW signal or a value signal.
* In this tree, The signal Connections are the main topic. Theres signals that include data, (NFC, Screen I2C and SPI signals, TX and RX data, and more.) Value (LED connections, INA226 Current sensor, NTC etc.)
* and HIGH/LOW signals( NFC key on/off, Power, Brake sensor on off etc.)
* 
