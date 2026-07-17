/*
 * Li-Fi Communication System — TRANSMITTER
 * ==========================================
 * Transmits text data as binary LED light pulses
 * 
 * Author: Yashasvi
 * Course: Semiconductor Mini Project — B.Tech CS 1st Year
 * Date: April 2026
 * 
 * CIRCUIT:
 * Arduino Pin 9 → 1kΩ → BC547 Base
 * 5V → 220Ω → LED Anode (×3 LEDs in parallel)
 * LED Cathodes → BC547 Collector
 * BC547 Emitter → GND
 * 
 * MODES:
 * Normal: type message → binary light pulses
 * Morse:  type !message → LED blinks Morse code
 */

int txPin = 9;

// ── Timing constants (ms) ──
#define BIT_ONE_HIGH   80    // Logic 1 pulse duration
#define BIT_ZERO_HIGH  30    // Logic 0 pulse duration
#define BIT_GAP        40    // Gap between bits
#define START_HIGH     200   // Start marker duration
#define START_GAP      80    // Gap after start marker
#define BYTE_GAP       100   // Gap between characters

// ── Morse timing (ms) ──
#define DOT_TIME       150
#define DASH_TIME      450
#define SYMBOL_GAP     150
#define LETTER_GAP     450

// ── Morse code table (A-Z) ──
const char* morseTable[] = {
  ".-",   "-...", "-.-.", "-..", ".", "..-.",
  "--.",  "....", "..",   ".---","-.-", ".-..",
  "--",   "-.",   "---",  ".--.", "--.-",".-.",
  "...",  "-",    "..-",  "...-", ".--","-..-",
  "-.--", "--.."
};

void setup() {
  pinMode(txPin, OUTPUT);
  digitalWrite(txPin, LOW);
  Serial.begin(9600);
  Serial.println("===========================");
  Serial.println(" LiFi Transmitter Ready!");
  Serial.println("===========================");
  Serial.println("Normal: type message");
  Serial.println("Morse:  type !message");
  Serial.println("---------------------------");
}

// Send a single bit as a light pulse
void sendBit(int bit) {
  digitalWrite(txPin, HIGH);
  delay(bit == 1 ? BIT_ONE_HIGH : BIT_ZERO_HIGH);
  digitalWrite(txPin, LOW);
  delay(BIT_GAP);
}

// Send a single byte (8 bits, LSB first) with start marker
void sendByte(char data) {
  // Start marker
  digitalWrite(txPin, HIGH);
  delay(START_HIGH);
  digitalWrite(txPin, LOW);
  delay(START_GAP);

  // Send 8 bits LSB first
  for (int i = 0; i < 8; i++) {
    sendBit((data >> i) & 1);
  }

  delay(BYTE_GAP);
}

// Blink Morse code for a single character
void blinkMorse(char letter) {
  letter = toupper(letter);
  if (letter < 'A' || letter > 'Z') {
    delay(LETTER_GAP * 2); // word gap for space
    return;
  }

  const char* code = morseTable[letter - 'A'];
  Serial.print(letter);
  Serial.print("=");
  Serial.print(code);
  Serial.print(" ");

  for (int i = 0; code[i] != '\0'; i++) {
    digitalWrite(txPin, HIGH);
    if (code[i] == '.') {
      delay(DOT_TIME);
      Serial.print(".");
    } else {
      delay(DASH_TIME);
      Serial.print("-");
    }
    digitalWrite(txPin, LOW);
    delay(SYMBOL_GAP);
  }
  delay(LETTER_GAP);
}

void loop() {
  if (Serial.available()) {
    String msg = Serial.readStringUntil('\n');
    msg.trim();
    if (msg.length() == 0) return;

    // ── MORSE MODE (starts with !) ──
    if (msg[0] == '!') {
      String morseMsg = msg.substring(1);
      Serial.print("Morse mode: ");
      Serial.println(morseMsg);

      sendByte(0x04); // Morse flag — MUST come before clear
      delay(200);
      sendByte(0x01); // Clear signal
      delay(300);

      // Send message characters for LCD display
      for (int i = 0; i < morseMsg.length(); i++) {
        sendByte(morseMsg[i]);
      }

      sendByte(0x02); // End signal
      delay(300);

      // Now blink Morse on LED
      Serial.print("Blinking: ");
      for (int i = 0; i < morseMsg.length(); i++) {
        blinkMorse(morseMsg[i]);
      }
      Serial.println();
      Serial.println("Done!");

    // ── NORMAL MODE ──
    } else {
      Serial.print("Sending: ");
      Serial.println(msg);

      // Calculate checksum
      int checksum = 0;
      for (int i = 0; i < msg.length(); i++) {
        checksum = (checksum + msg[i]) % 256;
      }
      Serial.print("Checksum: ");
      Serial.println(checksum);

      sendByte(0x01); // Clear signal
      delay(300);

      // Send all characters
      for (int i = 0; i < msg.length(); i++) {
        sendByte(msg[i]);
      }

      sendByte(0x03);           // Checksum marker
      delay(100);
      sendByte((char)checksum); // Checksum value
      sendByte(0x02);           // End signal
      Serial.println("Done!");
    }
  }
}
