// reed_test: bench test for a 2-wire reed switch, no radio involved.
//
// Board:  Unexpected Maker TinyC6 (Adafruit 6561)
// Wiring: one reed lead to pin "2" (GPIO 2), the other to GND
//         (GND = square pad with a white bar, between BAT and 5V).
//         No resistor needed: the chip's internal pull-up is on.
//
// LED:    blue = switch closed, green = switch open
// Serial: 115200 baud. One line per open/close. Send r to reset the counts,
//         s to show the current state.

const uint8_t  REED_PIN  = 2;
const uint32_t SETTLE_US = 20000;  // quiet time before a change is accepted

// Written by the interrupt, read by loop().
volatile uint32_t edgeCount   = 0;
volatile uint32_t firstEdgeUs = 0;
volatile uint32_t lastEdgeUs  = 0;

bool     closedNow    = false;
uint32_t closeCount   = 0;
uint32_t openCount    = 0;
uint32_t blipCount    = 0;
uint32_t maxEdges     = 0;
uint32_t lastChangeMs = 0;

void IRAM_ATTR onEdge() {
  uint32_t now = micros();
  if (edgeCount == 0) firstEdgeUs = now;
  lastEdgeUs = now;
  edgeCount = edgeCount + 1;
}

bool readClosed() {
  return digitalRead(REED_PIN) == LOW;  // closed switch pulls the pin to GND
}

void showLed() {
  if (closedNow) rgbLedWrite(RGB_BUILTIN, 0, 0, 60);  // blue
  else           rgbLedWrite(RGB_BUILTIN, 0, 30, 0);  // green
}

void printState() {
  Serial.printf("State: %s | closes %lu, opens %lu, blips %lu, most edges in one change %lu\n",
                closedNow ? "CLOSED" : "OPEN",
                (unsigned long)closeCount, (unsigned long)openCount,
                (unsigned long)blipCount, (unsigned long)maxEdges);
}

void setup() {
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);  // never stall when no computer is listening

  pinMode(RGB_PWR, OUTPUT);
  digitalWrite(RGB_PWR, HIGH);  // the LED has its own power switch

  pinMode(REED_PIN, INPUT_PULLUP);
  delay(1500);  // let the pull-up settle and the USB serial port connect

  closedNow = readClosed();
  lastChangeMs = millis();
  showLed();
  attachInterrupt(digitalPinToInterrupt(REED_PIN), onEdge, CHANGE);

  Serial.println();
  Serial.println("Reed switch test on GPIO 2. Commands: r = reset counts, s = show state");
  printState();
}

void loop() {
  noInterrupts();
  uint32_t edges = edgeCount;
  uint32_t first = firstEdgeUs;
  uint32_t last  = lastEdgeUs;
  bool settled = edges > 0 && (micros() - last) >= SETTLE_US;
  if (settled) edgeCount = 0;
  interrupts();

  if (settled) {
    bool closed = readClosed();
    if (edges > maxEdges) maxEdges = edges;

    if (closed != closedNow) {
      uint32_t now = millis();
      closedNow = closed;
      if (closed) closeCount++; else openCount++;
      showLed();
      Serial.printf("%10.3f s  %-6s  edges %lu, bounce %lu us, was %s for %.2f s  (closes %lu, opens %lu)\n",
                    now / 1000.0, closed ? "CLOSED" : "OPEN",
                    (unsigned long)edges, (unsigned long)(last - first),
                    closed ? "open" : "closed", (now - lastChangeMs) / 1000.0,
                    (unsigned long)closeCount, (unsigned long)openCount);
      lastChangeMs = now;
    } else {
      // The pin moved but ended where it began: a very short pass, or noise.
      blipCount++;
      Serial.printf("%10.3f s  blip    edges %lu over %lu us, still %s\n",
                    millis() / 1000.0, (unsigned long)edges,
                    (unsigned long)(last - first), closedNow ? "CLOSED" : "OPEN");
    }
  }

  if (Serial.available()) {
    char c = Serial.read();
    if (c == 'r') {
      closeCount = openCount = blipCount = maxEdges = 0;
      Serial.println("Counts reset");
      printState();
    } else if (c == 's') {
      printState();
    }
  }

  delay(1);
}
