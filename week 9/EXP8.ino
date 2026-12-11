// MCTA3203 Week 8: Bluetooth temperature monitoring + fan control
// Works on Arduino UNO + HC-05, or on an ESP32 (built-in Bluetooth Classic)
// Libraries: "DHT sensor library" (Adafruit) + "Adafruit Unified Sensor"

#include "DHT.h"

#define DHTPIN  4          // DHT11 data pin
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

#if defined(ESP32)
  #include "BluetoothSerial.h"
  BluetoothSerial bluetooth;       // ESP32 has Bluetooth built in, no HC-05 needed
  const int FAN_PIN = 2;           // onboard LED on most ESP32 dev boards
#else
  #include <SoftwareSerial.h>
  SoftwareSerial bluetooth(2, 3);  // RX, TX  (HC-05 TX -> D2, HC-05 RX <- D3 via divider)
  const int FAN_PIN = 7;           // LED + 220 ohm resistor simulating the fan
#endif

const unsigned long INTERVAL = 2000;  // read sensor every 2 s
unsigned long lastRead = 0;
String cmdBuffer = "";
bool fanOn = false;

void setup() {
  Serial.begin(9600);                 // USB debug
#if defined(ESP32)
  bluetooth.begin("ESP32_TempMonitor");  // Bluetooth name you will pair with
#else
  bluetooth.begin(9600);              // HC-05 default data-mode baud rate
#endif
  dht.begin();
  pinMode(FAN_PIN, OUTPUT);
  digitalWrite(FAN_PIN, LOW);
  Serial.println("DHT22 + Bluetooth Monitoring Ready");
}

void handleCommand(String cmd) {
  cmd.trim();
  cmd.toUpperCase();

  if (cmd == "FAN ON") {
    fanOn = true;
  } else if (cmd == "FAN OFF") {
    fanOn = false;
  } else {
    bluetooth.print("# Unknown command: ");
    bluetooth.println(cmd);
    return;
  }

  digitalWrite(FAN_PIN, fanOn ? HIGH : LOW);
  bluetooth.println(fanOn ? "# FAN is ON" : "# FAN is OFF");   // '#' = status message
  Serial.println(fanOn ? "Command: FAN ON" : "Command: FAN OFF");
}

void loop() {
  // 1) Check for incoming commands on every loop (non-blocking)
  while (bluetooth.available()) {
    char c = bluetooth.read();
    if (c == '\n' || c == '\r') {
      if (cmdBuffer.length() > 0) handleCommand(cmdBuffer);
      cmdBuffer = "";
    } else {
      cmdBuffer += c;
    }
  }

  // 2) Read and send temperature every 2 s (millis instead of delay,
  //    so commands are answered immediately)
  if (millis() - lastRead >= INTERVAL) {
    lastRead = millis();
    float temp = dht.readTemperature();   // deg C
    float hum  = dht.readHumidity();

    if (!isnan(temp) && !isnan(hum)) {
      bluetooth.println(temp, 1);         // numeric only -> easy to parse in Python

      Serial.print("Temp: ");   Serial.print(temp, 1);
      Serial.print(" C | Hum: "); Serial.print(hum, 1);
      Serial.print(" % | Fan: "); Serial.println(fanOn ? "ON" : "OFF");
    } else {
      Serial.println("Failed to read from DHT22 sensor!");
    }
  }
}
