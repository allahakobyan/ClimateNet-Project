# Setting up a ClimateNet device

First, you will need a ClimateNet device. If you don't have one, the minimum you need to get this firmware to work is:
- an ESP32 microcontroller,
- an SPS30 particulate matter sensor,
- a BME280 temperature and humidity sensor,
- an SCD41 carbon dioxide sensor,
- an LTR390 UV sensor,
- a DS3231 real-time clock (RTC),
- a breadboard or perfboard.

> The BME280 sensor can be replaced with a BMP280 sensor, but this configuration is unsupported. Due to hardware limitations of the BMP280, humidity measurements will not be available in this case.

## Wiring
On a complete ClimateNet device, make sure that the two PCBs are connected with a (short) RJ45 cable.
> This is the same type of cable used for Ethernet, but **do NOT plug either PCB into network equipment**. The cable is only used as a convenient way to connect pins across the PCBs, and neither PCB uses any networking protocol. Connecting this cable to an Ethernet device, such as a switch or an Ethernet port on a motherboard, could damage it or your ClimateNet device.

If you are instead using the minimal setup described above:
1. Connect the SCL and SDA pins of all sensors and the DS3231 to pins 21 and 22 of the ESP32 respectively.
2. Connect the ground (GND) pins of the ESP32, sensors and RTC together.
3. Connect the ESP32's 3V3 pin to sensors that need it. The SPS30 needs a separate 5V line.

Now, it's time to configure your ClimateNet device.

## Configuration
In `climatenet5`, copy `cn5_config_example.h` and rename it into `cn5_config.h`. Edit it and fill in your values:
| Name            | Value                                                            |
|-----------------|------------------------------------------------------------------|
| `SERVER_URL`    | The URL of the `fromEspToRDS` endpoint on the ClimateNet server. |
| `DEVICE`        | Your device's unique ID                                          |
| `WIFI_SSID`     | The SSID (name) of your Wi-Fi network                            |
| `WIFI_PASS`     | The password of your Wi-Fi network                               |
| `SLEEP_MINUTES` | How long to wait between measurements, in minutes (default: 10)  |

Then, copy `cn5_config.h` into `1_set_rtc_from_internet`.

## Installation
First, install the following libraries into the Arduino IDE:
- Adafruit BME280 Library,
- Adafruit LTR390 Library,
- bb_scd41,
- BME280 (by Tyler Glenn),
- BitBang_I2C,
- RTClib,
- Sensirion I2C SPS30.

To make sure that the clock is set correctly, a time setter program must first be uploaded.

1. Make sure that the toggle switch on your ClimateNet device is **off**.
2. Connect the ESP32 to your computer.
3. In `1_set_rtc_from_internet`, upload `1_set_rtc_from_internet.ino`.
4. Set the serial monitor to **115200 baud**.
5. You should see the time in Armenia; make sure that it is correct.

Once the time is correctly set, the main ClimateNet sketch can be uploaded.

1. In `climatenet5`, upload `climatenet5.ino`.
2. Set the serial monitor to **115200 baud**.
3. You should see the device start measuring climate data.
