# Arduino Traffic Light with Pedestrian Button and Adjustable Timing

A traffic light for a single intersection, built for simulation on [Wokwi](https://wokwi.com) with an Arduino Uno. Three LEDs show red, yellow and green, a 7-segment display counts the seconds left in the current phase, and a buzzer warns at the moments that need attention. A pedestrian push button cuts the normal cycle at any time, and a potentiometer sets how long red and green stay on.

There is no `delay()` anywhere in the sketch. Every phase is timed with `millis()`, so the button is read on every pass of `loop()` and answers within milliseconds instead of waiting for the current phase to end.

## How it works

The sketch is a state machine with five states.

| State | LED | Duration | Countdown | Buzzer |
| --- | --- | --- | --- | --- |
| `CAR_RED` | red | potentiometer, 5 to 30 s | yes | - |
| `CAR_GREEN` | green | potentiometer, 5 to 30 s | yes | - |
| `CAR_YELLOW` | yellow | half the phase time, at least 3 s | yes | 0.6 s beep when the phase ends |
| `PED_SAFE` | red | 2 s fixed | yes | 0.15 s beep on the button press |
| `PED_WALK` | red | 7 s fixed | yes | 0.15 s beep each second in the last 5 s |

Normal cycle: `CAR_RED -> CAR_GREEN -> CAR_YELLOW -> CAR_RED -> ...`

A press in any state except `PED_SAFE` and `PED_WALK` cuts the current phase and jumps to `PED_SAFE`, then `PED_WALK`, then back to the normal cycle starting from `CAR_RED`. The 2 s `PED_SAFE` gap is all red, so the cars are already stopped before anyone steps down. Presses during the crossing are ignored, so the cars are not stopped twice for the same person.

## Components

| Part | Qty | Role | Notes |
| --- | --- | --- | --- |
| Arduino Uno | 1 | controller | Wokwi part `wokwi-arduino-uno`, board `arduino:avr:uno` |
| 7-segment display | 1 | countdown | common cathode |
| Red LED | 1 | stop signal | driven from D2 |
| Yellow LED | 1 | clear the junction | driven from D3 |
| Green LED | 1 | go signal | driven from D4 |
| 220 ohm resistor | 10 | current limiting | 3 for the LEDs, 7 for the display segments |
| Buzzer | 1 | audible alert | driven from D12 |
| Push button | 1 | pedestrian request | A0, `INPUT_PULLUP` |
| Potentiometer | 1 | sets red and green time | A1 |

The simulation contains 18 parts and 32 wires.

## Wiring

| Arduino pin | Connected to | Function |
| --- | --- | --- |
| D2 | `r3` -> `led3` (red) -> GND | red LED |
| D3 | `r2` -> `led2` (yellow) -> GND | yellow LED |
| D4 | `r5` -> `led1` (green) -> GND | green LED |
| D5 | `r7` -> `sevseg1:A` | segment A |
| D6 | `r6` -> `sevseg1:B` | segment B |
| D7 | `r4` -> `sevseg1:C` | segment C |
| D8 | `r8` -> `sevseg1:D` | segment D |
| D9 | `r9` -> `sevseg1:E` | segment E |
| D10 | `r1` -> `sevseg1:F` | segment F |
| D11 | `r10` -> `sevseg1:G` | segment G |
| GND | `sevseg1:COM.1` and `sevseg1:COM.2` | common cathode |
| D12 | `bz1:2` (`bz1:1` -> GND) | buzzer |
| A0 | `btn1:1.l` (`btn1:2.l` -> GND) | pedestrian button |
| A1 | `pot1:SIG` (`VCC` -> 5V, `GND` -> GND) | potentiometer wiper |

Every segment and every LED goes through its own 220 ohm resistor. The button has no external resistor: the sketch enables the internal pull-up on A0, so the pin reads `HIGH` when the button is open and `LOW` when it is pressed.

## Run it on Wokwi

1. Open [wokwi.com](https://wokwi.com) and create a new Arduino Uno project (or open an existing one).
2. Replace the contents of the `sketch.ino` tab with the `sketch.ino` from this repository.
3. Replace the contents of the `diagram.json` tab with the `diagram.json` from this repository. It holds the 18 parts and 32 wires, so nothing has to be wired by hand.
4. Press the green play button to start the simulation.
5. Turn the potentiometer and watch the red and green times change. Press the button at any moment and watch the current phase get cut, the 2 s all-red gap run, and the crossing countdown start.

No libraries are needed: the sketch only uses the Arduino core (`digitalWrite`, `analogRead`, `millis`, `tone`, `noTone`).

## Build it with Arduino IDE

1. Install the Arduino IDE and the Arduino AVR core (Boards Manager -> Arduino AVR Boards).
2. Open `arduino/traffic_light.ino`. The IDE asks to move the file into a folder named `traffic_light`, because an Arduino sketch file has to sit in a folder with the same name. Accept it, or copy the file into your own `traffic_light` folder first.
3. Select Tools -> Board -> Arduino AVR Boards -> Arduino Uno, and select the port.
4. Upload.
5. On real hardware, wire the circuit from the table above. The pin numbers in the code are the same ones the simulation uses.

## The pedestrian button

The button sits on A0 with the internal pull-up on, so a press pulls the pin to `LOW`. `buttonPressed()` debounces the contact for 50 ms and returns `true` once per real press, not once per reading. That single `true` is what cuts the phase, which is why holding the button down does not keep restarting the crossing.

## The potentiometer

`potSeconds()` reads A1 with `analogRead` (0 to 1023) and maps it to a phase length:

```
seconds = 5 + raw * (30 - 5) / 1023
```

Red and green both use that value. Yellow is half of it, with a floor of 3 s, so a low potentiometer setting cannot make the yellow shorter than a person can react to. One knob therefore sets the pace of the whole intersection.

## The countdown display

A single 7-segment digit cannot show two digits at once, so above 9 s the display alternates the tens and the units every 400 ms (`showCountdown`). From 9 down to 0 it shows a single digit. The value comes from `secondsLeft()`, which rounds the remaining time up, so the display never shows 0 while the phase still has time left.

## The state machine

- `startPhase(State)` is the only place a state changes. It records `phaseStart = millis()` and the phase length, turns all LEDs off, then lights the LED for the new state.
- `loop()` runs the whole time: it reads the button, updates the countdown, updates the buzzer, and moves to the next state once `millis() - phaseStart` passes the phase length.
- `secondsLeft()` does the arithmetic in between, so the display and the transition always agree.

The buzzer uses `tone(buzzer, 1000)` and is switched off by `noTone` when `beepUntil` is reached. The sound is a timer, not a blocking wait, so it never freezes the countdown.

## Limitations

- The display has one digit, so anything above 9 s is read by watching the tens and units alternate. Both numbers are never visible at the same time.
- Timings other than the potentiometer range are fixed in code: 2 s all-red gap, 7 s crossing, 5 to 30 s range, 50 ms debounce. Changing them means editing the constants at the top of the sketch.
- One intersection only: no opposite direction, no vehicle detection, no coordination between lights.
- The pedestrian signal reuses the red car LED. There is no separate walk / don't-walk light for pedestrians.
- The button is polled, not interrupt-driven. A press is noticed on the next pass of `loop()`, which is fast enough here but is still polling.
- The sketch assumes a common-cathode display. A common-anode one would need the segment values inverted.
- This is a simulation project. It has not been run on a physical board, and the 220 ohm resistors are chosen to protect the LEDs and the display, not from a measured current budget.

## Repository layout

```
.
├── sketch.ino                  Arduino sketch used by Wokwi
├── diagram.json                Wokwi circuit: 18 parts, 32 wires
├── README.md
├── arduino/
│   └── traffic_light.ino       same sketch, named for the Arduino IDE
└── docs/
    ├── Traffic-Light-Report.pdf
    └── Traffic-Light-Presentation.pptx
```

`sketch.ino` and `arduino/traffic_light.ino` are the same code; the second copy exists because the Arduino IDE requires the file name to match its folder.

## Author

Abdo Hamdy
+20 101 935 1372
