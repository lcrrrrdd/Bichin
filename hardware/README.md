# Hardware Design

This directory contains all hardware design files for the Desktop Pet Robot.

## Directory Structure

```
hardware/
├── kicad/              # KiCad EDA project files
│   ├── schematic.kicad_sch
│   ├── pcb.kicad_pcb
│   ├── bom.csv
│   ├── desktop-pet.kicad_pro
│   ├── desktop-pet.kicad_sch
│   ├── desktop-pet.kicad_pcb
│   ├── sym/            # Custom symbols
│   │   └── pet_robot.kicad_sym
│   ├── fp/             # Custom footprints
│   │   └── pet_robot.pretty/
│   └── 3d/             # 3D models for KiCad
│       ├── esp32-s3-devkitc-1.step
│       ├── ssd1306.step
│       ├── servo-ds3218.step
│       ├── max98357a.step
│       ├── inmp441.step
│       ├── mpr121.step
│       └── microsd-slot.step
├── 3d/                 # 3D printable parts (STL/STEP)
│   ├── head/
│   │   ├── head_main.stl
│   │   ├── head_face.stl
│   │   ├── eye_lens.stl
│   │   └── head_assembly.step
│   ├── neck/
│   │   ├── neck_upper.stl
│   │   ├── neck_lower.stl
│   │   ├── servo_mount_pitch.stl
│   │   └── neck_assembly.step
│   ├── base/
│   │   ├── base_main.stl
│   │   ├── base_bottom.stl
│   │   ├── servo_mount_yaw.stl
│   │   ├── electronics_tray.stl
│   │   ├── battery_holder.stl
│   │   └── base_assembly.step
│   ├── electronics/
│   │   ├── pcb_mount.stl
│   │   ├── display_mount.stl
│   │   ├── mic_mount.stl
│   │   ├── speaker_mount.stl
│   │   └── touch_pads.stl
│   └── assembly/
│       ├── full_assembly.step
│       └── exploded_view.step
├── mechanical/
│   ├── fasteners.csv
│   ├── wiring_diagram.pdf
│   └── assembly_guide.md
└── bom/
    ├── bom.csv
    ├── bom_digikey.csv
    ├── bom_mouser.csv
    └── bom_lcsc.csv
```

## KiCad Project

### Schematic Sheets
1. **Main** - ESP32-S3, power, reset, boot
2. **Display** - SSD1306 I2C
3. **Audio** - INMP441 (I2S mic) + MAX98357A (I2S amp)
4. **Servos** - 2x DS3218 with LEDC drivers
5. **Touch** - MPR121 I2C capacitive touch
6. **Storage** - MicroSD SPI
6. **Power** - 18650, TP4056, 5V boost, 3.3V LDO
7. **Expansion** - Camera connector, extra GPIOs

### Key Design Decisions

| Decision | Rationale |
|----------|-----------|
| ESP32-S3 N16R8 | 8MB PSRAM required for AI models |
| Separate I2S for Mic (I2S0) and Amp (I2S1) | Avoids WS sharing conflicts |
| MPR121 over native touch | More reliable, 12 channels, interrupt support |
| LittleFS on SD | Wear leveling, power-loss resilient |
| DS3218 servos | Metal gear, position feedback, high torque |
| 18650 + TP4056 | Standard, replaceable, safe charging |

### Pin Assignments (Locked)

| Function | GPIO | Notes |
|----------|------|-------|
| I2C SDA | 21 | Display + MPR121 |
| I2C SCL | 22 | Display + MPR121 |
| Servo Yaw PWM | 13 | LEDC CH0 |
| Servo Pitch PWM | 12 | LEDC CH1 |
| Mic I2S SCK | 33 | I2S0 |
| Mic I2S WS | 25 | I2S0 (shared with Amp DIN) |
| Mic I2S SD | 32 | I2S0 |
| Amp I2S BCLK | 26 | I2S1 |
| Amp I2S LRCLK | 27 | I2S1 |
| Amp I2S DIN | 25 | I2S1 (shared with Mic WS) |
| SD CS | 5 | SPI |
| SD SCK | 18 | SPI |
| SD MISO | 19 | SPI |
| SD MOSI | 23 | SPI |
| Touch INT | 4 | GPIO interrupt |
| Battery ADC | 1 | ADC1_CH0 |
| Status LED | 38 | Built-in RGB |

## 3D Printed Parts

### Print Settings (Recommended)
- **Material**: PETG (heat resistant) or PLA+ for base
- **Layer Height**: 0.2mm
- **Infill**: 30% (structural), 15% (covers)
- **Supports**: Tree supports for overhangs
- **Bed Temp**: 70°C (PETG) / 60°C (PLA)
- **Nozzle Temp**: 240°C (PETG) / 210°C (PLA)

