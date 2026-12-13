#include <SoftwareSerial.h>
#include "HUSKYLENS.h"

HUSKYLENS huskylens;
SoftwareSerial mySerial(4, 5); // RX, TX

void setup() {
  Serial.begin(9600);
  mySerial.begin(9600);

  while (!huskylens.begin(mySerial)) {
    Serial.println("HuskyLens not connected!");
    delay(1000);
  }

  Serial.println("HuskyLens Ready.");
}

void loop() {
  if (!huskylens.request()) {
    Serial.println("Request failed");
    return;
  }

  if (huskylens.available()) {
    HUSKYLENSResult result = huskylens.read();
    Serial.print("Detected Color ID: ");
    Serial.print(result.ID);
    Serial.print(" at (X: ");
    Serial.print(result.xCenter);
    Serial.print(", Y: ");
    Serial.println(result.yCenter);

    // Add actions based on detected color ID
    if (result.ID == 1) {
      // Color 1 detected
    } else if (result.ID == 2) {
      // Color 2 detected
    } else if (result.ID == 3) {
      // Color 3 detected
    }
  }
  delay (1000);
}
