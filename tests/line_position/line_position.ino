// Step 2 (v2): line position without motors.
// Calibration at start, black groups, gap tolerance, filtered decisions.
// Move the sensor by hand; Serial Monitor 115200. Press IO0 to (re)calibrate.
//
// Raw sensor: 1 = white (IR reflected), 0 = black. Below, black = 1.
// OUT1 assumed left (not verified; flip WEIGHT order if mounted the other way).

constexpr int SENSOR_PINS[5] = {36, 39, 34, 35, 32};  // OUT1..OUT5
constexpr int BLACK_RAW = 0;
constexpr int LED = 2;
constexpr int BUTTON = 0;  // IO0, active LOW

constexpr uint32_t READ_US = 1000;     // read sensors every 1 ms (1 kHz)
constexpr uint32_t PRINT_MS = 100;     // print status every 100 ms
constexpr uint32_t CALIB_MS = 5000;    // calibration sweep duration
constexpr uint32_t GAP_MS = 300;       // max time "line between sensors" (hand test value)
constexpr uint32_t DECISION_MS = 10;   // a decision must hold this long (~5 mm at 0.5 m/s)

// Types first: Arduino IDE auto-inserts function prototypes before the first function,
// so every type used in a function signature must be defined above it.

enum State { LINE, BETWEEN, LOST, LEFT_BRANCH, RIGHT_BRANCH, WIDE, ALL_BLACK, FORK };
const char* STATE_NAMES[] = {
  "LINE", "BETWEEN SENSORS", "LOST / DEAD END", "LEFT BRANCH",
  "RIGHT BRANCH", "WIDE (junction?)", "ALL BLACK (exit / T / cross)", "FORK (2 lines)"
};

// ---------- reading ----------

struct Reading {
  uint8_t bits;     // bit i = sensor OUTi+1 sees black
  int groups;       // number of separate black groups
  int width;        // width of the widest group (sensors)
  float center;     // centre of the widest group: -2 (left) .. +2 (right)
  bool leftEdge;    // widest group touches OUT1
  bool rightEdge;   // widest group touches OUT5
};

Reading readSensors() {
  Reading r{0, 0, 0, 0.0f, false, false};
  for (int i = 0; i < 5; i++)
    if (digitalRead(SENSOR_PINS[i]) == BLACK_RAW) r.bits |= 1 << i;

  int i = 0;
  while (i < 5) {
    if (!((r.bits >> i) & 1)) { i++; continue; }
    int start = i;
    while (i < 5 && ((r.bits >> i) & 1)) i++;
    int w = i - start;
    r.groups++;
    if (w > r.width) {
      r.width = w;
      r.center = (start + i - 1) / 2.0f - 2.0f;
      r.leftEdge = (start == 0);
      r.rightEdge = (i - 1 == 4);
    }
  }
  return r;
}

void printBits(uint8_t bits) {
  for (int i = 0; i < 5; i++) Serial.print((bits >> i) & 1);
}

// ---------- calibration ----------

int normalMax = 2;      // widest group that still counts as a normal line (default until calibrated)
bool gapsSeen = false;  // can the line fit between two sensors?