### Parts List

| Part | Qty | Material | Print Time | Notes |
|------|-----|----------|------------|-------|
| head_main | 1 | PETG White | ~4h | Main head shell |
| head_face | 1 | PETG Transparent | ~2h | Face plate for display |
| eye_lens | 2 | PETG Clear | ~30m | Optional diffuser |
| neck_upper | 1 | PETG | ~2h | Upper neck segment |
| neck_lower | 1 | PETG | ~2h | Lower neck segment |
| servo_mount_pitch | 1 | PETG | ~1h | Pitch servo bracket |
| base_main | 1 | PETG | ~5h | Main base body |
| base_bottom | 1 | PETG | ~2h | Removable bottom |
| servo_mount_yaw | 1 | PETG | ~1h | Yaw servo bracket |
| electronics_tray | 1 | PETG | ~2h | PCB mounting tray |
| battery_holder | 1 | PETG | ~1h | 18650 holder |
| pcb_mount | 1 | PLA | ~1h | PCB standoffs |
| display_mount | 1 | PLA | ~30m | SSD1306 mount |
| mic_mount | 1 | PLA | ~20m | INMP441 mount |
| speaker_mount | 1 | PLA | ~30m | Speaker grill |
| touch_pads | 12 | TPU/Flexible | ~1h | Capacitive touch pads |

### Assembly Order
1. Print all parts
2. Assemble yaw servo → base
3. Assemble pitch servo → neck_lower
4. Connect neck_upper → neck_lower
5. Mount head → neck_upper
6. Install electronics in tray
7. Mount tray in base
8. Route wires through neck
9. Install display, mic, speaker, touch pads
10. Connect battery, test

## Bill of Materials (BOM)

See `bom/bom.csv` for complete list with part numbers, suppliers, and prices.

### Critical Components

| Ref | Part | Manufacturer | Supplier | Qty |
|-----|------|--------------|----------|-----|
| U1 | ESP32-S3-DevKitC-1-N16R8 | Espressif | LCSC/DigiKey | 1 |
| U2 | SSD1306 128x64 I2C | Generic | LCSC/Amazon | 1 |
| U3 | DS3218 Servo | Feetech | Amazon/RC shops | 2 |
| U4 | INMP441 Mic | TDK/Invensense | LCSC/DigiKey | 1 |
| U5 | MAX98357A Amp | Maxim | LCSC/DigiKey | 1 |
| U6 | MPR121 Touch | NXP | LCSC/DigiKey | 1 |
| U7 | MicroSD Slot | Generic | LCSC/Amazon | 1 |
| BAT1 | 18650 3000mAh | Samsung/LG | NKON/Batteries | 1 |
| U8 | TP4056 Charger | Generic | LCSC/Amazon | 1 |
| U9 | MT3608 Boost | Generic | LCSC/Amazon | 1 |
| SPK1 | Speaker 4Ω 3W | Generic | LCSC/Amazon | 1 |

## Manufacturing

### PCB
- **Layers**: 4-layer (Signal, GND, PWR, Signal)
- **Material**: FR4, 1.6mm
- **Min Trace/Space**: 0.15mm / 0.15mm
- **Min Via**: 0.3mm
- **Finish**: ENIG (for reliability)
- **Panel**: 2x or 4x for assembly

### Assembly
- **Stencil**: Laser-cut stainless steel
- **Solder Paste**: Sn63/Pb37 or SAC305
- **Reflow**: Standard lead-free profile
- **Hand solder**: ESP32 module, connectors, through-hole

## Testing

### Bring-up Checklist
- [ ] 3.3V rail: 3.3V ±50mV, <50mV ripple
- [ ] 5V rail: 5.0V ±100mV, <100mV ripple
- [ ] ESP32 boots, serial console works
- [ ] I2C scan finds SSD1306 (0x3C) and MPR121 (0x5A)
- [ ] SPI SD card mounts
- [ ] I2S mic captures audio (check with scope)
- [ ] I2S amp plays test tone
- [ ] Servos move smoothly through full range
- [ ] Touch pads register touches
- [ ] Battery charges, ADC reads correctly
- [ ] Deep sleep + wake works

## Documentation

- `mechanical/assembly_guide.md` - Step-by-step assembly with photos
- `mechanical/wiring_diagram.pdf` - Wire routing and connections
- `mechanical/fasteners.csv` - Screws, nuts, heat-set inserts

## Version History

| Version | Date | Changes |
|---------|------|---------|
| 1.0 | 2026-01 | Initial design |
| 1.1 | 2026-02 | Added camera expansion, fixed I2S pin sharing |

---

*Hardware design files are in KiCad 7.0+ format. Open `hardware/kicad/desktop-pet.kicad_pro` to start.*