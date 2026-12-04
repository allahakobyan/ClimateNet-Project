// ClimateNet - STEP 1: set the DS3231 clock from the internet (run this ONCE).
// Upload this sketch, open the Serial Monitor (115200), wait for "RTC IS SET".
// Then upload the main sketch (2_climatenet5).
//
// The clock is set to ARMENIA time (UTC+4). Internet time is UTC, so we add 4 hours.
// If your server wants UTC instead, change UTC_OFFSET_HOURS to 0.

#include <Wire.h>
#include <WiFi.h>
#include <time.h>
#include <RTClib.h>
#include "cn5_config.h"            // copy cn5_config_example.h -> cn5_config.h and fill in Wi-Fi

#define UTC_OFFSET_HOURS 4         // Armenia = UTC+4 (no daylight saving)

RTC_DS3231 rtc;

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("Setting the RTC from the internet...");

  Wire.begin(21, 22);
  if (!rtc.begin()) {
    Serial.println("RTC not found! Check the wires (SDA=21, SCL=22).");
    while (true) delay(1000);
  }

  // 1. Wi-Fi
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 30000) delay(200);
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("No Wi-Fi. Check WIFI_SSID / WIFI_PASS in cn5_config.h and restart.");
    while (true) delay(1000);
  }
  Serial.println("Wi-Fi connected.");

  // 2. internet time (NTP). time() gives UTC seconds.
  configTime(0, 0, "pool.ntp.org", "time.google.com", "time.cloudflare.com");
  time_t utc = 0;
  t0 = millis();
  while (millis() - t0 < 20000) {
    utc = time(nullptr);
    if (utc > 1700000000) break;     // a real date (after 2023)
    delay(200);
  }
  if (utc < 1700000000) {
    Serial.println("Could not get the time from the internet. Restart and try again.");
    while (true) delay(1000);
  }

  // 3. write UTC + 4 hours into the DS3231
  uint32_t local = (uint32_t)utc + UTC_OFFSET_HOURS * 3600UL;
  rtc.adjust(DateTime(local));

  // clean alarm settings, so the main sketch starts from a clear state
  rtc.disable32K();
  rtc.writeSqwPinMode(DS3231_OFF);
  rtc.disableAlarm(1);
  rtc.disableAlarm(2);
  rtc.clearAlarm(1);
  rtc.clearAlarm(2);

  WiFi.disconnect(true);
  Serial.println("RTC IS SET. Now upload the main sketch (2_climatenet5).");
}

void loop() {
  // show the clock every second so you can compare it with your phone
  Serial.print("RTC time (Armenia): ");
  Serial.println(rtc.now().timestamp(DateTime::TIMESTAMP_FULL));
  delay(1000);
}
