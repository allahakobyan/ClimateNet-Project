#pragma once
// generic includes

// sensor libraries
#include <BME280I2C.h>
#include "Adafruit_LTR390.h"
#include <SensirionI2cSps30.h>
#include <bb_scd41.h>
#include <RTClib.h>

// control esp32 rtc
#include "driver/rtc_io.h"

// for i2c
#include <Wire.h>

// for sending data over wi-fi
#include <WiFi.h>
#include <HTTPClient.h>
