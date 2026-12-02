# Pinout Reference - ESP32-S3 DevKitC-1 N16R8

## Quick Reference Table

| GPIO | Function | Peripheral | Notes |
|------|----------|------------|-------|
| **0** | BOOT Button | Input (Pull-up) | Strapping pin - keep high at boot |
| **1** | Battery ADC | ADC1_CH0 | Voltage divider 100k/100k |
| **2** | Camera D0 | - | Reserved for future camera |
| **3** | Camera D1 | - | Reserved for future camera |
| **4** | MPR121 INT | Input (Pull-up) | Touch interrupt |
| **5** | SD Card CS | SPI CS | HSPI |
| **6** | Camera D4 | - | Reserved |
| **7** | Camera D5 | - | Reserved |
| **8** | Camera D6 | - | Reserved |
| **9** | Camera D7 | - | Reserved |
| **10** | Camera XCLK | Output | Reserved |
| **11** | Camera PCLK | Input | Reserved |
| **12** | Servo Pitch PWM | LEDC CH1 | Neck up/down |
| **13** | Servo Yaw PWM | LEDC CH0 | Base left/right |
| **14** | Camera HREF | Input | Reserved |
| **15** | Camera VSYNC | Input | Reserved |
| **16** | - | - | Available |
| **17** | - | - | Available |
| **18** | SD Card SCK | SPI CLK | HSPI |
| **19** | SD Card MISO | SPI MISO | HSPI |
| **20** | - | - | Available |
| **21** | I2C SDA | I2C0 SDA | Display + MPR121 |
| **22** | I2C SCL | I2C0 SCL | Display + MPR121 |
| **23** | SD Card MOSI | SPI MOSI | HSPI |
| **24** | - | - | Available |
| **25** | Mic WS / Amp DIN | I2S0 WS / I2S1 DIN | **SHARED** - See notes |
| **26** | Amp BCLK | I2S1 BCLK | MAX98357A |
| **27** | Amp LRCLK | I2S1 LRCLK | MAX98357A |
| **28** | - | - | Available |
| **29** | - | - | Available |
| **30** | - | - | Available |
| **31** | - | - | Available |
| **32** | Mic SD (Data In) | I2S0 SD | INMP441 |
| **33** | Mic SCK | I2S0 SCK | INMP441 |
| **34** | - | Input only | Available |
| **35** | - | Input only | Available |
| **36** | - | Input only | Available |
| **37** | - | Input only | Available |
| **38** | Status LED | Output | Built-in RGB (WS2812) |
| **39** | - | Input only | Available |
| **40** | - | Input only | Available |
| **41** | - | Input only | Available |
| **42** | - | Input only | Available |
| **43** | UART0 TX | Output | Console |
| **44** | UART0 RX | Input | Console |
| **45** | - | - | Available |
| **46** | - | - | Available |
| **47** | - | - | Available |
| **48** | - | - | Available |

## Critical Pin Conflicts & Solutions

### 1. GPIO 25 Shared: Mic WS ↔ Amp DIN
```
┌─────────────────────────────────────────────────────────────┐
│  INMP441 (Mic)          ESP32-S3          MAX98357A (Amp)  │
│  ─────────────────────────────────────────────────────────  │
│  SCK      ──────────▶ GPIO 33 (I2S0_SCK)                    │
│  WS       ──────────▶ GPIO 25 (I2S0_WS) ──────┐             │
│  SD       ──────────▶ GPIO 32 (I2S0_SD)       │             │
│                                            │                │
│                                    ┌───────┴───────┐        │
│                                    ▼               ▼        │
│                              GPIO 25 (I2S1_DIN)  ◀── DIN    │
│                              GPIO 26 (I2S1_BCLK)  ◀── BCLK   │
│                              GPIO 27 (I2S1_LRCLK) ◀── LRCLK  │
└─────────────────────────────────────────────────────────────┘
```

**Why this works**: ESP32-S3 I2S0 and I2S1 are independent controllers. They can share the WS/LRCLK signal physically because:
- I2S0 (Rx) drives WS as **output** (master)
- I2S1 (Tx) receives LRCLK as **input** (slave to same clock)
- Both run at same sample rate (16kHz)
- **Crucial**: Configure I2S0 as master, I2S1 as slave to same WS

**Alternative if issues**: Use GPIO matrix to route I2S0_WS_OUT to both GPIO 25 and another pin for I2S1_LRCLK_IN.

### 2. I2C Bus Sharing: Display (0x3C) + MPR121 (0x5A)
- Both on GPIO 21/22 (I2C0)
- Different addresses - no conflict
- Use `i2c_cmd_link_create` for sequential transactions
- Add 4.7k pull-ups on SDA/SCL (on PCB)

