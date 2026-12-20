#include <Wire.h>
#include <SoftwareSerial.h>
#include <ModbusRTUSlave.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>

// === Pin Definitions ===
const int LIMIT_SW_PIN = 4;    // Limit switch to GND (INPUT_PULLUP)
const int RELAY_PIN    = 7;    // Pump relay control pin
const int LIDAR_RX_PIN = 2;    // TF-Luna TX (confirmed working!)
const int LIDAR_TX_PIN = 3;    // TF-Luna RX

// true = "High" trigger jumper, false = "Low" trigger jumper
const bool RELAY_ACTIVE_HIGH = true;

// === Modbus RTU Setup ===
const uint8_t SLAVE_ID = 1;
const unsigned long BAUDRATE = 9600;
ModbusRTUSlave modbus(Serial);

// [0] Limit Switch | [1] LiDAR (cm) | [2-4] Accel X,Y,Z (x100) | [5] Pump Cmd
uint16_t holdingRegisters[6] = {0, 0, 0, 0, 0, 0};

// === Sensor Objects ===
SoftwareSerial lidarSerial(LIDAR_RX_PIN, LIDAR_TX_PIN);
Adafruit_MPU6050 mpu;
bool mpuReady = false;
uint16_t lastLidarCm = 0;

void readTFLuna() {
  while (lidarSerial.available() >= 9) {
    if (lidarSerial.read() == 0x59 && lidarSerial.peek() == 0x59) {
      lidarSerial.read();
      uint8_t buf[7];
      for (int i = 0; i < 7; i++) {
        buf[i] = lidarSerial.read();
      }
      uint8_t checksum = 0x59 + 0x59;
      for (int i = 0; i < 6; i++) {
        checksum += buf[i];
      }
      if (checksum == buf[6]) {
        lastLidarCm = buf[0] | (buf[1] << 8);
      }
    }
  }
}

void setPump(bool turnOn) {
  digitalWrite(RELAY_PIN, (RELAY_ACTIVE_HIGH ? turnOn : !turnOn) ? HIGH : LOW);
}

void setup() {
  pinMode(LIMIT_SW_PIN, INPUT_PULLUP);
  pinMode(RELAY_PIN, OUTPUT);
  setPump(false);

  // Confirmed working baud rate
  lidarSerial.begin(115200);

  if (mpu.begin()) {
    mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
    mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
    mpuReady = true;
  }

  Serial.begin(BAUDRATE);
  modbus.configureHoldingRegisters(holdingRegisters, 6);
  modbus.begin(SLAVE_ID, BAUDRATE);
}

void loop() {
  bool limitTriggered = (digitalRead(LIMIT_SW_PIN) == LOW);
  holdingRegisters[0] = limitTriggered ? 1 : 0;

  readTFLuna();
  holdingRegisters[1] = lastLidarCm;

  if (mpuReady) {
    sensors_event_t a, g, temp;
    mpu.getEvent(&a, &g, &temp);
    holdingRegisters[2] = (uint16_t)(int16_t)(a.acceleration.x * 100.0);
    holdingRegisters[3] = (uint16_t)(int16_t)(a.acceleration.y * 100.0);
    holdingRegisters[4] = (uint16_t)(int16_t)(a.acceleration.z * 100.0);
  }

  modbus.poll();

  if (limitTriggered) {
    holdingRegisters[5] = 0;
    setPump(false);
  } else {
    setPump(holdingRegisters[5] == 1);
  }
}