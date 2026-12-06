// Motor check. Run only with wheels in the air.
// ESP32 on USB, motors on battery via L298N, GND shared, +5 wire NOT connected.
// Sequence (once): each motor forward at 150, 200, 255, then backward at 255. 1 s each.
// Press EN to run again.
constexpr int IN1 = 13, IN2 = 27;  // motor A (L298N A, B)
constexpr int IN3 = 26, IN4 = 25;  // motor B (L298N C, D)

void drive(int pinFwd, int pinBack, int speed) {
  // speed > 0: forward, < 0: backward, 0: stop
  analogWrite(pinFwd, speed > 0 ? speed : 0);
  analogWrite(pinBack, speed < 0 ? -speed : 0);
}

void stopAll() {
  drive(IN1, IN2, 0);
  drive(IN3, IN4, 0);
}

void step(const char* name, int pinFwd, int pinBack, int speed) {
  Serial.println(name);
  drive(pinFwd, pinBack, speed);
  delay(1000);
  stopAll();
  delay(500);
}

void setup() {
  Serial.begin(115200);
  for (int pin : {IN1, IN2, IN3, IN4}) pinMode(pin, OUTPUT);
  stopAll();
  delay(2000);  // time to step back

  // Ramp: find the lowest speed that actually turns each motor.
  for (int s : {150, 200, 255}) {
    Serial.print("speed "); Serial.println(s);
    step("  A forward", IN1, IN2, s);
  }
  step("A backward 255", IN1, IN2, -255);
  for (int s : {150, 200, 255}) {
    Serial.print("speed "); Serial.println(s);
    step("  B forward", IN3, IN4, s);
  }
  step("B backward 255", IN3, IN4, -255);
  Serial.println("done");
}

void loop() {}
