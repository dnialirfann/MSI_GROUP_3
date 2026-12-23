#define SENSOR_PIN A0
#define POT_PIN A1
#define ACTUATOR_PIN 9
#define NUM_SAMPLES 3
#define TEMP_THRESHOLD 30.0   // Celsius

float samples[NUM_SAMPLES];
int idx = 0;

float readTemp() {
  return analogRead(SENSOR_PIN) * (5.0 / 1023.0) * 100.0;  // LM35
}

void setup() {
  Serial.begin(9600);
  pinMode(ACTUATOR_PIN, OUTPUT);
  for (int i = 0; i < NUM_SAMPLES; i++) samples[i] = readTemp();
}

void loop() {
  // Simulated noise, amplitude set by the potentiometer
  float noiseLevel = analogRead(POT_PIN) / 1023.0 * 5.0;      // 0 to 5 °C
  float noise = random(-100, 101) / 100.0 * noiseLevel;
  float temperature = readTemp() + noise;

  // Moving average filter
  samples[idx] = temperature;
  idx = (idx + 1) % NUM_SAMPLES;

  float sum = 0;
  for (int i = 0; i < NUM_SAMPLES; i++) sum += samples[i];
  float filtered = sum / NUM_SAMPLES;

  Serial.print("Raw:");
  Serial.print(temperature);
  Serial.print(",Filtered:");
  Serial.println(filtered);

  // Actuator control
  digitalWrite(ACTUATOR_PIN, filtered > TEMP_THRESHOLD ? LOW : HIGH);
  delay(200);
}