void calibrate() {
  uint32_t widthCount[6] = {0, 0, 0, 0, 0, 0};
  uint32_t total = 0, gapEvents = 0, allBlack = 0, samples = 0;
  bool prevBlack = false;
  float prevCenter = 0;

  Serial.println();
  Serial.println("CALIBRATION: sweep the sensor across a plain line (no junctions) for 5 s");
  digitalWrite(LED, HIGH);

  uint32_t start = millis();
  uint32_t last = micros();
  while (millis() - start < CALIB_MS) {
    if (micros() - last < READ_US) continue;
    last += READ_US;

    Reading r = readSensors();
    samples++;
    if (r.width == 5) allBlack++;  // lifted or over a black area: not a line sample
    else if (r.groups == 1) { widthCount[r.width]++; total++; }
    // Black disappeared while it was in the middle of the bar -> it slipped between sensors.
    if (r.groups == 0 && prevBlack && fabsf(prevCenter) < 2.0f) gapEvents++;
    prevBlack = r.groups > 0;
    if (prevBlack) prevCenter = r.center;
  }
  digitalWrite(LED, LOW);

  bool ok = true;
  if (allBlack * 2 > samples) {
    Serial.println("  WARNING: mostly ALL BLACK. Sensor too high (>1 cm) or over a black area.");
    ok = false;
  }
  if (total < samples / 5) {
    Serial.println("  WARNING: too few line readings. Sweep across the line, ~5 mm high.");
    ok = false;
  }
  if (ok) {
    // Normal = any width (1..4) seen in at least 10 % of line readings.
    normalMax = 1;
    for (int w = 1; w <= 4; w++)
      if (widthCount[w] * 10 >= total) normalMax = w;
  } else {
    Serial.println("  Calibration NOT applied. Press IO0 to retry.");
  }
  gapsSeen = gapEvents > 0;

  Serial.print("  width histogram (1..5): ");
  for (int w = 1; w <= 5; w++) { Serial.print(widthCount[w]); Serial.print(' '); }
  Serial.println();
  Serial.print("  all-black readings: ");
  Serial.print(allBlack);
  Serial.print(" of ");
  Serial.println(samples);
  Serial.print("  normal line width: up to ");
  Serial.print(normalMax);
  Serial.println(" sensor(s)");
  Serial.print("  line can fall between sensors: ");
  Serial.print(gapsSeen ? "YES" : "NO");
  Serial.print(" (");
  Serial.print(gapEvents);
  Serial.println(" times)");
  Serial.println();
}

// ---------- classification ----------

uint32_t lastBlackMs = 0;
bool lastInMiddle = false;  // last black group was not only at an edge
float position = 0;         // steering error, kept when line is not visible

State classify(const Reading& r, uint32_t now) {
  if (r.groups == 0) {
    // Line was in the middle a moment ago -> it is between two sensors, not lost.
    if (lastInMiddle && now - lastBlackMs < GAP_MS) return BETWEEN;
    return LOST;
  }
  if (r.groups >= 2) return FORK;
  if (r.width == 5) return ALL_BLACK;
  if (r.width > normalMax) {
    if (r.leftEdge) return LEFT_BRANCH;
    if (r.rightEdge) return RIGHT_BRANCH;
    return WIDE;
  }
  return LINE;
}

// Filter: a new state is accepted only after it holds for DECISION_MS.
State stable = LOST, pending = LOST;
uint32_t pendingSince = 0;

void filterState(State s, uint32_t now) {
  if (s != pending) { pending = s; pendingSince = now; }
  if (pending != stable && now - pendingSince >= DECISION_MS) {
    stable = pending;
    Serial.print(">> ");
    Serial.println(STATE_NAMES[stable]);
  }
}

// ---------- main ----------

Reading lastReading{0, 0, 0, 0.0f, false, false};
uint32_t lastReadUs = 0, lastPrintMs = 0;

void setup() {
  Serial.begin(115200);
  for (int pin : SENSOR_PINS) pinMode(pin, INPUT);
  pinMode(LED, OUTPUT);
  pinMode(BUTTON, INPUT_PULLUP);
  delay(500);
  Serial.println();
  Serial.println("Hold the sensor ~5 mm above the line, then press IO0 to calibrate.");
  while (digitalRead(BUTTON) == HIGH) delay(10);
  calibrate();
  lastReadUs = micros();
}

void loop() {
  if (digitalRead(BUTTON) == LOW) {  // recalibrate any time
    calibrate();
    while (digitalRead(BUTTON) == LOW) delay(10);
    lastReadUs = micros();
  }

  uint32_t nowUs = micros();
  if (nowUs - lastReadUs >= READ_US) {
    lastReadUs += READ_US;
    uint32_t now = millis();

    Reading r = readSensors();
    State s = classify(r, now);

    // Steering uses the raw position, no filter (fast reaction).
    if (r.groups > 0) {
      position = r.center;
      lastBlackMs = now;
      lastInMiddle = fabsf(r.center) < 2.0f;
    }
    filterState(s, now);
    lastReading = r;
  }

  uint32_t now = millis();
  if (now - lastPrintMs >= PRINT_MS) {
    lastPrintMs = now;
    printBits(lastReading.bits);
    Serial.print("  pos=");
    Serial.print(position, 1);
    Serial.print("  groups=");
    Serial.print(lastReading.groups);
    Serial.print(" w=");
    Serial.print(lastReading.width);
    Serial.print("  ");
    Serial.println(STATE_NAMES[stable]);
  }
}
