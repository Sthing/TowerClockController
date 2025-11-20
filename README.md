# Thing's Tower Clock Controller

An Arduino program to control a Tower Clock.

## Background
The tower clock in Ansgar's Church, Aalborg, Denmark is driven by a 230V AC motor through some gears.

One of the gears rotate 30 times faster than the minute hand, ie it has a 180 degree rotation every time the minute hand moves one minute forward.

On this gear there is a plastic disc where one half has a ~5mm larger radius than the other half.

This disc is used to control a large "micro switch", so the NC-terminal is connected for half a revolution, and the NO-terminal for the other half.
The NC and NO terminals are connected to the master clock, and the common terminal is connected to the AC motor.

Let's say that the disc is rotated so that the NC terminal has just been connected.

When the master clock applies power to the NC terminal the motor is switched on, and the clock hands move forward.

When the minute hand has moved one minute the plastic disc has turned 180 degrees, the micro switch is toggled, and the motor stops.

After a minute the master clock will remove power from the NC terminal and apply it to the NO terminal instead.

Motor runs, gears turn, hands move, micro switch toggles, motor stops.

So to keep the tower clock running correctly the master clock must simply once a minute toggle the 230V AC supply for the motor between the two wires connected to the NC and NO terminals on the micro switch.

## Components

- Standard 12-unit DIN rail enclosure
  ([Biltema 35-0067](https://www.biltema.dk/byggeri/elinstallationer/standardcentral/standardkapsling-12-moduler-2000054143)).
- [Mean Well DR-15-5](https://www.tme.eu/en/details/dr-15-5/din-rail-mounting-power-supplies/mean-well/)
  (230V AC => 5V DC, 2.4A) power supply.
- Two [Crydom H12D4850PG-10](https://www.sensata.com/sites/default/files/a/sensata-h1-series-h12d-ac-panel-mount-ssr-datasheet.pdf?cb=73596067)
  solid state relays with DIN mount (for switching power to the tower clock motor).
- [Cheap-Yellow-Display](https://github.com/witnessmenow/ESP32-Cheap-Yellow-Display)
  (ESP32 with integrated touch screen).
- Custom PCB with level shifters for the SSRs. Used to mount the CYD. [KiCad design here](KiCad/CYD-carrier/).
- Two [DRG-03](https://www.aliexpress.com/item/1005006108177530.html) PCB mounting brackets for DIN rail.

## Design

### Hardware

Connector CN1 on the CYD features GND, 3.3V, GPIO22 and GPIO27. So these two GPIOs are used to drive the Solid State Relays. GPIO27 has a pull-up resistor on the CYD, so we use the outputs as "active low".

The ESP32 is a 3.3V device, and the solid state relays requires 4-32V to turn on. Thus the custom PCB includes inverting level shifters for the two SSRs.

The CYD USB-connector is connected to a USB-B panel mount connector in the enclosure.
This way it is eay to connect a computer to the USB/serial console for service.

### Software

#### Dependencies

LCD display: [TFT_eSPI](https://github.com/Bodmer/TFT_eSPI).
Can be installed from the library manager (Search for "TFT_eSPI").
Uses HSPI according to the config in Arduino/libraries/TFT_eSPI/User_Setup.h,
copied from https://github.com/witnessmenow/ESP32-Cheap-Yellow-Display/blob/main/DisplayConfig/User_Setup.h

TrueType Font support: [OpenFontRender](https://github.com/takkaO/OpenFontRender).

Touch screen: [XPT2046](https://github.com/PaulStoffregen/XPT2046_Touchscreen).
Can be installed from the library manager (Search for "XPT2046").

#### WiFi and NTP
The program uses NTP to keep the internal clock accurate. 
So the board must connect to a WiFi network.
Use the USB/serial console to configure the SSID and password.

#### Display
When the program is running it will show:
- the current time and date
- the actual position of the clock hands
- error messages if needed (eg "NTP server not responding")

Touching the display will let you enter the actual position of the clock hands.

#### Non-Volatile Storage (NVS)
There is no feedback from the clock mechanism to the electronics - see the description above in
the section [Background](#background).
But we need to remember the position of the hands, also across restarts.
So we save the position of the hands to Non-Volatile Storage (NVS) every time we move the hands forward.

This results in a lot of writes to EEPROM, but even using the default 20KB NVS-partition
it should not be a problem. However I have changed the partitioning so the NVS-partition is 160KB instead.

See https://docs.espressif.com/projects/esp-faq/en/latest/software-framework/storage/nvs.html for details.

The partitioning is defined in [partitions.csv](partitions.csv) and is automatically picked up by the Arduino IDE.

#### Console
For service and debugging you can connect a USB/serial console at 115200, 8N1.

Try to send HELP\n.

The possible commands are described in [Console.ino](Console.ino).

#### I18N
Text are simply entered in Danish, and the timezone is set to CET in [Time.ino](Time.ino).

#### Watchdog
Not yet implemented.

## Author

Written by Søren Thing.

[MIT license](LICENSE).