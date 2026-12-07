# esp32 radar system

an ultrasonic sensor on a servo sweeps back and forth and shows the distances on a web page over wi-fi.

![radar website](docs/radar_website.png)

![radar build](docs/radar_build.png)
## CAD

**Onshape link:** [Onshape](https://cad.onshape.com/documents/337aec327dd3e811ed44ad64/w/f5da3029f5533b2866af33c9/e/df3982925d2218b830f51cb9?renderMode=0&uiState=6b161050cc8cf18a0a196525)

## parts

* esp32
* esp32-s3 dev board
* sg90r servo
* hc-sr04 ultrasonic sensor
* jumper wires and breadboard
* zip tie
* 2 3d printed parts in the [CAD folder](CAD)

the servo can be powered without a power supply, but i used one.

## software

1. download this repo. the code is in [firmware/main/main.ino](firmware/main/main.ino)
2. install the arduino ide
3. in boards manager install "esp32" by espressif, then pick board "esp32s3 dev module"
4. in library manager install:
* websockets by markus sattler
* esp32servo
5. in main.ino set your wi-fi name and password ( needs to be 2.4 ghz)
6. upload, open the serial monitor at 115200
7. open the ip address prints 

**You are donnee!!*

## build

see the [assembly guide](docs/assembly.md)

![wiring diagram](docs/esp32_radar_wiring.png)
