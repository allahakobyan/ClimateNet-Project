#include "includes.h"
#include "measure.h"
#include "config.h"

#define SERIAL_BAUD 115200


RTC_DS3231 rtc;

// the sensor values live in measure.ino
extern float temp, hum, pres, lux, uvi, co2, pm1, pm25, pm10;

String num(float v, int decimals) {      // NaN -> null, so the JSON stays valid
  return isnan(v) ? String("null") : String(v, decimals);
}

void sendData() {
  DateTime now = rtc.now();
  String json = "{\n\"device\": \"" + String(DEVICE) + "\",\n\"data\": [\n{\n";
  String ts = now.timestamp(DateTime::TIMESTAMP_FULL);
  ts.setCharAt(10, ' ');                 // "2026-01-30T13:35:00" -> "2026-01-30 13:35:00"
  json += "\"time\": \"" + ts + "\",\n";
  json += "\"bme_temp\": "     + num(temp, 2) + ",\n";
  json += "\"bme_humid\": "    + num(hum, 2)  + ",\n";
  json += "\"bme_pressure\": " + num(pres, 2) + ",\n";
  json += "\"pm1\": "          + num(pm1, 1)  + ",\n";
  json += "\"pm2_5\": "        + num(pm25, 1) + ",\n";
  json += "\"pm10\": "         + num(pm10, 1) + ",\n";
  json += "\"co2\": "          + num(co2, 0)  + ",\n";
  json += "\"uv\": "           + num(uvi, 2)  + ",\n";
  json += "\"lux\": "          + num(lux, 1)  + "\n";
  json += "}\n]\n}";
  Serial.println(json);

  HTTPClient http;
  http.begin(SERVER_URL);
  http.addHeader("Content-Type", "application/json");
  int code = http.POST(json);
  Serial.print("Server answered: ");
  Serial.println(code);
  if (code < 0) Serial.println(http.errorToString(code));   // e.g. connection / TLS problems
  http.end();
}

void setup() {
  
  Serial.begin(115200);
  Serial.println("ClimateNet starting up...");

  Wire.begin(21, 22);

  // set up clock
  if (!rtc.begin()) Serial.println("RTC not found!");
  // if it lost power, set it to the time this sketch was compiled
  if (rtc.lostPower()) rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  // configure the DS3231 pins/alarms (alarm pin = interrupt output)
  rtc.disable32K();
  rtc.writeSqwPinMode(DS3231_OFF);
  rtc.disableAlarm(2);
  rtc.clearAlarm(1);

  Serial.print("Measurement started on ");
  Serial.println(rtc.now().timestamp(DateTime::TIMESTAMP_FULL));

  WiFi.begin(WIFI_SSID, WIFI_PASS);      // connects while the sensors warm up

  setup_measurement();
  Serial.println("Sensors set up, starting measurement.");
  timed_measure();
  measure_pm_shutdown();                 // stop the SPS30 fan/laser before sleeping

  // wait for Wi-Fi (max 15 s), send, then sleep
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 15000) delay(100);
  if (WiFi.status() == WL_CONNECTED) sendData();
  else Serial.println("No Wi-Fi, skipping this measurement.");

  // DEEP SLEEP: the ESP32 turns almost everything off and starts again from setup()
  Serial.println("Going to sleep...");
  Serial.flush();

  // set an alarm to wake the ESP32 up
  DateTime nowT = rtc.now();
  uint32_t period = SLEEP_MINUTES * 60UL;
  uint32_t t = nowT.unixtime();
  uint32_t next = (t / period + 1) * period;
  if (next - t < 20) next += period;
  rtc.clearAlarm(1);
  rtc.setAlarm1(DateTime(next), DS3231_A1_Date);
  Serial.print("Next wake-up at ");
  Serial.println(DateTime(next).timestamp(DateTime::TIMESTAMP_FULL));
  // set pullup
  rtc_gpio_pullup_en(GPIO_NUM_25);
  // tell the ESP32 to wake up on pin 25
  esp_sleep_enable_ext0_wakeup(GPIO_NUM_25, 0);
  // add a backup timer using the internal clock
  esp_sleep_enable_timer_wakeup((next - t + 60) * 1000000ULL);
  esp_deep_sleep_start();
}

void loop() {
  // never reached: after deep sleep the ESP32 restarts in setup()
}
