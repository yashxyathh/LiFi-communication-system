/*
 * Li-Fi Communication System — RECEIVER
 * =======================================
 * Receives binary LED light pulses and decodes to text
 * Displays decoded message on 16x2 LCD
 * 
 * Author: Yashasvi
 * Course: Semiconductor Mini Project — B.Tech CS 1st Year
 * Date: April 2026
 * 
 * CIRCUIT:
 * 5V → 10kΩ → Photodiode Cathode (short leg)
 * Photodiode Anode (long leg) → GND
 * Junction → LM358 Pin 3 (+)
 * Two 10kΩ in series → LM358 Pin 2 (-) [2.5V reference]
 * LM358 Pin 1 (output) → Arduino A0
 * LM358 Pin 8 → 5V | LM358 Pin 4 → GND
 * 
 * LCD (4-bit mode):
 * RS→7, EN→6, D4→5, D5→4, D6→3, D7→2
 * VO → 10kΩ Potentiometer (contrast)
 */

#include <LiquidCrystal.h>

LiquidCrystal lcd(7, 6, 5, 4, 3, 2);

// ── Configuration ──
#define THRESHOLD     70    // Light detection threshold (0-1023)
#define START_MIN     150   // Start pulse min duration (ms)
#define START_MAX     300   // Start pulse max duration (ms)
#define BIT_BOUNDARY  50    // Above = bit 1, below = bit 0 (ms)
#define BIT_TIMEOUT   500   // Max wait time for a bit (ms)

// ── Pins ──
int rxPin = A0;

// ── State variables ──
String receivedMessage = "";
bool messageComplete = false;
bool clearPending = false;
bool checksumNext = false;
bool morseMode = false;
bool morsePending = false;

// ── Statistics ──
int msgCount = 0;
float dataRate = 0;
unsigned long msgStartTime = 0;
int receivedChecksum = 0;
int calculatedChecksum = 0;

// ── Morse code table (A-Z) ──
const char* morseTable[] = {
  ".-",   "-...", "-.-.", "-..", ".", "..-.",
  "--.",  "....", "..",   ".---","-.-", ".-..",
  "--",   "-.",   "---",  ".--.", "--.-",".-.",
  "...",  "-",    "..-",  "...-", ".--","-..-",
  "-.--", "--.."
};

// ── Custom LCD characters ──
byte blockChar[8] = {
  0b11111, 0b11111, 0b11111, 0b11111,
  0b11111, 0b11111, 0b11111, 0b11111
};

// ─────────────────────────────────────
// UTILITY FUNCTIONS
// ─────────────────────────────────────

int readLight() {
  return analogRead(rxPin) > THRESHOLD ? 1 : 0;
}

void resetAll() {
  receivedMessage = "";
  messageComplete = false;
  checksumNext = false;
  calculatedChecksum = 0;
  clearPending = false;
}

String getMorse(char letter) {
  letter = toupper(letter);
  if (letter < 'A' || letter > 'Z') return " ";
  return String(morseTable[letter - 'A']);
}

// ─────────────────────────────────────
// LCD DISPLAY FUNCTIONS
// ─────────────────────────────────────

void typeText(int row, String text, int speed) {
  lcd.setCursor(0, row);
  for (int i = 0; i < text.length(); i++) {
    lcd.print(text[i]);
    delay(speed);
  }
}

void startupAnimation() {
  lcd.createChar(1, blockChar);

  // Screen 1 — typing effect
  lcd.clear();
  typeText(0, "LiFi System", 80);
  delay(1000);

  // Screen 2 — loading bar
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Initializing...");
  lcd.setCursor(0, 1);
  lcd.print("[");
  lcd.setCursor(15, 1);
  lcd.print("]");
  for (int i = 1; i <= 14; i++) {
    lcd.setCursor(i, 1);
    lcd.write(byte(1));
    delay(120);
  }
  delay(500);

  // Screen 3 — blink System Ready
  for (int i = 0; i < 3; i++) {
    lcd.clear();
    lcd.setCursor(1, 0);
    lcd.print("System Ready!");
    delay(400);
    lcd.clear();
    delay(400);
  }
  lcd.setCursor(1, 0);
  lcd.print("System Ready!");
  delay(600);

  // Screen 4 — waiting
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("LiFi System");
  lcd.setCursor(0, 1);
  typeText(1, "Waiting...", 60);
  delay(500);
}

