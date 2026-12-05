// Board check: blinks the built-in LED and prints to Serial.
constexpr int LED = 2;

void setup() {
  pinMode(LED, OUTPUT);
  Serial.begin(115200);
}

void loop() {
  digitalWrite(LED, HIGH);
  Serial.println("ON");
  delay(500);
  digitalWrite(LED, LOW);
  Serial.println("OFF");
  delay(500);
}
