# AGENTS.md

Context for AI coding assistants working in this repo. Keep it in sync with `docs/wiring.md` and `README.md`.

## Project
Hackathon line follower (Lviv, Dec 2026). Robot must: follow black matte electrical tape on white paper/cardboard, explore a line maze (T/+ junctions, dead ends = tape just ends, possible loops, exit = large black square, no walls), store the route, then re-run entry→exit as fast as possible. Firmware must be C++ and run on the ESP32. Auto-calibration at start is required. Optional: remote control and route visualization (Wi-Fi allowed for telemetry; logic stays on the MCU). Hardware may be modified but not replaced. Full rules and mentor clarifications: `docs/hackathon-rules.md`.

## Hardware (fixed)
- MCU: ESP32-WROOM-32 DevKit, 38 pins, CP2102, board "ESP32 Dev Module", Arduino core 3.x. **3.3 V logic, GPIO not 5 V tolerant.**
- Motor driver: L298N (HW-093), ENA/ENB jumpered high, inputs = bottom row of the jumper header INA–IND (take PWM). ~2 V drop. The white 5-pin "VCC A B C D" connector (silkscreen MOTOR/STEP) is a stepper-motor OUTPUT, wired to OUTA–OUTD: never connect it to the ESP32.
- Line sensor: 5-channel IR bar, digital push-pull outputs via 74HC14, powered from 3V3. No sensitivity trimmers.
- Motors: 2 × TT 3–6 V. Battery: 2 × 18650 in series (6.0–8.4 V).
- Built-in LED: GPIO2. Start button: IO0 (GPIO0, active LOW, readable after boot).

## Pin map (source of truth: docs/wiring.md)
```
SENSOR OUT1..OUT5 = GPIO 36, 39, 34, 35, 32   (input only, no internal pull-ups)
MOTOR  IN1, IN2   = GPIO 25, 26               (motor A, L298N INA/INB)
MOTOR  IN3, IN4   = GPIO 27, 13               (motor B, L298N INC/IND)
LED               = GPIO 2
BUTTON            = GPIO 0
```

## Hard rules
- Never put >3.3 V on any GPIO. Sensor stays on 3V3.
- Never use GPIO 6–11. Avoid 0, 2, 5, 12, 15 for external hardware (except reading IO0 button / driving LED on 2).
- GPIO 34–39 are input only.
- ESP32 power: USB **or** L298N +5, never both.
- Motor tests: short bursts (≤2 s), always end in stop. L298N drops ~2 V. Verified 6.12: both motors spin at PWM 150, 200, 255, forward and backward (lower values untested). Earlier "only hum" was caused by wrong wiring, not low PWM.
- Any pin or hardware change → update `docs/wiring.md`, `README.md` and this file together.

## Code conventions
- Arduino `.ino`; each sketch in a folder with the same name.
- Pins as `constexpr` at the top of the file. No magic numbers.
- Non-blocking loop (`millis()`), avoid long `delay()` in the main firmware.
- Serial at 115200 for debug.
- Persist route data in flash via `Preferences` (NVS) so it survives power-off.
- Comments in English; keep them short.
- Define all types (enum/struct) above the first function: Arduino IDE auto-inserts prototypes before the first function.

## Git workflow
- `main` = only code tested on the real hardware. No direct commits to main.
- One branch per step/feature (`chassis`, `pid`, `maze`, ...). Small commits are fine there.
- Merge to main via PR with squash-merge (1 clean commit per feature) after it works on the robot.
- Tags on milestones: `v0.1-electronics` (all parts tested separately), `v1.0-hackathon` (final).
- Commit as the repo owner only; no co-author trailers, no AI mentions in code, commits or PRs.
- Don't commit throwaway experiments; update docs together with code.

## Planned layout
- `firmware/`: split into `config.h` (pins, constants), `sensors.*`, `motors.*`, `pid.*`, `maze.*`.
- `tests/`: one small sketch per part (keep).
- `hardware/`: chassis models / STL (teammate).
- `tools/`: optional telemetry viewer (Wi-Fi).
- `.github/workflows/`: CI compile check of every sketch (arduino-cli, esp32 core).

## Status
- Done: board flashes (tests/blink); sensor on 3V3; sensor_test: 1 = white (IR reflected), 0 = black OR nothing below (lifted); physical side of OUT1 on the robot NOT yet known (decide after mounting; code currently assumes OUT1 = left).
- Note: sensor_test was done with fingers, not tape. All-0 = exit square / wide junction / lifted robot.
- Requirement: tape width is unknown → robot must auto-calibrate at start to any tape width (narrower or wider than sensor pitch). Sensor pitch: ~22.5 mm (centre to centre); typical tape 15–19 mm can fall between sensors.
- Motors wired: motor 1 green→OUTA, blue→OUTB; motor 2 white→OUTC, purple→OUTD. Unknown: which is left/right, which direction is forward.
- line_position v3 tested by hand: calibration on IO0 works (all-black samples excluded), BETWEEN SENSORS works, branches detected. Hand tests are imprecise (speed/height vary, occasional 2-group readings of unclear origin) → final tuning (GAP_MS, DECISION_MS, junction confirmation by driving forward) on the moving robot.
- L298N jumpers ENA–5V and 5V–ENB are fitted (both channels enabled).
- L298N switch S1: released (out) = ON, pressed in = OFF (verified via 5V LED).
- Plan: PD/PID steering on position error (-2..+2); filter only decisions, not steering.
- motor_test passed (6.12) after rewiring to INA–IND.
- Next: mount on chassis → decide left/right motor + forward direction → PID line following.