String buildStats(bool valid) {
  String stats = "M:";
  stats += msgCount;
  stats += " R:";
  stats += (int)dataRate;
  stats += "bps ";
  stats += valid ? "OK" : "ERR";
  while (stats.length() < 16) stats += " ";
  return stats.substring(0, 16);
}

void showMessage(String msg, bool valid) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(buildStats(valid));
  lcd.setCursor(0, 1);

  if (!valid) {
    lcd.print("ERR! Resend msg ");
    return;
  }

  if (msg.length() <= 16) {
    lcd.print(msg);
  } else {
    if (messageComplete) {
      // Continuous scroll until new signal detected
      bool signalDetected = false;
      while (!signalDetected) {
        for (int pos = 0; pos <= (int)msg.length() - 16; pos++) {
          if (analogRead(rxPin) > THRESHOLD) {
            signalDetected = true;
            clearPending = true;
            break;
          }
          lcd.setCursor(0, 1);
          lcd.print(msg.substring(pos, pos + 16));
          delay(300);
        }
        if (!signalDetected) delay(300);
      }
    } else {
      lcd.print(msg.substring(msg.length() - 16));
    }
  }
}

void showMorsePattern(String msg) {
  // Build dot-dash pattern string
  String pattern = "";
  for (int i = 0; i < msg.length(); i++) {
    char c = toupper(msg[i]);
    if (c >= 'A' && c <= 'Z') {
      pattern += getMorse(c);
      pattern += " ";
    } else if (c == ' ') {
      pattern += "/ ";
    }
  }
  pattern.trim();

  // Display on LCD
  lcd.clear();
  lcd.setCursor(0, 0);
  String topRow = "Morse: " + msg;
  if (topRow.length() > 16) topRow = topRow.substring(0, 16);
  lcd.print(topRow);
  lcd.setCursor(0, 1);

  if (pattern.length() <= 16) {
    lcd.print(pattern);
  } else {
    bool signalDetected = false;
    while (!signalDetected) {
      for (int pos = 0; pos <= (int)pattern.length() - 16; pos++) {
        if (analogRead(rxPin) > THRESHOLD) {
          signalDetected = true;
          clearPending = true;
          break;
        }
        lcd.setCursor(0, 1);
        lcd.print(pattern.substring(pos, pos + 16));
        delay(400);
      }
      if (!signalDetected) delay(300);
    }
  }
}

// ─────────────────────────────────────
// SIGNAL DETECTION FUNCTIONS
// ─────────────────────────────────────

bool detectStart() {
  if (readLight() == 1) return false;

  // Wait for HIGH (start of pulse)
  unsigned long waitStart = millis();
  while (readLight() == 0) {
    if (millis() - waitStart > 200) return false;
  }

  // Measure pulse duration
  unsigned long t = millis();
  while (readLight() == 1);
  unsigned long duration = millis() - t;

  // Valid start pulse?
  if (duration >= START_MIN && duration <= START_MAX) {
    delay(60); // wait out the gap
    return true;
  }
  return false;
}

char receiveByte() {
  byte data = 0;

  for (int i = 0; i < 8; i++) {
    // Wait for bit pulse
    unsigned long waitT = millis();
    while (readLight() == 0) {
      if (millis() - waitT > BIT_TIMEOUT) {
        Serial.println("Timeout bit " + String(i));
        return 0;
      }
    }

    // Measure pulse width
    unsigned long t = millis();
    while (readLight() == 1);
    unsigned long duration = millis() - t;

    // Determine bit value
    int bit = (duration >= BIT_BOUNDARY) ? 1 : 0;
    if (bit == 1) data |= (1 << i);

    delay(10);
  }
  return (char)data;
}

