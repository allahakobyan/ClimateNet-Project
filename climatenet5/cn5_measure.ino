#include "cn5_includes.h"
#include "cn5_measure.h"
#include "cn5_config.h"

#ifdef NO_ERROR
#undef NO_ERROR
#endif
#define NO_ERROR 0

BME280I2C bme;  

SensirionI2cSps30 sps30;
Adafruit_LTR390 ltr = Adafruit_LTR390();
SCD41 scd41;

static char sps_errorMessage[64];
static int16_t sps_error;

// set in setup_measurement(); a missing sensor is skipped instead of hanging the device
static bool bmeOk = false;
static bool ltrOk = false;

float temp = NAN, hum = NAN, pres = NAN;
float lux = NAN, uvi = NAN, co2 = NAN;
float pm1 = NAN, pm25 = NAN, pm10 = NAN;

void setup_measurement() {
  bmeOk = bme.begin();
  if (!bmeOk) {
    Serial.println("Could not find a BME280 sensor! Humidity and pressure readings will not be available.");
  } else {
    switch(bme.chipModel()) {
       case BME280::ChipModel_BME280:
         Serial.println("Found a BME280 sensor! Success.");
         break;
       case BME280::ChipModel_BMP280:
         Serial.println("Found a BMP280 sensor! Humidity readings will not be available.");
         break;
       default:
         Serial.println("Found unknown sensor at the BME280 addresses!\nPlease configure this sensor to use another address.\nHumidity and pressure readings will not be available.\n");
    }
  }

  ltrOk = setup_ltr390();

  sps30.begin(Wire, SPS30_I2C_ADDR_69);
  sps30.stopMeasurement();
  sps30.startMeasurement(SPS30_OUTPUT_FORMAT_OUTPUT_FORMAT_UINT16);

  scd41.init(-1, -1);                       
  scd41.start(SCD41_MODE_SINGLE_SHOT);
}

bool setup_ltr390() {
  if ( ! ltr.begin() ) {
    Serial.println("Couldn't find an LTR390 sensor! UV and lux readings will not be available.");
    return false;
  }
  Serial.println("Found an LTR390 sensor!");

  ltr.setMode(LTR390_MODE_UVS);
  if (ltr.getMode() == LTR390_MODE_ALS) {
    Serial.println("In ALS mode");
  } else {
    Serial.println("In UVS mode");
  }

  ltr.setGain(LTR390_GAIN_3);
  Serial.print("Gain : ");
  switch (ltr.getGain()) {
    case LTR390_GAIN_1: Serial.println(1); break;
    case LTR390_GAIN_3: Serial.println(3); break;
    case LTR390_GAIN_6: Serial.println(6); break;
    case LTR390_GAIN_9: Serial.println(9); break;
    case LTR390_GAIN_18: Serial.println(18); break;
  }

  ltr.setResolution(LTR390_RESOLUTION_16BIT);
  Serial.print("Resolution : ");
  switch (ltr.getResolution()) {
    case LTR390_RESOLUTION_13BIT: Serial.println(13); break;
    case LTR390_RESOLUTION_16BIT: Serial.println(16); break;
    case LTR390_RESOLUTION_17BIT: Serial.println(17); break;
    case LTR390_RESOLUTION_18BIT: Serial.println(18); break;
    case LTR390_RESOLUTION_19BIT: Serial.println(19); break;
    case LTR390_RESOLUTION_20BIT: Serial.println(20); break;
  }

  return true;
}


static float ltrGainValue() {
  switch (ltr.getGain()) {
    case LTR390_GAIN_1:  return 1.0f;
    case LTR390_GAIN_3:  return 3.0f;
    case LTR390_GAIN_6:  return 6.0f;
    case LTR390_GAIN_9:  return 9.0f;
    default:             return 18.0f;
  }
}

static float ltrIntTimeValue() {
  switch (ltr.getResolution()) {
    case LTR390_RESOLUTION_20BIT: return 4.0f;
    case LTR390_RESOLUTION_19BIT: return 2.0f;
    case LTR390_RESOLUTION_18BIT: return 1.0f;
    case LTR390_RESOLUTION_17BIT: return 0.5f;
    case LTR390_RESOLUTION_16BIT: return 0.25f;
    default:                      return 0.125f;
  }
}


static bool waitForLtr(uint32_t timeoutMs = 500) {
  uint32_t start = millis();
  while (!ltr.newDataAvailable()) {
    if (millis() - start > timeoutMs) return false;
    delay(5);
  }
  return true;
}


static uint32_t uvRaw = 0;     // kept so print_readings() can show it

