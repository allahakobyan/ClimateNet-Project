#include "includes.h"
#include "measure.h"
#include "config.h"

#ifndef MEASURE_INTERVAL_MS
#define MEASURE_INTERVAL_MS 5000UL     // one measurement every 5 s
#endif

#ifndef MEASURE_DURATION_MS
#define MEASURE_DURATION_MS 180000UL   // ...for 3 minutes
#endif

// the sensor values are in measure.ino
extern float temp, hum, pres, lux, uvi, co2, pm1, pm25, pm10;

// running sum + count for one value; NaN readings (failed sensor) are skipped
struct Avg {
  float sum = 0;
  uint16_t n = 0;
  void add(float v) { if (!isnan(v)) { sum += v; n++; } }
  float get() { return n ? sum / n : NAN; }
};

// waits for the SPS30 to warm up, measures every 5 s for 3 min,
// then leaves the averages in temp, hum, pres, lux, uvi, co2, pm1, pm25, pm10
void timed_measure() {
  Avg aTemp, aHum, aPres, aLux, aUvi, aCo2, aPm1, aPm25, aPm10;
  uint16_t rounds = 0;

  Serial.println("Waiting for the SPS30 to initialize...");
  wait_for_sps();

  uint32_t start = millis();
  uint32_t next = start;
  while (millis() - start < MEASURE_DURATION_MS) {
    // a failed read must not re-add the previous round's value
    temp = hum = pres = lux = uvi = co2 = pm1 = pm25 = pm10 = NAN;

    measure_co2_start();         // CO2 needs ~5 s, so start it first
    measure_bme();
    measure_light();
    measure_co2_finish();
    measure_pm();
    print_readings();

    aTemp.add(temp);  aHum.add(hum);   aPres.add(pres);
    aLux.add(lux);    aUvi.add(uvi);   aCo2.add(co2);
    aPm1.add(pm1);    aPm25.add(pm25); aPm10.add(pm10);
    rounds++;

    // wait out the interval after the start of this round (no wait if it ran longer)
    next += MEASURE_INTERVAL_MS;
    while ((int32_t)(millis() - next) < 0) delay(10);
  }
  measure_co2_shutdown();

  temp = aTemp.get();  hum = aHum.get();   pres = aPres.get();
  lux = aLux.get();    uvi = aUvi.get();   co2 = aCo2.get();
  pm1 = aPm1.get();    pm25 = aPm25.get(); pm10 = aPm10.get();

  Serial.print("Timed measurement done, rounds: ");
  Serial.println(rounds);
  Serial.println("Averages:");
  print_readings();
}
