# ClimateNet-Project
Our implementation of the TUMO Labs x UFAR ClimateNet 2.0 project.

The ClimateNet device is a device that captures climate and weather data, including CO₂ concentration, PM1.0/PM2.5/PM10 levels, the UV index and temperature, to help communities track climate change. This device is designed around an ESP32 with two custom PCBs.

This repository contains the source code of the ClimateNet firmware.

## Setup
If you want to set up a ClimateNet device, see the **[setup guide](SETUP.md)**. It covers everything necessary to get the ClimateNet firmware working on an ESP32: sensors, wiring, configuration and code upload.

## Developing
This project uses the Arduino IDE set up for ESP32 development.

### Project structure
This project contains 2 Arduino programs (sketches): the main ClimateNet sketch and a small sketch that writes accurate time to the RTC.
```
1_set_rtc_from_internet       - RTC setter sketch
├ 1_set_rtc_from_internet.ino - MAIN FILE
└ cn5_config_example.h        - config file example

climatenet5                   - main ClimateNet sketch
├ climatenet5.ino             - MAIN FILE (program flow and data uploading)
├ cn5_config_example.h        - config file example
├ cn5_includes.h              - generic include statements (which add libraries) for every file
├ cn5_measure.ino             - sensor code and measure() function
├ cn5_measure.h               - header file corresponding to cn5_measure.ino
├ cn5_scanner.ino             - I²C scanner test
└ cn5_timed_measure.ino       - wrapper for measure() that scans periodically
```

### Building
To work on ClimateNet firmware, clone this repository, open the main file of the sketch (program) you want to work on in the Arduino IDE, then install the following libraries:
- Adafruit BME280 Library,
- Adafruit LTR390 Library,
- bb_scd41,
- BME280 (by Tyler Glenn),
- BitBang_I2C,
- RTClib,
- Sensirion I2C SPS30.

## Resources
The following resources were used when developing the ClimateNet firmware:

- ClimateNet program slides,
- Samples of the aforementioned libraries։
  ֊ [BME_280_I2C_Test.ino](https://github.com/finitespace/BME280/blob/master/examples/BME_280_I2C_Test/BME_280_I2C_Test.ino),
  - [ltr390_test.ino](https://github.com/adafruit/Adafruit_LTR390/blob/master/examples/ltr390_test/ltr390_test.ino),
  - [ds3231.ino](https://github.com/adafruit/RTClib/blob/master/examples/ds3231/ds3231.ino) from RTClib,
  - [exampleUsage.ino](https://github.com/Sensirion/arduino-i2c-sps30/blob/main/examples/exampleUsage/exampleUsage.ino) from Sensirion I2C SPS30.

_The code was written with the assistance of Claude._
