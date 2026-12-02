#include "includes.h"
#include "measure.h"

#define SERIAL_BAUD 115200

// ---- EDIT THESE ----
const char* WIFI_SSID  = "YOUR_WIFI_NAME";
const char* WIFI_PASS  = "YOUR_WIFI_PASSWORD";
const char* SERVER_URL = "http://YOUR_SERVER/api/data";   // where the JSON is sent
const char* DEVICE     = "device5";                       // our device is number 5
#define SLEEP_MINUTES 5                                   // deep sleep between measurements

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
  http.end();
}

void setup() {
  // put your setup code here, to run once:
  Serial.begin(115200);

  while(!Serial) {} // Wait
  Wire.begin(32, 33); // our board: SDA = GPIO32, SCL = GPIO33

  // clock: if it lost power, set it to the time this sketch was compiled
  rtc.begin();
  if (rtc.lostPower()) rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));

  WiFi.begin(WIFI_SSID, WIFI_PASS);      // connects while the sensors warm up

  setup_measurement();
  measure();

  // wait for Wi-Fi (max 15 s), send, then sleep
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 15000) delay(100);
  if (WiFi.status() == WL_CONNECTED) sendData();
  else Serial.println("No Wi-Fi, skipping this one.");

  // DEEP SLEEP: the ESP32 turns almost everything off and starts again from setup()
  Serial.println("Going to sleep...");
  Serial.flush();
  esp_sleep_enable_timer_wakeup(SLEEP_MINUTES * 60ULL * 1000000ULL);
  esp_deep_sleep_start();
}

void loop() {
  // never reached: after deep sleep the ESP32 restarts in setup()
}
