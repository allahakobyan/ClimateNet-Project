#include "includes.h"
#include "measure.h"

#define SERIAL_BAUD 115200

void asdasdassetup() {
  // put your setup code here, to run once:
  Serial.begin(115200);

  while(!Serial) {} // Wait
  Wire.begin(); // default pins for SDA and SCL

  setup_measurement();
}

void asdasdasdasloop() {
  // put your main code here, to run repeatedly:
  measure();
  delay(5000);
}