// ─────────────────────────────────────
// SETUP
// ─────────────────────────────────────

void setup() {
  Serial.begin(9600);
  lcd.begin(16, 2);
  startupAnimation();
  Serial.println("===========================");
  Serial.println(" LiFi Receiver Ready!");
  Serial.println("===========================");
  Serial.print("Threshold: ");
  Serial.println(THRESHOLD);
}

// ─────────────────────────────────────
// MAIN LOOP
// ─────────────────────────────────────

void loop() {

  // ── Handle clear flag (set during scroll) ──
  if (clearPending) {
    clearPending = false;
    morseMode = false;
    morsePending = false;
    resetAll();
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("LiFi System");
    lcd.setCursor(0, 1);
    lcd.print("Waiting...      ");
    return;
  }

  if (detectStart()) {
    char c = receiveByte();

    // ── Morse flag (comes BEFORE clear signal) ──
    if ((int)c == 4) {
      morsePending = true;
      return;
    }

    // ── Clear signal ──
    if ((int)c == 1) {
      resetAll();
      msgStartTime = millis();

      if (morsePending) {
        morseMode = true;
        morsePending = false;
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Morse Mode!");
        lcd.setCursor(0, 1);
        lcd.print("Receiving...    ");
      } else {
        morseMode = false;
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("LiFi System");
        lcd.setCursor(0, 1);
        String incoming = "Receiving #";
        incoming += (msgCount + 1);
        incoming += "...     ";
        lcd.print(incoming.substring(0, 16));
      }
      return;
    }

    // ── Checksum marker ──
    if ((int)c == 3) {
      checksumNext = true;
      return;
    }

    // ── End of message signal ──
    if ((int)c == 2) {
      messageComplete = true;
      msgCount++;

      // Calculate data rate
      unsigned long elapsed = millis() - msgStartTime;
      if (elapsed > 0) {
        int totalBits = receivedMessage.length() * 8;
        dataRate = (float)totalBits / (elapsed / 1000.0);
      }

      if (morseMode) {
        Serial.print("Morse: ");
        Serial.println(receivedMessage);
        showMorsePattern(receivedMessage);
        morseMode = false;
      } else {
        bool valid = (calculatedChecksum == receivedChecksum);
        Serial.print("Message #"); Serial.print(msgCount);
        Serial.print(" | Rate: "); Serial.print(dataRate);
        Serial.print(" bps | Length: "); Serial.print(receivedMessage.length());
        Serial.print(" | Checksum: "); Serial.print(valid ? "OK ✓" : "ERROR ✗");
        Serial.print(" (calc:"); Serial.print(calculatedChecksum);
        Serial.print(" recv:"); Serial.print(receivedChecksum);
        Serial.println(")");
        showMessage(receivedMessage, valid);
      }
      return;
    }

    // ── Checksum byte ──
    if (checksumNext) {
      receivedChecksum = (int)(unsigned char)c;
      checksumNext = false;
      return;
    }

    // ── Normal character ──
    if (c >= 32 && c <= 126) {
      if (receivedMessage.length() == 0) msgStartTime = millis();
      messageComplete = false;
      receivedMessage += c;

      if (!morseMode) {
        calculatedChecksum = (calculatedChecksum + (int)c) % 256;
        showMessage(receivedMessage, true);
      } else {
        // Morse mode — show incoming text cleanly
        lcd.setCursor(0, 1);
        lcd.print("                "); // clear row
        lcd.setCursor(0, 1);
        if (receivedMessage.length() <= 16) {
          lcd.print(receivedMessage);
        } else {
          lcd.print(receivedMessage.substring(receivedMessage.length() - 16));
        }
      }

      Serial.print("Char: [");
      Serial.print(c);
      Serial.print("] | Message: ");
      Serial.println(receivedMessage);
    }
  }
}
