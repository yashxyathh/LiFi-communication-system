# 💡 Li-Fi Communication System

> Wireless text transmission using LED light pulses — built with two Arduino Uno boards, a photodiode, LM358 op-amp, and a 16x2 LCD display.

![Project Banner](media/banner.jpg)

---

## 📋 Table of Contents
- [About](#about)
- [Demo](#demo)
- [Features](#features)
- [Hardware Required](#hardware-required)
- [Circuit Diagram](#circuit-diagram)
- [How It Works](#how-it-works)
- [Setup & Installation](#setup--installation)
- [Usage](#usage)
- [Results](#results)
- [Project Structure](#project-structure)
- [Author](#author)

---

## About

Li-Fi (Light Fidelity) is a wireless communication technology that uses **visible light** instead of radio waves to transmit data. This project demonstrates a complete end-to-end Li-Fi system:

- **Transmitter Arduino** encodes text as binary light pulses from 3 white LEDs
- **Receiver Arduino** detects pulses via photodiode + LM358 op-amp, decodes them, and displays on LCD

Built as a **mini project for Semiconductor Course** — B.Tech Computer Science, 1st Year.

---

## Demo

```
User types "Hello World" on transmitter serial monitor
        ↓
LED blinks: long pulse = 1, short pulse = 0
        ↓
Photodiode detects light through Pringles cylinder
        ↓
LCD displays: M:1 R:7bps OK
              Hello World
```

**Data Rate:** ~7 bits per second  
**Range:** 3–5 cm (inside optical enclosure)  
**Error Detection:** Checksum (sum of ASCII values mod 256)

---

## Features

| Feature | Description |
|---------|-------------|
| 🎬 Startup Animation | Typing effect + loading bar on boot |
| 💬 Text Transmission | Full text via binary LED pulses |
| 📜 Auto-Scroll Display | Long messages scroll on 16×2 LCD |
| ✅ Checksum Error Detection | Shows OK or ERR on LCD |
| 📊 Data Rate Display | Real-time bps shown after each message |
| 🔢 Message Counter | Tracks total messages received |
| •−• Morse Code Mode | Type `!message` to blink Morse code |currently its not working
| 🔄 Auto Screen Clear | LCD resets for each new message |

---

## Hardware Required

| Component | Quantity | Purpose |
|-----------|----------|---------|
| Arduino Uno R3 | 2 | Transmitter + Receiver |
| White LED (5mm) | 3 | Light source for transmission |
| Photodiode (IR 5mm) | 1 | Light detection |
| LM358 Op-Amp IC | 1 | Signal amplification |
| 16×2 LCD Display | 1 | Display decoded message |
| BC547 NPN Transistor | 1 | LED driver |
| 10kΩ Resistor | 3 | Voltage divider + pull-up |
| 220Ω Resistor | 3 | LED current limiting |
| 1kΩ Resistor | 1 | BC547 base resistor |
| 10kΩ Potentiometer | 1 | LCD contrast control |
| Breadboard  | 1 | Prototyping |
| Pringles Cylinder (40g) | 1 | Optical enclosure |
| Jumper Wires | 40+ | Connections |

---

## Circuit Diagram

### Transmitter Circuit
```
Arduino Pin 9 → 1kΩ → BC547 Base (middle pin)
5V → 220Ω → LED Anode (×3 LEDs in parallel)
LED Cathodes → BC547 Collector (left pin)
BC547 Emitter → GND
```

### Receiver Circuit
```
5V → 10kΩ → Photodiode Cathode (short leg)
Photodiode Anode (long leg) → GND
Junction (10kΩ + Cathode) → LM358 Pin 3 (+)
Two 10kΩ in series → LM358 Pin 2 (-) [2.5V reference]
LM358 Pin 1 (output) → Arduino A0
LM358 Pin 8 → 5V
LM358 Pin 4 → GND
```

### LCD Circuit (4-bit mode)
```
LCD RS → Arduino Pin 7
LCD EN → Arduino Pin 6
LCD D4-D7 → Arduino Pins 5,4,3,2
LCD VO → Potentiometer middle pin
LCD VDD → 5V | LCD VSS → GND
```

---

## How It Works

### Encoding (Pulse Width Modulation)
| Signal | Duration |
|--------|----------|
| Start marker | LED ON 200ms |
| Bit = 1 | LED ON 80ms |
| Bit = 0 | LED ON 30ms |
| Gap between bits | LED OFF 40ms |
| Gap between bytes | LED OFF 100ms |

### Transmission Protocol
```
0x01 → Clear signal (receiver clears LCD)
[character bytes] → 8 bits LSB first
0x03 → Checksum marker
[checksum byte] → sum of ASCII values mod 256
0x02 → End of message signal
```

### Special Modes
- **Normal mode:** Type any message → transmits as binary light pulses
- **Morse mode:** Type `!SOS` → LED blinks Morse code, LCD shows `... --- ...`

---

## Setup & Installation

### 1. Install Arduino IDE
Download from [arduino.cc](https://www.arduino.cc/en/software)

### 2. Install Library
```
Arduino IDE → Tools → Manage Libraries → Search "LiquidCrystal" → Install
```

### 3. Upload Code
1. Connect **Transmitter Arduino** via USB → Upload `code/transmitter.ino`
2. Connect **Receiver Arduino** via USB → Upload `code/receiver.ino`

### 4. Build Circuits
Follow the circuit diagrams above for both transmitter and receiver.

### 5. Physical Setup
- Place 3 LEDs at top of Pringles cylinder facing down
- Place photodiode at bottom facing up
- Seal gaps with black tape to block ambient light
- Keep 3–5 cm distance between LED and photodiode

---

## Usage

1. Power both Arduinos via USB
2. LCD shows startup animation → "Waiting..."
3. Open **Serial Monitor** on transmitter Arduino (9600 baud)
4. Type any message and press Enter
5. Watch LCD display the decoded message!

### Morse Code Mode
Type `!` before your message:
```
!SOS     → blinks ... --- ...
!HELLO   → blinks .... . .-.. .-.. ---
```

### Tips
- Adjust potentiometer if LCD is blank (contrast control)
- Keep Pringles can stable during transmission
- Threshold value is 70 — adjust in code if signal is weak

---

## Results

| Message | Length | Data Rate | Checksum |
|---------|--------|-----------|----------|
| yashasvi yatharth | 17 chars | 7.20 bps | ✅ OK |
| hello world | 11 chars | 7.18 bps | ✅ OK |
| yashasvi | 8 chars | 7.14 bps | ✅ OK |
| SOS (Morse) | 3 chars | 7.34 bps | N/A |

**Consistent data rate: ~7 bps across all tests**

---

## Project Structure

```
lifi-communication-system/
│
├── code/
│   ├── transmitter/
│   │   └── transmitter.ino       # Transmitter Arduino code
│   └── receiver/
│       └── receiver.ino          # Receiver Arduino code
│
├── docs/
│   ├── LiFi_Project_Report.docx  # Full project report
│   ├── LiFi_Presentation.pptx   # Presentation slides
│   └── LiFi_Demo_Script.md      # Demo script & Q&A
│
├── media/
│   ├── circuit_transmitter.jpg   # Transmitter circuit photo
│   ├── circuit_receiver.jpg      # Receiver circuit photo
│   ├── lcd_demo.jpg              # LCD showing message
│   └── pringles_setup.jpg        # Pringles can enclosure
│
├── README.md                     # This file
└── LICENSE                       # MIT License
```

---

## Challenges Faced

| Challenge | Solution |
|-----------|----------|
| Photodiode polarity confusion | Reversed: cathode to pull-up, anode to GND |
| LM358 output always HIGH | Added voltage divider for 2.5V reference at Pin 2 |
| 100µF capacitor slowing signal | Removed it — was smoothing fast LED pulses |
| Pringles can too long | Reduced distance to 3–5cm for strong signal |
| Receiver missing pulses | Increased timing constants significantly |
| Morse/normal mode conflict | Added `morsePending` flag system |

---

## Author

**Yashasvi Yatharth**  
B.Tech Computer Science(SRMIST) — 1st Year  
Semiconductor Course Mini Project  
April 2026

---

## License

This project is licensed under the MIT License — see [LICENSE](LICENSE) file for details.

---

*Built from scratch — from basic LED blinking to a fully working Li-Fi communication system with error detection and Morse code mode* 🚀
