/*
  Traffic Light - pedestrian button + potentiometer
  Embedded Systems project (Wokwi, board arduino:avr:uno)

  Pins
    D2 red LED      D3 yellow LED     D4 green LED
    D5..D11 7-segment segments A..G
    D12 buzzer
    A0 pedestrian push button (INPUT_PULLUP, other leg to GND)
    A1 potentiometer wiper (ends to 5V and GND)

  No delay() anywhere: millis() runs every phase, so the button answers at once.
*/

int redLED = 2;
int yellowLED = 3;
int greenLED = 4;

int segments[] = {5, 6, 7, 8, 9, 10, 11};

int buzzer = 12;

int buttonPin = A0;
int potPin = A1;

const unsigned long POT_MIN_SEC = 5;     // potentiometer sets 5..30 s
const unsigned long POT_MAX_SEC = 30;
const unsigned long SAFE_RED_MS = 2000;  // all-red gap before people step down
const unsigned long WALK_MS = 7000;      // pedestrian crossing time
const unsigned long DEBOUNCE_MS = 50;
const unsigned long BEEP_MS = 150;

byte numbers[10][7] = {
  {1, 1, 1, 1, 1, 1, 0},
  {0, 1, 1, 0, 0, 0, 0},
  {1, 1, 0, 1, 1, 0, 1},
  {1, 1, 1, 1, 0, 0, 1},
  {0, 1, 1, 0, 0, 1, 1},
  {1, 0, 1, 1, 0, 1, 1},
  {1, 0, 1, 1, 1, 1, 1},
  {1, 1, 1, 0, 0, 0, 0},
  {1, 1, 1, 1, 1, 1, 1},
  {1, 1, 1, 1, 0, 1, 1}
};

enum State { CAR_RED, CAR_GREEN, CAR_YELLOW, PED_SAFE, PED_WALK };
State state = CAR_RED;

unsigned long phaseStart = 0;   // millis() when this phase began
unsigned long phaseLen = 0;     // how long this phase lasts
unsigned long lastSecond = 99;  // last countdown value acted on

bool lastReading = HIGH;        // button debounce
bool stableState = HIGH;
unsigned long lastChange = 0;

unsigned long beepUntil = 0;

void displayNumber(int num)
{
  for (int i = 0; i < 7; i++)
  {
    digitalWrite(segments[i], numbers[num][i]);
  }
}

void turnOffLEDs()
{
  digitalWrite(redLED, LOW);
  digitalWrite(yellowLED, LOW);
  digitalWrite(greenLED, LOW);
}

// potentiometer position -> phase length in seconds (5..30)
unsigned long potSeconds()
{
  int raw = analogRead(potPin);   // 0..1023
  return POT_MIN_SEC + (unsigned long)raw * (POT_MAX_SEC - POT_MIN_SEC) / 1023;
}

// yellow keeps the original half-length ratio, never under 3 s
unsigned long yellowLen()
{
  unsigned long s = potSeconds() / 2;
  if (s < 3) s = 3;
  return s * 1000UL;
}

void startPhase(State s)
{
  state = s;
  phaseStart = millis();
  lastSecond = 99;
  turnOffLEDs();

  switch (s)
  {
    case CAR_RED:
      digitalWrite(redLED, HIGH);
      phaseLen = potSeconds() * 1000UL;
      break;
    case CAR_GREEN:
      digitalWrite(greenLED, HIGH);
      phaseLen = potSeconds() * 1000UL;
      break;
    case CAR_YELLOW:
      digitalWrite(yellowLED, HIGH);
      phaseLen = yellowLen();
      break;
    case PED_SAFE:                  // cars stopped, nobody walking yet
      digitalWrite(redLED, HIGH);
      phaseLen = SAFE_RED_MS;
      break;
    case PED_WALK:                  // pedestrian time, cars stay on red
      digitalWrite(redLED, HIGH);
      phaseLen = WALK_MS;
      break;
  }
}

// seconds left in this phase, rounded up
unsigned long secondsLeft()
{
  unsigned long elapsed = millis() - phaseStart;
  if (elapsed >= phaseLen) return 0;
  return (phaseLen - elapsed + 999) / 1000;
}

// one digit: above 9 the tens and units take turns
void showCountdown(unsigned long sec)
{
  if (sec <= 9)
  {
    displayNumber((int)sec);
    return;
  }
  int tens = (int)(sec / 10);
  int units = (int)(sec % 10);
  if ((millis() / 400) % 2 == 0) displayNumber(tens);
  else displayNumber(units);
}

// true once per real press (pull-up: pressed = LOW)
bool buttonPressed()
{
  bool reading = digitalRead(buttonPin);
  if (reading != lastReading)
  {
    lastReading = reading;
    lastChange = millis();
  }
  if (millis() - lastChange >= DEBOUNCE_MS && reading != stableState)
  {
    stableState = reading;
    if (stableState == LOW) return true;
  }
  return false;
}

void beep(unsigned long ms)
{
  tone(buzzer, 1000);
  beepUntil = millis() + ms;
}

void updateBuzzer()
{
  if (beepUntil != 0 && millis() >= beepUntil)
  {
    noTone(buzzer);
    beepUntil = 0;
  }
}

void setup()
{
  pinMode(redLED, OUTPUT);
  pinMode(yellowLED, OUTPUT);
  pinMode(greenLED, OUTPUT);
  pinMode(buzzer, OUTPUT);

  for (int i = 0; i < 7; i++)
  {
    pinMode(segments[i], OUTPUT);
  }

  pinMode(buttonPin, INPUT_PULLUP);
  pinMode(potPin, INPUT);

  lastReading = digitalRead(buttonPin);
  stableState = lastReading;
  lastChange = millis();

  startPhase(CAR_RED);   // the cycle starts the same way the old sketch did
}

void loop()
{
  // a press anywhere except during the pedestrian crossing asks for a crossing
  if (state != PED_SAFE && state != PED_WALK && buttonPressed())
  {
    beep(BEEP_MS);
    startPhase(PED_SAFE);
  }

  unsigned long sec = secondsLeft();

  if (sec != lastSecond)
  {
    lastSecond = sec;
    if (state == PED_WALK && sec <= 5 && sec > 0)
    {
      beep(150);   // walk warning beeps in the last 5 seconds
    }
  }

  showCountdown(sec);
  updateBuzzer();

  if (millis() - phaseStart < phaseLen) return;

  switch (state)
  {
    case CAR_RED:    startPhase(CAR_GREEN);  break;
    case CAR_GREEN:  startPhase(CAR_YELLOW); break;
    case CAR_YELLOW:                        // yellow ends with the long beep
      beep(600);
      startPhase(CAR_RED);
      break;
    case PED_SAFE:   startPhase(PED_WALK);   break;
    case PED_WALK:   startPhase(CAR_RED);    break;
  }
}
