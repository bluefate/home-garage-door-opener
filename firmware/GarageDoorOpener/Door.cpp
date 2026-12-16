#include "Door.h"
#include "Config.h"

// ---------- Reed switches (wired pin to GND, internal pull-up) ----------

struct Sensor {
  uint8_t pin;
  bool made;           // debounced: true when the magnet is at the switch
  bool lastRaw;
  unsigned long changedAt;
};

static Sensor closedSensor = { PIN_SENSOR_CLOSED, false, false, 0 };
static Sensor openSensor = { PIN_SENSOR_OPEN, false, false, 0 };

static bool readRaw(const Sensor &s) { return digitalRead(s.pin) == LOW; }

static void sensorSetup(Sensor &s) {
  pinMode(s.pin, INPUT_PULLUP);
  s.made = s.lastRaw = readRaw(s);
  s.changedAt = millis();
}

// Returns true when the debounced value changed.
static bool sensorUpdate(Sensor &s) {
  bool raw = readRaw(s);
  if (raw != s.lastRaw) {
    s.lastRaw = raw;
    s.changedAt = millis();
  }
  if (raw != s.made && millis() - s.changedAt >= DEBOUNCE_MS) {
    s.made = raw;
    return true;
  }
  return false;
}

// ---------- Relay: a non-blocking button press ----------

static bool relayOn = false;
static unsigned long relayOnAt = 0;

void doorPressButton() {
  if (relayOn) return;
  digitalWrite(PIN_RELAY, HIGH);
  relayOn = true;
  relayOnAt = millis();
  Serial.println("[Relay] Button pressed");
}

static void relayLoop() {
  if (relayOn && millis() - relayOnAt >= PRESS_MS) {
    digitalWrite(PIN_RELAY, LOW);
    relayOn = false;
  }
}

// ---------- Door state ----------

static DoorState state = DOOR_STOPPED;
static bool lastTargetOpen = false;
static bool waitingToLeave = false;  // pressed, door hasn't left its sensor yet
static unsigned long moveStart = 0;
static const char *problem = nullptr;

const char *doorStateText(DoorState s) {
  switch (s) {
    case DOOR_OPEN: return "open";
    case DOOR_CLOSED: return "closed";
    case DOOR_OPENING: return "opening";
    case DOOR_CLOSING: return "closing";
    default: return "stopped";
  }
}

static void setState(DoorState s) {
  if (s == state) return;
  state = s;
  if (s == DOOR_OPEN || s == DOOR_OPENING) lastTargetOpen = true;
  if (s == DOOR_CLOSED || s == DOOR_CLOSING) lastTargetOpen = false;
  Serial.printf("[Door] %s\n", doorStateText(s));
}

static void startMoving(DoorState s) {
  setState(s);
  moveStart = millis();
}

static void setProblem(const char *text) {
  if (problem != text) Serial.printf("[Door] Problem: %s\n", text);
  problem = text;
}

DoorState doorState() { return state; }
bool doorTargetOpen() { return lastTargetOpen; }
bool doorProblem() { return problem != nullptr; }
const char *doorProblemText() { return problem ? problem : "none"; }

void doorSetup() {
  pinMode(PIN_RELAY, OUTPUT);
  digitalWrite(PIN_RELAY, LOW);
  sensorSetup(closedSensor);
  sensorSetup(openSensor);

  if (closedSensor.made && openSensor.made) {
    setProblem("both sensors are made");
  } else if (closedSensor.made) {
    setState(DOOR_CLOSED);
  } else if (openSensor.made) {
    setState(DOOR_OPEN);
  } else {
    setProblem("door is part way, waiting for a sensor");
  }
}

void doorLoop() {
  relayLoop();

  bool changed = sensorUpdate(closedSensor);
  changed |= sensorUpdate(openSensor);
  if (changed) problem = nullptr;

  bool atClosed = closedSensor.made;
  bool atOpen = openSensor.made;

  if (atClosed && atOpen) {
    setProblem("both sensors are made");
    return;
  }

  if (atClosed || atOpen) {
    // After a button press the door is still at its sensor for a moment.
    DoorState leaving = atClosed ? DOOR_OPENING : DOOR_CLOSING;
    if (waitingToLeave && state == leaving) {
      if (millis() - moveStart < TRAVEL_TIMEOUT_MS) return;
      setProblem(atClosed ? "door did not open" : "door did not close");
    }
    waitingToLeave = false;
    setState(atClosed ? DOOR_CLOSED : DOOR_OPEN);
    return;
  }

  // Between the sensors
  waitingToLeave = false;
  if (state == DOOR_CLOSED) {
    startMoving(DOOR_OPENING);
  } else if (state == DOOR_OPEN) {
    startMoving(DOOR_CLOSING);
  } else if ((state == DOOR_OPENING || state == DOOR_CLOSING) && millis() - moveStart >= TRAVEL_TIMEOUT_MS) {
    setState(DOOR_STOPPED);
    setProblem("door did not reach a sensor in time");
  }
}

void doorRequest(bool open) {
  Serial.printf("[Door] Asked to %s\n", open ? "open" : "close");

  bool alreadyThere = open ? (state == DOOR_OPEN || state == DOOR_OPENING)
                           : (state == DOOR_CLOSED || state == DOOR_CLOSING);
  if (alreadyThere) return;

  problem = nullptr;
  waitingToLeave = (state == DOOR_OPEN || state == DOOR_CLOSED);
  doorPressButton();
  // Pressed mid-travel, the opener stops or reverses; the sensors will tell.
  startMoving(open ? DOOR_OPENING : DOOR_CLOSING);
}

void doorPrintStatus() {
  Serial.printf("[Status] door %s, closed sensor %s, open sensor %s, problem: %s\n",
                doorStateText(state),
                closedSensor.made ? "made" : "open",
                openSensor.made ? "made" : "open",
                doorProblemText());
}
