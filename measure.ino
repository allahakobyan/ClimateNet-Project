#include "includes.h"
#include "measure.h"

// macro definitions
// make sure that we use the proper definition of NO_ERROR
#ifdef NO_ERROR
#undef NO_ERROR
#endif
#define NO_ERROR 0

BME280I2C bme;    // Default : forced mode, standby time = 1000 ms
                  // Oversampling = pressure x1, temperature x1, humidity x1, filter off,

SensirionI2cSps30 sps30;
Adafruit_LTR390 ltr = Adafruit_LTR390();
SCD41 scd41;

static char sps_errorMessage[64];
static int16_t sps_error;

// NEW: the results are global now, so the main file can send them
float temp = NAN, hum = NAN, pres = NAN;
float lux = NAN, uvi = NAN, co2 = NAN;
float pm1 = NAN, pm25 = NAN, pm10 = NAN;

void setup_measurement() {
  while(!bme.begin()) {
    Serial.println("Could not find BME280 sensor!");
    delay(1000);
  }

  switch(bme.chipModel()) {
     case BME280::ChipModel_BME280:
       Serial.println("Found BME280 sensor! Success.");
       break;
     case BME280::ChipModel_BMP280:
       Serial.println("Found BMP280 sensor! No Humidity available.");
       break;
     default:
       Serial.println("Found UNKNOWN sensor! Error!");
  }

  setup_ltr390();

  sps30.begin(Wire, SPS30_I2C_ADDR_69);
  sps30.stopMeasurement();
  sps30.startMeasurement(SPS30_OUTPUT_FORMAT_OUTPUT_FORMAT_UINT16);

  // NEW: SCD41 in single-shot mode (one reading, then it can sleep)
  scd41.init(-1, -1);                        // uses Wire, already started
  scd41.start(SCD41_MODE_SINGLE_SHOT);
}

void setup_ltr390() {
  if ( ! ltr.begin() ) {
    Serial.println("Couldn't find LTR sensor!");
    while (1) delay(10);
  }
  Serial.println("Found LTR sensor!");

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

  ltr.setThresholds(100, 1000);
  ltr.configInterrupt(true, LTR390_MODE_UVS);
}

// gain as a plain number
static float ltrGainValue() {
  switch (ltr.getGain()) {
    case LTR390_GAIN_1:  return 1.0f;
    case LTR390_GAIN_3:  return 3.0f;
    case LTR390_GAIN_6:  return 6.0f;
    case LTR390_GAIN_9:  return 9.0f;
    default:             return 18.0f;
  }
}

// integration time in units of 100 ms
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

// Wait for the LTR390 to finish a conversion. Returns false on timeout.
static bool waitForLtr(uint32_t timeoutMs = 500) {
  uint32_t start = millis();
  while (!ltr.newDataAvailable()) {
    if (millis() - start > timeoutMs) return false;
    delay(5);
  }
  return true;
}

void measure() {
  uint32_t uvRaw = 0;

  BME280::TempUnit tempUnit(BME280::TempUnit_Celsius);
  BME280::PresUnit presUnit(BME280::PresUnit_hPa);   // CHANGED: hPa (Pa gave 89763, the server expects 897)

  // NEW: start the CO2 reading now, it needs ~5 s
  scd41.triggerSample();

  // Pressure, temperature, humidity (BME)
  bme.read(pres, temp, hum, tempUnit, presUnit);

  // --- Ambient light (lux) ---
  ltr.setMode(LTR390_MODE_ALS);
  waitForLtr();
  ltr.readALS();                 // throw away the first reading after a mode switch
// ALS
if (waitForLtr()) {
  uint32_t alsRaw = ltr.readALS();
  lux = 0.6f * alsRaw / (ltrGainValue() * ltrIntTimeValue());
}

  // --- UV ---
  ltr.setMode(LTR390_MODE_UVS);
  waitForLtr();
  ltr.readUVS();                 // discard stale reading

// UV
if (waitForLtr()) {
  uvRaw = ltr.readUVS();
  uvi = uvRaw / ((ltrGainValue() / 18.0f) * (ltrIntTimeValue() / 4.0f) * 2300.0f);
}

  // NEW: CO2, wait until the sample is ready (max 8 s)
  uint32_t t0 = millis();
  while (!scd41.hasSample() && millis() - t0 < 8000) delay(100);
  if (scd41.getSample() == SCD41_SUCCESS) co2 = scd41.co2();
  scd41.shutdown();

  // particulate matter
  uint16_t dataReadyFlag = 0;
  uint16_t mc1p0 = 0;
  uint16_t mc2p5 = 0;
  uint16_t mc10p0 = 0;
  uint16_t _ = 0; // throwaway
  delay(15000);                  // CHANGED: after a fresh start the SPS30 fan needs ~20 s in total (was 1000)
  sps_error = sps30.readDataReadyFlag(dataReadyFlag);
  if (sps_error != NO_ERROR) {
      Serial.print("Failed to read values from SPS30! Error trying to execute readDataReadyFlag(): ");
      errorToString(sps_error, sps_errorMessage, sizeof sps_errorMessage);
      Serial.println(sps_errorMessage);
      return;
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
      return;
  }
  pm1 = mc1p0; pm25 = mc2p5; pm10 = mc10p0;   // NEW: keep them for the main file

  Serial.print("Temp: ");
  Serial.print(temp);
  Serial.print("°"+ String(tempUnit == BME280::TempUnit_Celsius ? 'C' :'F'));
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
  Serial.print(mc1p0);
  Serial.print("\t\tPM2.5: ");
  Serial.print(mc2p5);
  Serial.print("\t\tPM10.0: ");
  Serial.println(mc10p0);
}
