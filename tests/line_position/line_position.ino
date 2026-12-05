// Step 2: line position logic without motors.
// Move the sensor over the tape by hand and watch Serial (115200).
// Sensor: 1 = IR reflected (white), 0 = black or nothing below. OUT1 assumed left (not verified; flip WEIGHTS if mounted the other way).
constexpr int SENSOR_PINS[5] = {36, 39, 34, 35, 32};  // OUT1..OUT5
constexpr int WEIGHTS[5] = {-2, -1, 0, 1, 2};         // left negative
constexpr int ON_LINE = 0;  // black gives 0

int lastSide = 0;  // -1 left, 0 center, 1 right; used when line is between sensors

void setup() {
  Serial.begin(115200);
  for (int pin : SENSOR_PINS) pinMode(pin, INPUT);
}

void loop() {
  int s[5], count = 0, sum = 0;
  for (int i = 0; i < 5; i++) {
    s[i] = digitalRead(SENSOR_PINS[i]) == ON_LINE;
    count += s[i];
    sum += s[i] * WEIGHTS[i];
    Serial.print(s[i]);
  }
  Serial.print("  ");

  if (count == 0) {
    // All white: off the line, or narrow tape between two sensors.
    if (lastSide < 0) Serial.println("NO LINE (last seen LEFT)");
    else if (lastSide > 0) Serial.println("NO LINE (last seen RIGHT)");
    else Serial.println("NO LINE");
  } else if (count >= 3 && s[0] && s[4]) {
    Serial.println(count == 5 ? "ALL BLACK: exit square, wide junction, or lifted" : "JUNCTION: T / CROSS");
  } else if (count >= 3 && s[0]) {
    Serial.println("JUNCTION: LEFT BRANCH");
  } else if (count >= 3 && s[4]) {
    Serial.println("JUNCTION: RIGHT BRANCH");
  } else {
    float pos = (float)sum / count;  // -2 (far left) .. +2 (far right)
    lastSide = pos < 0 ? -1 : (pos > 0 ? 1 : 0);
    Serial.print("pos=");
    Serial.print(pos);
    if (pos < -0.5) Serial.println("  -> turn LEFT");
    else if (pos > 0.5) Serial.println("  -> turn RIGHT");
    else Serial.println("  -> STRAIGHT");
  }
  delay(100);
}
