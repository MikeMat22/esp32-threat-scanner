# ESP32 Threat Scanner

A small ESP32 project I put together in the Wokwi simulator while learning embedded systems. It's basically a sentinel setup - a servo with an ultrasonic sensor mounted on top sweeps back and forth, measures distance, and flags anything that gets too close. There's an OLED showing what it's seeing, an LED, and a buzzer for feedback.

Nothing groundbreaking. I'm a few days into messing with hardware and wanted something more interesting than blinking a single LED. The whole SCAN/LOCK aesthetic, threat levels, the "AI CORE" boot screen - that's mostly me having fun with the theme.

Live simulation here: https://wokwi.com/projects/464638991260268545

## How it works

You press the button to turn it on. The servo starts sweeping from 0 to 180 degrees and back, and every 300ms it pings the ultrasonic sensor for a distance reading. If nothing's in range it just keeps scanning. If something gets close enough, the servo stops, the LED comes on, and the display shows a threat level based on how close the object is.

The thresholds are:

- under 10 cm: HIGH, LED blinks, rapid beeps
- under 25 cm: MEDIUM, double beep
- under 50 cm: LOW, single beep
- anything further: NONE, back to sweeping

There's also a PIR motion sensor that throws up a separate "MOTION DETECTED" notification when triggered. That runs independently of the distance scan.

The OLED shows current mode, distance reading, threat level, current servo angle, and a status line at the bottom.

## Wiring

| Component | Pin |
|---|---|
| LED | GPIO 16 |
| Button | GPIO 15 (internal pullup) |
| Buzzer | GPIO 17 |
| PIR sensor | GPIO 18 |
| HC-SR04 Trig | GPIO 19 |
| HC-SR04 Echo | GPIO 23 |
| Servo | GPIO 25 |
| SSD1306 OLED | SDA 21, SCL 22 |

## Running it

The easiest way to see it work is the Wokwi link above. Hit play, press the button to power it on, and drag the slider on the ultrasonic sensor to simulate something getting closer or further away.

If you want to flash it to a real board, you'll need:

- Arduino IDE with the ESP32 board package installed
- Adafruit SSD1306, Adafruit GFX, and ESP32Servo libraries
- The components from the table above wired accordingly

Then just open sketch.ino, select your ESP32 board, and upload.

I haven't actually run this on physical hardware yet - my parts haven't arrived. Will update once I do and probably find out something doesn't work the way it does in the simulator.

## Things I already know I'd do differently

Writing this down so I remember when I come back to it:

The code uses `String` all over the place which is a known bad pattern on ESP32. It causes heap fragmentation over time. Those should be enums for the mode and threat level, with char arrays where I actually need text.

The distance thresholds (10, 25, 50 cm) are magic numbers scattered through the code. They should be constants at the top of the file so I can tweak them without hunting around.

There's a `delay(200)` in the button handler that blocks the whole loop. It works fine here because nothing else is time-critical, but in a busier sketch it would feel sluggish. Proper millis-based debouncing would be cleaner.

No serial output yet. Once I'm on real hardware I'll want to log distance readings and state transitions to figure out what's going on.

## License

MIT, see LICENSE.
