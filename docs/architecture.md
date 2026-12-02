# Architecture Documentation

## System Overview

The Desktop Pet Robot is a modular embedded system built around the ESP32-S3 microcontroller, featuring real-time audio processing, servo control, display animation, and on-device AI inference.

## High-Level Architecture

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                        DESKTOP PET ROBOT SYSTEM                             │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                             │
│  ┌──────────────┐    ┌──────────────┐    ┌──────────────┐    ┌──────────┐  │
│  │   SENSORS    │    │  PROCESSING  │    │   ACTUATORS  │    │  STORAGE │  │
│  │              │    │   (ESP32-S3) │    │              │    │          │  │
│  │ ┌──────────┐ │    │              │    │ ┌──────────┐ │    │ ┌──────┐ │  │
│  │ │ Mic I2S  │─┼───▶│  CORE 0      │    │ │Servo Yaw │◀┼────┼▶│ SD   │ │  │
│  │ │ (INMP441)│ │    │ ┌──────────┐ │    │ │(LEDC)    │ │    │ │Card  │ │  │
│  │ └──────────┘ │    │ │Audio     │ │    │ └──────────┘ │    │ │(SPI) │ │  │
│  │ ┌──────────┐ │    │ │Capture   │ │    │ ┌──────────┐ │    │ └──────┘ │  │
│  │ │ Touch    │─┼───▶│ │VAD       │ │    │ │Servo     │◀┼────┼──────────┘  │
│  │ │ (MPR121) │ │    │ │Wake Word │ │    │ │Pitch     │ │    │            │  │
│  │ └──────────┘ │    │ └──────────┘ │    │ └──────────┘ │    │            │  │
│  │ ┌──────────┐ │    │ ┌──────────┐ │    │ ┌──────────┐ │    │            │  │
│  │ │ Battery  │─┼───▶│ │AI        │ │    │ │Display   │◀┼────┼──────────┐  │
│  │ │ ADC      │ │    │ │Inference │ │    │ │(SSD1306) │ │    │            │  │
│  │ └──────────┘ │    │ └──────────┘ │    │ └──────────┘ │    │            │  │
│  └──────────────┘    │ ┌──────────┐ │    │ ┌──────────┐ │    │            │  │
│                      │ │Servo     │ │    │ │Amp I2S   │◀┼────┼────────────┘  │
│                      │ │Control   │ │    │ │(MAX98357A)│   │              │  │
│                      │ └──────────┘ │    │ └──────────┘   │              │  │
│                      │ ┌──────────┐ │    └────────────────┘              │  │
│                      │ │Display   │ │                                    │  │
│                      │ │Animation │ │                                    │  │
│                      │ └──────────┘ │                                    │  │
│                      │ ┌──────────┐ │    ┌──────────────┐                │  │
│                      │ │Touch     │ │    │  POWER MGMT  │                │  │
│                      │ │Handler   │ │    │              │                │  │
│                      │ └──────────┘ │    │ ┌──────────┐ │                │  │
│                      └──────────────┘    │ │ Battery  │ │                │  │
│                                           │ │ Monitor  │ │                │  │
│                                           │ │ Deep     │ │                │  │
│                                           │ │ Sleep    │ │                │  │
│                                           │ │ Wake Src │ │                │  │
│                                           │ └──────────┘ │                │  │
│                                           └──────────────┘                │  │
└─────────────────────────────────────────────────────────────────────────────┘
```

## Core 0 vs Core 1 Task Allocation

### Core 0 (Protocol CPU) - Real-time Audio & AI
| Task | Priority | Period | Description |
|------|----------|--------|-------------|
| `audio_capture` | 5 (High) | 10ms | I2S RX → Ring Buffer → VAD |
| `audio_playback` | 5 (High) | 10ms | Ring Buffer → I2S TX |
| `ai_inference` | 5 (High) | Event | Wake Word → STT → LLM → TTS |
| `power_mgmt` | 1 (Low) | 30s | Battery, sleep, wake |

### Core 1 (Application CPU) - I/O & Control
| Task | Priority | Period | Description |
|------|----------|--------|-------------|
| `servos` | 4 (Med-High) | 20ms | PID position control |
| `display` | 3 (Med) | 50ms | Eye animations, UI |
| `touch` | 2 (Low) | 50ms | MPR121 polling |
| `sd_logger` | 1 (Low) | 1s | Async log writes |

## Memory Map (ESP32-S3 N16R8)

```
Flash (16MB)
├── 0x00000 - 0x008FFF  Bootloader (36KB)
├── 0x009000 - 0x00FFFF Partition Table (4KB)
├── 0x010000 - 0x18FFFF Factory App (1.5MB)
├── 0x190000 - 0xFFFFFF Storage Partition (~14MB) → LittleFS
│   ├── /models/           AI model binaries
│   ├── /memories/         Daily interaction logs
│   ├── /learned/          User facts & preferences
│   ├── /logs/             System logs
│   └── /config/           Personality, schedule