// Pressure, temperature, humidity (BME)
void measure_bme() {
  if (!bmeOk) return;
  BME280::TempUnit tempUnit(BME280::TempUnit_Celsius);
  BME280::PresUnit presUnit(BME280::PresUnit_hPa);
  bme.read(pres, temp, hum, tempUnit, presUnit);
}

// Ambient light (lux) and UV index (LTR390)
void measure_light() {
  if (!ltrOk) return;
  // --- Ambient light (lux) ---
  ltr.setMode(LTR390_MODE_ALS);
  waitForLtr();
  ltr.readALS();
  if (waitForLtr()) {
    uint32_t alsRaw = ltr.readALS();
    lux = 0.6f * alsRaw / (ltrGainValue() * ltrIntTimeValue());
  }

  // --- UV ---
  ltr.setMode(LTR390_MODE_UVS);
  waitForLtr();
  ltr.readUVS();                 // discard stale reading
  if (waitForLtr()) {
    uvRaw = ltr.readUVS();
    uvi = uvRaw / ((ltrGainValue() / 18.0f) * (ltrIntTimeValue() / 4.0f) * 2300.0f);
  }
}

// CO2 (SCD41, single shot): the sample takes ~5 s, so trigger it first,
// do other measurements while it runs, then collect it with measure_co2_finish().
void measure_co2_start() {
  scd41.triggerSample();
}

void measure_co2_finish() {
  uint32_t t0 = millis();
  while (!scd41.hasSample() && millis() - t0 < 8000) delay(100);   // max 8 s
  if (scd41.getSample() == SCD41_SUCCESS) co2 = scd41.co2();
}

void measure_co2_shutdown() {
  scd41.shutdown();
}

// After a fresh start the SPS30 fan needs ~20 s in total
void wait_for_sps() {
  delay(15000);
}

// Stop the SPS30 fan/laser so it doesn't run during deep sleep
void measure_pm_shutdown() {
  sps30.stopMeasurement();
}

// Particulate matter (SPS30). Returns false if the sensor could not be read.
bool measure_pm() {
  uint16_t dataReadyFlag = 0;
  uint16_t mc1p0 = 0;
  uint16_t mc2p5 = 0;
  uint16_t mc10p0 = 0;
  uint16_t _ = 0; // throwaway
  sps_error = sps30.readDataReadyFlag(dataReadyFlag);
  if (sps_error != NO_ERROR) {
      Serial.print("Failed to read values from SPS30! Error trying to execute readDataReadyFlag(): ");
      errorToString(sps_error, sps_errorMessage, sizeof sps_errorMessage);
      Serial.println(sps_errorMessage);
      Serial.println("PM1.0, PM2.5 and PM10 readings might be missing.\n");
      return false;
  }
  Serial.print("sps30 dataReadyFlag: ");
  Serial.print(dataReadyFlag);
  Serial.println();
  sps_error = sps30.readMeasurementValuesUint16(mc1p0, mc2p5, _, mc10p0,
                                              _, _, _, _,
                                              _, _);
  if (sps_error != NO_ERROR) {
      Serial.print("Failed to read values from SPS30! Error trying to execute readMeasurementValuesUint16(): ");
      errorToString(sps_error, sps_errorMessage, sizeof sps_errorMessage);
      Serial.println(sps_errorMessage);
      Serial.println("PM1.0, PM2.5 and PM10 readings might be missing.\n");
      return false;
  }
  pm1 = mc1p0; pm25 = mc2p5; pm10 = mc10p0;   // keep them for the main file
  return true;
}

void print_readings() {
  Serial.print("Temp: ");
  Serial.print(temp);
  Serial.print("°C");
  Serial.print("\t\tHumidity: ");
  Serial.print(hum);
  Serial.print("% RH");
  Serial.print("\t\tPressure: ");
  Serial.print(pres);
  Serial.print("hPa");
  Serial.print("\t\tLux: ");
  Serial.print(lux);
  Serial.print("\t\tUV raw: ");
  Serial.print(uvRaw);
  Serial.print("\t\tUVI: ");
  Serial.println(uvi);

  Serial.print("CO2: ");
  Serial.print(co2);
  Serial.print("\t\tPM1.0: ");
  Serial.print(pm1);
  Serial.print("\t\tPM2.5: ");
  Serial.print(pm25);
  Serial.print("\t\tPM10.0: ");
  Serial.println(pm10);
}

// One single measurement of every value.
void measure() {
  measure_co2_start();           // CO2 needs ~5 s, so start it first
  measure_bme();
  measure_light();
  measure_co2_finish();
  // (no measure_co2_shutdown() here: in single-shot mode the sensor idles between
  //  samples, and shutting it down would break the next triggerSample())
  wait_for_sps();
  if (!measure_pm()) return;
  print_readings();
}
