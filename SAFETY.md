# WARNING: IM NOT RESPONSIBLE FOR ANY ACCIDENTS. I DO NOT ACCEPT LAWSUITS, BLAMING OR ANYTHING ELSE THAT IS CAUSED BY/MADE WHILE DOING/USING THIS DEVICE. EDUCATIONAL PURPOSES ONLY.
## Test Everything before a ride and before assembly. safety first, noone gets a second life. Youre on your own, so be careful.

# This .md file is made for safety reasons.

## About the Safety of the Battery:
 * The Battery is a LiFePO4 Battery and is 72v and 30ah (Amp/Hours).
 * This type of batteries usually never cause fire, but with one catch. **Less energy density.** *These* cells are heavier and bigger, and carry *less* capacity, but theyre safer, and also last more. (Compared to Li-ion and LiPO batteries, They last ~3 times more. (~1000 charge loops versus ~3000 depending on the use.)
* However, you have to use their own charger. A lipo/li-ion charger doesnt work, they carry different voltages and work at different chemistry. Use a CC-CV (Constant Current-Constant Voltage) Charger and dont bypass the recommended amount of voltage and current for the safety of the battery. If youre using 24s, use a 24s Charger, not a 26s one.
* If youre building the battery yourself, Use a quality BMS (battery-management-system) Module for safety. Calculate the required amount of current for the Hub motor, and buy a BMS thats about 20A higher, because at sudden starts, the motor pulls more current.
* Use Thick Wires. I know a thinner would also work (probably if it isnt too thick) but putting $5 More and buying a Thicker one prevents Heating, softening and shortcut risks. again, your motor can pull more current at sudden starts than its normally supposed to.
* Protect the battery. Use a non- fire catching casing, put it inside a metal casing  and prevent falls, dents, or anything sharp.
* Make sure your BMS has LV (Low Voltage) Cutoff, so you dont harm the battery.

## Current Protecting, charging  and current resistor
* Use a Fuse/ breaker that can support high current ( for example, 100A) and put it to your battery connector, not your power line. Theres also a Shunt resistor that you will need to use for Live current pull viewing and voltage viewing. Connect it to the GND ( Ground) side, NOT the VCC SIDE, IT WILL BURN EVERYTHING because INA226 sensor connects to this resistor, and its connecting to the esp.

## Hub Motor, Sudden Torque and mechanical connections:
* The Hub motor is a BLDC motor, so when you give it electricity, it gives the most torque i can give. Use  a Thick steel swingarm, torque arms and a nice suspension on both front and rear wheels.
* Use a Kill switch additional from the Fuse/breaker that instantly cuts power off. Put it somewhere on the handlebars, so at any accident, you can stop the vehicle and prevent any worse injuries/accidents.
* While welding the Chassis, Double-check every weld and test everything before riding for the first time.
* If possible, a Professional welder should do the welding of the chassis. Design the geomtery and mark the places that you will connect the steel together. Test the load, Dont use rusty Metal and Test the welds. Alignment should be geometrically nearly-perfect for a smooth and safe ride. if its bad, dont ride it.

## Legal Riding &  where to ride at
* This vehicle is considered as an e scooter, but its bigger and faster than a normal one, so you can kinda call it a Hyper-scooter, just like will mason scooters.
* If youre going to ride at a highway/ a road thats open to traffic, use a 25km/h limiter to not to get a fine and for safety.
* If youre going to ride it at  your own private property, Have fun! i got nothing to say about that, just be careful.