### 3. SPI Bus: SD Card Only
- HSPI (SPI2_HOST) dedicated to SD
- No other SPI devices
- GPIO 5/18/19/23

### 4. Camera Pins (Future)
If camera added, these GPIOs become unavailable:
- 2,3,4,6,7,8,9,10,11,14,15
- **Impact**: GPIO 4 (Touch INT) conflicts with Camera D0
- **Solution**: Move Touch INT to another GPIO (e.g., GPIO 16) or use camera with different pinout

## Strapping Pins (Boot Configuration)

| GPIO | Default | Function | Our Usage | Constraint |
|------|---------|----------|-----------|------------|
| 0 | High | Boot mode | BOOT Button | Must be HIGH at boot |
| 45 | Low | USB PHY | Available | Keep LOW if not using USB OTG |
| 46 | Low | USB PHY | Available | Keep LOW if not using USB OTG |

**Our design**: GPIO 0 has pull-up + button to GND. Safe.

## Power Pins

| Pin | Voltage | Current | Connected To |
|-----|---------|---------|--------------|
| 3V3 | 3.3V | ~500mA | ESP32, Display, MPR121, Mic, SD |
| 5V | 5V | ~2A | Servos, Amplifier, Boost Output |
| GND | 0V | - | All grounds common |
| VBUS | 5V | - | USB Input → TP4056 |

## ADC Channels

| ADC | Channel | GPIO | Our Usage |
|-----|---------|------|-----------|
| ADC1 | 0 | 1 | Battery Voltage |
| ADC1 | 1 | 2 | Available |
| ADC1 | 2 | 3 | Available |
| ADC1 | 3 | 4 | Available |
| ADC1 | 4 | 5 | Available |
| ADC1 | 5 | 6 | Available |
| ADC1 | 6 | 7 | Available |
| ADC1 | 7 | 8 | Available |
| ADC1 | 8 | 9 | Available |
| ADC1 | 9 | 10 | Available |
| ADC2 | 0 | 11 | Available |
| ADC2 | 1 | 12 | Available |
| ADC2 | 2 | 13 | Available |
| ADC2 | 3 | 14 | Available |
| ADC2 | 4 | 15 | Available |
| ADC2 | 5 | 16 | Available |
| ADC2 | 6 | 17 | Available |
| ADC2 | 7 | 18 | Available |
| ADC2 | 8 | 19 | Available |
| ADC2 | 9 | 20 | Available |

**Note**: ADC2 cannot be used when WiFi is active. We only use ADC1_CH0 (GPIO 1).

## LEDC (PWM) Channels

| Timer | Channel | GPIO | Frequency | Resolution | Usage |
|-------|---------|------|-----------|------------|-------|
| 0 | 0 | 13 | 50Hz | 13-bit | Servo Yaw |
| 0 | 1 | 12 | 50Hz | 13-bit | Servo Pitch |
| 1 | 0 | - | - | - | Available |
| 1 | 1 | - | - | - | Available |
| 2 | 0 | - | - | - | Available |
| 2 | 1 | - | - | - | Available |
| 3 | 0 | - | - | - | Available |
| 3 | 1 | - | - | - | Available |

**Note**: All 4 timers × 2 channels = 8 channels per speed mode. We use Low Speed Mode.

## I2S Pin Mapping

### I2S0 (Microphone - Rx)
| Signal | GPIO | Direction | Notes |
|--------|------|-----------|-------|
| MCLK | - | - | Not used |
| BCLK | 33 | Out | Master clock |
| WS | 25 | Out | Frame sync (shared) |
| SD_IN | 32 | In | Mic data |
| SD_OUT | - | - | Not used |

### I2S1 (Amplifier - Tx)
| Signal | GPIO | Direction | Notes |
|--------|------|-----------|-------|
| MCLK | - | - | Not used |
| BCLK | 26 | Out | Bit clock |
| WS | 27 | In | Frame sync (from I2S0 WS via GPIO matrix) |
| SD_IN | - | - | Not used |
| SD_OUT | 25 | Out | Audio data (shared GPIO!) |

## Touch Sensor Mapping (MPR121)

| Electrode | GPIO (MPR121) | Physical Location | Function |
|-----------|---------------|-------------------|----------|
| 0 | E0 | Head Top | Pet/pat detection |
| 1 | E1 | Head Left | Left pet |
| 2 | E2 | Head Right | Right pet |
| 3 | E3 | Head Back | Back scratch |
| 4 | E4 | Chin | Chin scratch |
| 5 | E5 | Chest | Belly rub |
| 6 | E6 | Left Side | Side pet |
| 7 | E7 | Right Side | Side pet |
| 8 | E8 | Back | Back pet |
| 9 | E9 | Base Front | Tap to wake |
| 10 | E10 | Base Left | Unused |
| 11 | E11 | Base Right | Unused |

