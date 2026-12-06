// Main firmware. Skeleton only; filled in step by step.
// Pin map: docs/wiring.md

constexpr int SENSOR_PINS[5] = {36, 39, 34, 35, 32};  // OUT1..OUT5
constexpr int IN1 = 13, IN2 = 27;                     // motor A (L298N A, B)
constexpr int IN3 = 26, IN4 = 25;                     // motor B (L298N C, D)
constexpr int LED = 2;
constexpr int BUTTON = 0;  // IO0, active LOW

void stopMotors() {
  for (int pin : {IN1, IN2, IN3, IN4}) analogWrite(pin, 0);
}

void setup() {
  Serial.begin(115200);
  for (int pin : SENSOR_PINS) pinMode(pin, INPUT);
  for (int pin : {IN1, IN2, IN3, IN4}) pinMode(pin, OUTPUT);
  pinMode(LED, OUTPUT);
  pinMode(BUTTON, INPUT_PULLUP);
  stopMotors();

  // Wait for start button
  Serial.println("Press IO0 to start");
  while (digitalRead(BUTTON) == HIGH) delay(10);
  digitalWrite(LED, HIGH);
}

void loop() {
  // TODO: calibration, line following, maze exploration, route replay
}
