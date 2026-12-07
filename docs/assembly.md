# assembly

1. follow the wiring below
2. print the two parts from the [CAD folder](../CAD)
3. zip tie the sensor to the sensor holder

## wiring

![wiring diagram](esp32_radar_wiring.png)

echo is 5v and the esp32 is 3.3v, so echo goes through a voltage divider.

the servo can run from the board's 5v without a power supply. I used one anyway in the picture!!
