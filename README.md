
**Picture here, dont forget!**

# VoltForge-Apex-12
A Custom E-scooter with a VCU board that includes safety tools, a buck regulator and anything a scooter needs.

## Required Settings for the Firmware:
*  TWO Boards, ONE File. Upload the Code twice.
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
 * SAFETY: bench test only. Throttle and the physical brake MUST stay
  hardwired to the commercial controller. The ESP32 never drives the
  motor. The brake GPIO here drives the brake LIGHT only. NFC does not
  immobilize anything by itself - it must cut the controller ignition
  or a DC contactor in the real build. Do not ride on this firmware.

## Why Im Designing/Building This Project?
I saw a sumptuous E-scooter on  Youtube From a brand called "Mad Max Pro X". I looked up for some parts and designed everything *in my head.* So Now Im building one for Hack Club Forge, Fully Open-Source So Everyone Can build their own. Also, I wanted to solve a problem: Transportation is usually  slow, expensive and boring. With this E-scooter, You can go fast, have fun and fully-charge it at about 6 hours for a ~60km range.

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

## Custom VCU (PCB & Hardware)
The VCU board was designed by me With the help of AI. AI was used to understand how The vehicle can be better without making it over-complicated.
### The VCU board Features
The board uses a ESP32 Devkitc-1 to upgrade The main Controller.It communicates with a second ESP-32 devboard that is placed at the handlebars. The second ESP features 2 screens for dashboard and info, a NFC module and light control. The main ESP board (s3-N16R8) adds features such as gyroscope, signaling, strobe stop lights, Horn and alarm control, regen and e-brake control for wheelies and more. Its main Purpose is  Adding more features and giving more Customization over the vehicle to the user.
* Has Brake-Controlling(Regen Braking ON/OFF, Brake sensors threshold value etc.)
* Has Its own Light-Ecosystem that allows you to Control The amount of light and the color of it. You can also add Customs animations and effects such as RBG lights and blinking, fading etc.
* Has its own Voltage Regulator: You supply it with a 72v battery and you get Any type of voltage you need! Includes 12v, 5v, 3.3v and if you need, you can add 24 volts or more. Or even a Phone Charger! The only limit is your creativity Since this is all Open-Source. It also supplies itself with that regulated voltage so no need for an extra battery.
* Adds More securtiy: Constantly checks Hall sensors on the motor and the gyroscope to see if the vehicle is moved. If it is, The Horn and Lights Turn on, letting everyone around to know that the vehicle is being stolen. (Can be disabled.) Also adds NFC Lock instead of traditional keys so even straight wiring wont work and only you can open it.
* DashBoard Features: Controls 2 OLED I2C/SPI screens (2" and 1.8") to display info about speed, Battery status(temperature, Current pull, Amount of power remaining.) Light status, Sensor status ( Brake lights, hall sensors etc.) More info can be added by editing and reuploading the Code to the ESP32 board.


## Schematics
The Schematics were designed in **Kicad**.

## PCB Design
The PCB was designed in **Kicad**.

## CAD Design
The CAD design was made in **Fusion360**
Uses an Old/broken Motorcycle chassis by cutting and rewelding it in a custom geometry that fits everything perfectly.