Internal SRAM (512KB)
├── .data/.bss           ~100KB
├── FreeRTOS heap        ~200KB
├── Task stacks          ~150KB
└── DMA buffers          ~64KB

PSRAM (8MB) - CRITICAL FOR AI
├── Audio ring buffers   ~256KB
├── Whisper.cpp model    ~40MB (tiny)
├── Llama.cpp model      ~1.2GB (Gemma-2B-Q4)
├── Piper TTS model      ~30MB
├── Frame buffers        ~512KB
└── Free heap            ~6.5GB
```

## Communication Patterns

### FreeRTOS Queues (Command/Control)
```c
// pet_cmd_queue: High-level commands between tasks
typedef enum {
    PET_CMD_LOOK_AT,
    PET_CMD_MOVE_SERVO,
    PET_CMD_PLAY_SOUND,
    PET_CMD_SPEAK,
    PET_CMD_SHOW_EMOTION,
    PET_CMD_SET_EYE_PATTERN,
    PET_CMD_SLEEP,
    PET_CMD_WAKE,
} pet_command_type_t;
```

### Event Groups (State Synchronization)
```c
// pet_state_events: Global state bits
#define PET_EVENT_BIT_VOICE_DETECTED    (1 << 0)
#define PET_EVENT_BIT_WAKE_WORD         (1 << 1)
#define PET_EVENT_BIT_TOUCH_EVENT       (1 << 2)
#define PET_EVENT_BIT_FACE_DETECTED     (1 << 3)
#define PET_EVENT_BIT_STT_READY         (1 << 4)
#define PET_EVENT_BIT_LLM_READY         (1 << 5)
#define PET_EVENT_BIT_TTS_READY         (1 << 6)
#define PET_EVENT_BIT_AUDIO_PLAYING     (1 << 7)
#define PET_EVENT_BIT_SERVO_MOVING      (1 << 8)
#define PET_EVENT_BIT_BATTERY_LOW       (1 << 9)
#define PET_EVENT_BIT_BATTERY_CRITICAL  (1 << 10)
#define PET_EVENT_BIT_SD_READY          (1 << 11)
#define PET_EVENT_BIT_WIFI_CONNECTED    (1 << 12)
#define PET_EVENT_BIT_OTA_UPDATE        (1 << 13)
#define PET_EVENT_BIT_ERROR             (1 << 14)
#define PET_EVENT_BIT_SHUTDOWN          (1 << 15)
```

### Ring Buffers (Streaming Data)
```c
// pet_audio_capture_ringbuf: PCM audio from mic → AI
// pet_audio_playback_ringbuf: PCM audio from TTS → Amp
// Size: 32KB each (2 seconds at 16kHz 16-bit mono)
```

## State Machine

```
                    ┌─────────────┐
                    │  SLEEPING   │
                    │ (Deep Sleep)│
                    └──────┬──────┘
                           │ Wake: Touch/Voice/Timer
                           ▼
                    ┌─────────────┐
                    │   WAKING    │──▶ Init peripherals, play startup sound
                    └──────┬──────┘
                           ▼
                    ┌─────────────┐
                    │    IDLE     │◀────────────────────────────┐
                    │ (Animations)│                             │
                    └──────┬──────┘                             │
                           │                                    │
              ┌────────────┼────────────┐                       │
              ▼            ▼            ▼                       │
       ┌────────────┐ ┌──────────┐ ┌──────────┐                │
       │ LISTENING  │ │TRACKING  │ │ TOUCH    │                │
       │ (VAD Active)│ │(Follow)  │ │(Petting) │                │
       └─────┬──────┘ └────┬─────┘ └────┬─────┘                │
             │             │           │                        │
             ▼             ▼           ▼                        │
       ┌─────────────────────────────────┐                      │
       │       PROCESSING (AI)           │                      │
       │  STT → Intent → LLM → TTS       │                      │
       └──────────────┬──────────────────┘                      │
                      │                                         │
           ┌──────────┴──────────┐                              │
           ▼                     ▼                              │
      ┌─────────┐           ┌─────────┐                         │
      │ SPEAKING│           │ ACTION  │                         │
      │ (TTS)   │           │(Move/Exp)│                        │
      └────┬────┘           └────┬────┘                         │
           │                     │                              │
           └──────────┬──────────┘                              │
                      ▼                                         │
                 ┌─────────┐                                    │
                 │  IDLE   │────────────────────────────────────┘
                 └─────────┘
