
**Picture here, dont forget!**

# VoltForge-Apex-12
As the goal, theres also a point that makes this project safer compared to others: **HLSS, Hardware-Level-Secure-System.** While other kits have only a motor, a controller and a battery to make it ride, this Project adds safety and fun features. The Gyroscope Module-**LSM6DS3** Measures acceleration,leaning and direction. When the Scooter/Bike leans too far, it can cut power through a piece of code embedded to the system so it doesnt cause any accidents. INA226 Current module measures Current being pulled, so it can cut power in case of a short circuit and you can also monitor Battery status and more. Some features are Admin-Leveled, Some are member-Leveled so they can do certain things and some are made for just observing such as the resistor dividers. With enough and better coding, this project can be Improved to a level where it can outperform luxury e-vehicles. (unfortunately, I cant code that much and good for now.)

## Required Settings for the Firmware:
*  Two Boards, ONE File. Upload the Code twice.
   1. Set BOARD_ROLE 1 at the code -> flash the HANDLEBAR unit. (ESP32 #1)
   2. Set BOARD_ROLE 2 at the code -> flash the MAIN/VCU unit. (ESP32 #2)
#### Select and set the Board:  Tools > Board > esp32 > "ESP32S3 Dev Module"
    Flash Size 16MB, PSRAM "OPI" (N16R8), Upload Speed 921600 bauds
## Required Library Setup
* Go to Libraries (Tools > Manage Libraries):
    - Adafruit GFX Library
    - Adafruit ILI9341
    - Adafruit SSD1306
    - Adafruit PN532
    - Adafruit INA226
    - Adafruit LSM6DS
    - Adafruit NeoPixel
    - Adafruit Unified Sensor
 * Warning: While testing the firmware, Be sure that there isnt anything plugged that can move like the motor. It might cause accidents, injuries and fire.
   
## Why Im Designing/Building This Project?
While Scrolling through the internet, i came across people designing their own e-vehicles with kits they buy from internet. I thought some and accepted this as a Challenge, but i put a goal for myself: Make it as cheap as you can, make it better and stronger than they do. So here i am, designing PCBs, making schematics and learning to use programs such as Kicad more efficiently.

## Features
* 1x 3000w (3kw) BLDC motor with 3 hall sensors
* 1x 72v 30ah LiFePO₄ Battery For high power and range
* 2x ESP32 Controller for Hardware & Software level Controls
* 1x 2" TFT SPI screen For Speedometer and important features
* 1x 1.8" TFT screen for features
* 1x Custom VCU (Vehicle-Control-Unit) board for adding extra features.
* Later-Added sensors(battery temperature,current viewer etc.) for more features and safer riding
* OPtimizes and Upgrades a normal controller for more control, giving you More Customization Over the Vehicle.
* Lighting Ecosystem: Adds addressable LEDs and Control Over every light on the vehicle for a coller, More custom look.


## Hardware And Body Design
* The Design Was Inspired From the Luxuriest E-Scooter on the market: MAD MAX Pro X.
* The Custom VCU Board Adds More features to a Normal e-bike controller and gives you more customization over it, making it cooler.
* The body/chassis was designed in Fusion to make it look like a normal E-scooter but better. (still big ahh thing tbh)
* The chassis is will be built from an old Motorcycle that also uses 12-inch wheels. It was completely redesigned except some mechanical parts(suspension,brakes etc.) And welded.

## Repository Structure
```text
VoltForge-Apex-12/
├── BOM Files/          # Full bill of materials for the PCB and other build components (with links and costs).
├── Firmware/           # .ino firmware files for both ESP32 boards. (Currently untested and unsafe—use with caution!)
├── Images/             # All repository images, including PCB layouts, schematics, CAD models, and 3D renders.
├── Kicad_Files/        # Main KiCad project files (.kicad_sch, .kicad_pcb, .kicad_pro) and Gerber files.
├── PCBs_SEPARATED/     # Boards A, B1, and B2 as separate .kicad_pcb files (only needed for manufacturing).
└── docs/               # Important documentation files (.md) that should be read before getting started.
```
## Custom VCU (PCB & Hardware)
The VCU board was designed in **Kicad** AI was used to understand how The vehicle can be made better without making it over-complicated.
### The VCU board Features
The board uses 2x ESP32-S3 Devkitc-1 N16R8 to upgrade The main Controller.They communicate via UART and are placed seperately for entirely different purposes. The main ESP board (s3-N16R8) adds features such as gyroscope, signaling, strobe stop lights, Horn and alarm control and e-brake control for wheelies and more. The second ESP features 2 screens for dashboard and info, a NFC module and light control. Its main Purpose is  Adding more features and giving more Customization over the vehicle to the user.
* Has Brake-Controlling( Brake sensors threshold value [requires potentiometer-type switches] etc.)
* Has Its own Light-Ecosystem that allows you to Control The amount of light and the color of it. You can also add Customs animations and effects such as RBG lights and blinking, fading etc.
* Has its own Voltage Regulator: You supply it with a 72v battery and you get Any type of voltage you need! Includes 12v, 5v, 3.3v and if you need. Or even a Phone Charger(I didnt added that one, because i dont think its needed) The only limit is your creativity Since this is an all Open-Source, MIT licensed project. It also supplies itself with that regulated voltage so no need for an extra battery.
* Adds More securtiy: Constantly checks Hall sensors on the motor and the gyroscope to see if the vehicle is moved. If it is, The Horn and Lights Turn on, letting everyone around to know that the vehicle is being stolen. (Can be disabled.) Also adds NFC Lock instead of traditional keys so even straight wiring wont work and only you can open it.
* DashBoard Features: Controls 2 OLED I2C/SPI screens (2" and 1.8") to display info about speed, Battery status(temperature, Current pull, Amount of power remaining.) Light status, Sensor status ( Brake lights, hall sensors etc.) More info can be added by editing and reuploading the Code to the ESP32 board.


## Schematics
The Schematics were designed in **Kicad**.
You can Find the Schematics in  [/Kicad_Files]

## PCB Design
The PCB was designed in **Kicad**.
You can Find the PCB files in  [/Kicad_Files] and  in [PCbs_SEPERATED]
## CAD Design
The CAD design was made in **Fusion360**
The Chassis is made from an old motorcycle Frame that also uses 12-inch wheels. The old frame is cut, reshaped and welded together in a geometry suitable for this project that fits components.
