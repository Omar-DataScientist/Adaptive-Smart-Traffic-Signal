#include <TM1637Display.h>

// ---------------- Displays ----------------
TM1637Display displayS(2, 3);   // South
TM1637Display displayE(8, 9);   // East

// ---------------- LEDs ----------------
#define E_RED    4
#define E_YELLOW 5
#define E_GREEN  6
#define S_RED    11
#define S_YELLOW 12
#define S_GREEN  13

// ---------------- IR Sensors ----------------
// Most IR modules output LOW when an object is detected.
#define E_IR A0
#define S_IR A1

// ---------------- Timings (seconds) ----------------
const uint8_t normalGreen = 15;
const uint8_t maxGreen    = 20;
const uint8_t yellowTime  = 3;
const uint8_t allRedTime  = 1;   // safety gap between phases

// ---------------- Signal state machine ----------------
enum Phase { PHASE_GREEN, PHASE_YELLOW, PHASE_RED_GAP };
enum Dir   { DIR_EAST, DIR_SOUTH };

struct SignalState {
  Dir     activeDir;
  Phase   phase;
  uint8_t remaining;     // seconds left in current phase
  bool    running;
} sig = { DIR_EAST, PHASE_GREEN, normalGreen, false };

unsigned long lastTick = 0;

// ---------------- Setup ----------------
void setup() {
  Serial.begin(9600);

  displayS.setBrightness(7);
  displayE.setBrightness(7);

  pinMode(E_RED, OUTPUT);    pinMode(E_YELLOW, OUTPUT);    pinMode(E_GREEN, OUTPUT);
  pinMode(S_RED, OUTPUT);    pinMode(S_YELLOW, OUTPUT);    pinMode(S_GREEN, OUTPUT);
  pinMode(E_IR, INPUT);      pinMode(S_IR, INPUT);

  allRed();
}

// ---------------- Loop (non-blocking) ----------------
void loop() {
  // 1. Read serial command
  if (Serial.available() > 0) {
    String data = Serial.readStringUntil('\n');
    data.trim();
    if (data.length() > 0) {
      handleCommand(data);
    }
  }

  // 2. Tick the state machine every 1s
  unsigned long now = millis();
  if (sig.running && (now - lastTick >= 1000UL)) {
    lastTick += 1000UL;
    tickSignal();
  }
}

// ---------------- Serial command parser ----------------
// Format: N,E,S,W  e.g. "0,1,1,0"
void handleCommand(const String &data) {
  int vals[4] = {0, 0, 0, 0};
  int idx = 0, start = 0;

  for (int i = 0; i <= (int)data.length(); i++) {
    if (i == (int)data.length() || data[i] == ',') {
      if (idx < 4) {
        vals[idx] = data.substring(start, i).toInt();
      }
      idx++;
      start = i + 1;
    }
  }

  bool N = vals[0], E = vals[1], S = vals[2], W = vals[3];
  (void)N; (void)W;  // only E & S hardware present

  // Determine requested direction
  Dir requested = DIR_EAST;
  bool haveRequest = false;

  if (E && !S)      { requested = DIR_EAST;  haveRequest = true; }
  else if (S && !E) { requested = DIR_SOUTH; haveRequest = true; }
  else if (E && S)  { requested = (sig.activeDir == DIR_EAST) ? DIR_SOUTH : DIR_EAST;
                      haveRequest = true; }   // fair round-robin

  if (!haveRequest) {
    // No vehicles → idle all-red
    sig.running = false;
    allRed();
    return;
  }

  // Compute green duration using LIVE IR read
  uint8_t greenDur = normalGreen;
  if (requested == DIR_EAST && digitalRead(E_IR) == LOW) greenDur += 5;
  if (requested == DIR_SOUTH && digitalRead(S_IR) == LOW) greenDur += 5;
  if (greenDur > maxGreen) greenDur = maxGreen;

  // Restart cycle
  sig.activeDir = requested;
  sig.phase     = PHASE_GREEN;
  sig.remaining = greenDur;
  sig.running   = true;
  lastTick      = millis();

  applyPhaseOutputs();
}

// ---------------- State machine tick ----------------
void tickSignal() {
  if (sig.remaining > 0) {
    sig.remaining--;
  } else {
    // Move to next phase
    switch (sig.phase) {
      case PHASE_GREEN:
        sig.phase = PHASE_YELLOW;
        sig.remaining = yellowTime;
        break;
      case PHASE_YELLOW:
        sig.phase = PHASE_RED_GAP;
        sig.remaining = allRedTime;
        break;
      case PHASE_RED_GAP:
        // Switch direction after safety gap
        sig.activeDir = (sig.activeDir == DIR_EAST) ? DIR_SOUTH : DIR_EAST;
        sig.phase     = PHASE_GREEN;
        // Recompute green duration for new direction using live IR
        uint8_t g = normalGreen;
        if (sig.activeDir == DIR_EAST  && digitalRead(E_IR) == LOW) g += 5;
        if (sig.activeDir == DIR_SOUTH && digitalRead(S_IR) == LOW) g += 5;
        if (g > maxGreen) g = maxGreen;
        sig.remaining = g;
        break;
    }
  }

  applyPhaseOutputs();

  // If idle (both IR no demand) — keep running; caller can stop via new command
}

// ---------------- Output driver ----------------
void applyPhaseOutputs() {
  if (!sig.running) { allRed(); return; }

  if (sig.activeDir == DIR_EAST) {
    setSignal(E_RED, E_YELLOW, E_GREEN, displayE, sig.phase, sig.remaining);
    // South stays red
    setRedOnly(S_RED, S_YELLOW, S_GREEN, displayS, sig.remaining);
  } else {
    setSignal(S_RED, S_YELLOW, S_GREEN, displayS, sig.phase, sig.remaining);
    setRedOnly(E_RED, E_YELLOW, E_GREEN, displayE, sig.remaining);
  }
}

void setSignal(int red, int yellow, int green,
               TM1637Display &disp, Phase ph, uint8_t rem) {
  switch (ph) {
    case PHASE_GREEN:
      digitalWrite(red, LOW); digitalWrite(yellow, LOW); digitalWrite(green, HIGH);
      break;
    case PHASE_YELLOW:
      digitalWrite(red, LOW); digitalWrite(yellow, HIGH); digitalWrite(green, LOW);
      break;
    case PHASE_RED_GAP:
    default:
      digitalWrite(red, HIGH); digitalWrite(yellow, LOW); digitalWrite(green, LOW);
      break;
  }
  disp.showNumberDec(rem);
}

void setRedOnly(int red, int yellow, int green,
                TM1637Display &disp, uint8_t rem) {
  digitalWrite(red, HIGH);
  digitalWrite(yellow, LOW);
  digitalWrite(green, LOW);
  disp.showNumberDec(rem);
}

void allRed() {
  digitalWrite(E_RED, HIGH); digitalWrite(E_YELLOW, LOW); digitalWrite(E_GREEN, LOW);
  digitalWrite(S_RED, HIGH); digitalWrite(S_YELLOW, LOW); digitalWrite(S_GREEN, LOW);
  displayE.showNumberDec(0);
  displayS.showNumberDec(0);
}