```

## AI Pipeline Details

### Phase 1: Hybrid (On-device Wake Word, Cloud STT/LLM/TTS)
```
[Mic] → [VAD] → [Wake Word] → [WebSocket] → [Server: Whisper → LLM → Piper] → [Audio Out]
```
- Wake Word: TFLite Micro (~50KB, <50ms)
- VAD: WebRTC VAD (built-in)
- Network: WebSocket to local server
- Latency: 1-3s total

### Phase 2: STT On-device
```
[Mic] → [VAD] → [Wake Word] → [Whisper.cpp] → [WebSocket] → [Server: LLM → Piper] → [Audio Out]
```
- Whisper.cpp tiny: ~40MB RAM, 1-3s latency
- Still uses cloud for LLM/TTS

### Phase 3: LLM On-device
```
[Mic] → [VAD] → [Wake Word] → [Whisper.cpp] → [Llama.cpp] → [Piper] → [Audio Out]
```
- Llama.cpp Gemma-2B-Q4: ~1.2GB RAM, 2-5s latency
- Fully offline

### Phase 4: TTS On-device
```
[Mic] → [VAD] → [Wake Word] → [Whisper.cpp] → [Llama.cpp] → [Piper/ESP-TTS] → [Audio Out]
```
- 100% on-device

## Power Management

### Power Domains
| Domain | Components | Control |
|--------|------------|---------|
| Always On | ESP32-S3 RTC, MPR121 INT, Battery ADC | N/A |
| Main 3.3V | ESP32-S3, Display, MPR121, SD, Mic | LDO Enable |
| Servo 5V | 2x DS3218 | MOSFET + GPIO |
| Amp 5V | MAX98357A | MOSFET + GPIO |
| Charge | TP4056 | USB Detect |

### Sleep Modes
| Mode | Current | Wake Sources | Resume Time |
|------|---------|--------------|-------------|
| Active | 150-300mA | N/A | N/A |
| Light Sleep | 5-10mA | GPIO, Timer, Touch | <1ms |
| Deep Sleep | 50-100µA | GPIO (Touch), Timer, ULP | ~500ms |

### Battery Life Estimates (3000mAh 18650)
| Usage Pattern | Active Time | Sleep Time | Est. Life |
|---------------|-------------|------------|-----------|
| Always Active | 100% | 0% | 10-20 hours |
| Interactive | 30% | 70% (Light) | 2-3 days |
| Occasional | 10% | 90% (Deep) | 1-2 weeks |
| Display Only | 5% | 95% (Deep) | 3-4 weeks |

## Error Handling & Recovery

### Watchdog Strategy
- **Task Watchdog**: 30s timeout on all tasks
- **Interrupt Watchdog**: 300ms timeout
- **Panic Handler**: Log to SD, blink error code, reboot

### Error Codes (Blink Patterns)
| Blinks | Error | Action |
|--------|-------|--------|
| 1 | SD Card Failed | Retry mount, continue without logging |
| 2 | Display Failed | Continue headless |
| 3 | Audio Failed | Disable voice, keep touch |
| 4 | Servo Failed | Freeze position, continue |
| 5 | Touch Failed | Disable touch |
| 6 | AI Model Missing | Enter config mode |
| 7 | Battery Critical | Emergency shutdown |
| 8 | WiFi/Server Failed | Retry, fallback to offline |
| Continuous | Fatal | Deep sleep forever |

## Performance Targets

| Metric | Target | Measurement |
|--------|--------|-------------|
| Boot to Ready | <3s | Power-on → IDLE state |
| Wake Word Latency | <100ms | Audio → Event |
| VAD Latency | <20ms | Frame → Decision |
| STT Latency (Phase 2) | <3s | Speech → Text |
| LLM Latency (Phase 3) | <5s | Prompt → Response |
| TTS Latency | <500ms | Text → First Audio |
| Servo Move 90° | <500ms | Command → Position |
| Display Refresh | 20 FPS | Frame time <50ms |
| Touch Response | <100ms | Touch → Event |
| Deep Sleep Current | <100µA | Multimeter |
| OTA Update | <30s | Full firmware |

## Testing Strategy

### Unit Tests (Host)
- Driver logic (mocked hardware)
- State machine transitions
- Memory management
- JSON parsing

### Integration Tests (Target)
- Peripheral bring-up
- Audio loopback
- Servo calibration
- Sleep/wake cycles
- SD card stress

### System Tests
- 24h continuous operation
- Battery drain profiles
- EMI/ESD resilience
- Thermal cycling
- Drop test (mechanical)

## Future Expansion

### Camera (ESP32-S3 + ESP-DL)
- Add OV2640/OV5640 camera module
- Face detection → tracking
- Person recognition → personalized greetings
- Gesture recognition → new interactions

### Wireless
- ESP-NOW for robot-to-robot communication
- Bluetooth LE for phone app
- WiFi for cloud sync

### Sensors
- IMU (MPU6050) for orientation/fall detection
- Distance sensor (VL53L0X) for proximity
- Environmental (BME280) for context

### Mechanical
- Tail servo for expression
- Ear servos for emotion
- Base wheels for mobility