**Interrupt**: MPR121 INT → GPIO 4 (ESP32-S3)

## Available GPIOs for Expansion

After all assignments, these GPIOs remain free:
- **Output capable**: 16, 17, 20, 24, 28, 29, 30, 31, 45, 46, 47, 48
- **Input only**: 34, 35, 36, 37, 39, 40, 41, 42

**Suggested uses**:
- GPIO 16: Camera INT (if Touch INT moved)
- GPIO 17: Extra LED / Status
- GPIO 20: Expansion header
- GPIO 24: Expansion header
- GPIO 28-31: Extra servos / Motors
- GPIO 45-48: USB OTG (if needed)

## PCB Layout Guidelines

### Critical Traces
1. **I2S Clock (GPIO 33)**: Keep short, away from noisy traces
2. **I2S WS (GPIO 25)**: Shared - minimize stub length
3. **I2S Data (GPIO 32, 25)**: Differential pairs if possible
4. **SPI (GPIO 18,19,23)**: Matched lengths, 50Ω impedance
5. **I2C (GPIO 21,22)**: 4.7k pull-ups near ESP32
6. **Servo PWM (GPIO 12,13)**: Thick traces, decoupling at servo header

### Power
- **3.3V Plane**: Solid pour under ESP32
- **5V Plane**: Separate pour for servos/amp
- **Ferrite Beads**: Between 3.3V domains (ESP32 vs sensors)
- **Decoupling**: 10µF + 100nF at each IC power pin
- **Bulk**: 100µF + 10µF at power entry

### Ground
- Single solid ground plane
- No splits between analog/digital
- Stitching vias near connectors

## Connector Pinouts

### J1: Servo Yaw (3-pin JST-PH)
| Pin | Signal | Color |
|-----|--------|-------|
| 1 | GND | Brown/Black |
| 2 | 5V | Red |
| 3 | PWM (GPIO 13) | Orange/White |

### J2: Servo Pitch (3-pin JST-PH)
| Pin | Signal | Color |
|-----|--------|-------|
| 1 | GND | Brown/Black |
| 2 | 5V | Red |
| 3 | PWM (GPIO 12) | Orange/White |

### J3: Display (4-pin JST-PH)
| Pin | Signal | Color |
|-----|--------|-------|
| 1 | GND | Black |
| 2 | 3.3V | Red |
| 3 | SDA (GPIO 21) | Blue |
| 4 | SCL (GPIO 22) | Yellow |

### J4: Microphone (5-pin JST-PH)
| Pin | Signal | Color |
|-----|--------|-------|
| 1 | GND | Black |
| 2 | 3.3V | Red |
| 3 | SCK (GPIO 33) | Blue |
| 4 | WS (GPIO 25) | Yellow |
| 5 | SD (GPIO 32) | Green |

### J5: Amplifier (5-pin JST-PH)
| Pin | Signal | Color |
|-----|--------|-------|
| 1 | GND | Black |
| 2 | 5V | Red |
| 3 | BCLK (GPIO 26) | Blue |
| 4 | LRCLK (GPIO 27) | Yellow |
| 5 | DIN (GPIO 25) | Green |

### J6: Touch (6-pin JST-PH)
| Pin | Signal | Color |
|-----|--------|-------|
| 1 | GND | Black |
| 2 | 3.3V | Red |
| 3 | SDA (GPIO 21) | Blue |
| 4 | SCL (GPIO 22) | Yellow |
| 5 | INT (GPIO 4) | Green |
| 6 | ADDR (GND) | White |

### J7: SD Card (8-pin JST-PH or microSD slot)
| Pin | Signal |
|-----|--------|
| 1 | CS (GPIO 5) |
| 2 | SCK (GPIO 18) |
| 3 | MISO (GPIO 19) |
| 4 | MOSI (GPIO 23) |
| 5 | 3.3V |
| 6 | GND |
| 7 | CD (Card Detect) |
| 8 | WP (Write Protect) |

### J8: Battery (2-pin JST-PH)
| Pin | Signal |
|-----|--------|
| 1 | BAT+ (to TP4056 B+) |
| 2 | BAT- (to TP4056 B-) |

### J9: USB/Charge (USB-C)
| Pin | Signal |
|-----|--------|
| VBUS | 5V Input |
| D- | USB Data - |
| D+ | USB Data + |
| GND | Ground |
| CC1 | Config (5.1k to GND) |
| CC2 | Config (5.1k to GND) |

---

*Last Updated: 2026-01-15 | Hardware v1.0 | Firmware v0.1.0*