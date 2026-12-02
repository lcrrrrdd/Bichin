# 🤖 Desktop Pet Robot

> Um robô pet de mesa inteligente com ESP32-S3, interação por voz e toque, expressões faciais em OLED, e IA local.

[![ESP32-S3](https://img.shields.io/badge/MCU-ESP32--S3-green)](https://www.espressif.com/en/products/socs/esp32-s3)
[![ESP-IDF](https://img.shields.io/badge/Framework-ESP--IDF-v5.0+-orange)](https://docs.espressif.com/projects/esp-idf/)
[![License](https://img.shields.io/badge/License-MIT-blue)](LICENSE)

## 📋 Visão Geral

Robô pet desktop com:
- **Cabeça articulada**: 2 servos (yaw + pitch) para rastreamento visual/sonoro
- **Display SSD1306 128x64**: "Olhos" animados com expressões emocionais
- **Interação multimodal**: Wake word + comandos de voz + sensores de toque capacitivo
- **IA Local**: Wake word (TFLite), STT (whisper.cpp), LLM (llama.cpp), TTS (Piper) — tudo no device
- **Memória persistente**: LittleFS no SD Card para personalidade, memórias e aprendizado
- **Modo autônomo**: Bateria 18650 + deep sleep + wake por toque/voz
- **Expansão futura**: Câmera (ESP32-S3 + ESP-DL) para detecção facial

---

## 🛠 Hardware

### Lista de Materiais (BOM)

| Componente | Modelo Recomendado | Qtd | Preço Estimado (BR) |
|------------|-------------------|-----|---------------------|
| **MCU** | ESP32-S3 DevKitC-1 N16R8 (16MB Flash, 8MB PSRAM) | 1 | R$ 60-90 |
| **Display** | SSD1306 128x64 I2C | 1 | R$ 15-25 |
| **Servo Base (Yaw)** | DS3218 20kg·cm (metal gear, feedback) | 1 | R$ 60-80 |
| **Servo Pescoço (Pitch)** | DS3218 20kg·cm | 1 | R$ 60-80 |
| **Microfone I2S** | INMP441 ou ICS-43434 (PDM/PCM digital) | 1 | R$ 15-30 |
| **Amplificador + Speaker** | MAX98357A I2S 3W + Alto-falante 4Ω 3W | 1 | R$ 25-40 |
| **Touch Capacitivo** | MPR121 (I2C, 12 canais) | 1 | R$ 15-25 |
| **SD Card** | MicroSD + Breakout SPI | 1 | R$ 10-20 |
| **Bateria** | 18650 3.7V 3000mAh + TP4056 + Boost 5V | 1 | R$ 30-50 |
| **Estrutura** | Impressão 3D / Acrílico 3mm / Madeira | - | R$ 50-150 |

> ⚠️ **Nota**: Microfone USB de PC **não funciona** no ESP32. Use microfone I2S digital (INMP441) ou analógico (MAX9814).

### Pinout (ESP32-S3 DevKitC-1)

| Função | Pino | Protocolo | Observações |
|--------|------|-----------|-------------|
| SSD1306 SDA | GPIO 21 | I2C | Compartilhado com MPR121 |
| SSD1306 SCL | GPIO 22 | I2C | Compartilhado com MPR121 |
| Servo Yaw (PWM) | GPIO 13 | LEDC | 50Hz |
| Servo Pitch (PWM) | GPIO 12 | LEDC | 50Hz |
| Mic I2S SCK | GPIO 33 | I2S0 | INMP441 |
| Mic I2S WS | GPIO 25 | I2S0 | Compartilhado com AMP WS |
| Mic I2S SD | GPIO 32 | I2S0 | |
| Amp I2S BCLK | GPIO 26 | I2S1 | MAX98357A |
| Amp I2S LRCLK | GPIO 27 | I2S1 | |
| Amp I2S DIN | GPIO 25 | I2S1 | Compartilhado com Mic WS |
| SD Card CS | GPIO 5 | SPI (HSPI) | |
| SD Card SCK | GPIO 18 | SPI | |
| SD Card MISO | GPIO 19 | SPI | |
| SD Card MOSI | GPIO 23 | SPI | |
| MPR121 INT | GPIO 4 | GPIO | Interrupção touch |
| Bateria ADC | GPIO 1 | ADC1_CH0 | Divisor de tensão |
| LED Status | GPIO 38 | GPIO | Built-in RGB (S3) |

> **Conflito I2S**: Mic e Amp compartilham WS (GPIO 25). Solução: usar I2S0 para mic (Rx) e I2S1 para amp (Tx), ambos no mesmo WS — funciona no ESP32-S3.

---

## 🏗 Arquitetura de Software

### Stack Tecnológica
- **Framework**: ESP-IDF v5.x (FreeRTOS nativo)
- **Linguagem**: C/C++ (com CMake)
- **Display**: U8g2 (SSD1306)
- **Áudio**: ESP-IDF I2S driver + WebRTC VAD
- **IA**: TFLite Micro, whisper.cpp, llama.cpp, Piper TTS
- **Storage**: LittleFS (mais robusto que FatFS para power loss)
- **Touch**: Driver MPR121 custom via I2C

### Tasks FreeRTOS

| Task | Prioridade | Core | Descrição |
|------|------------|------|-----------|
| `audio_capture_task` | 5 (High) | 0 | I2S Rx → Ring Buffer → VAD / Wake Word |
| `audio_playback_task` | 5 (High) | 0 | I2S Tx ← Ring Buffer (TTS / sons) |
| `servo_task` | 4 | 1 | Controle PID suave, tracking, animações |
| `display_task` | 3 | 1 | Olhos animados, UI, expressões emocionais |
| `touch_task` | 2 | 1 | Polling MPR121 → Eventos (tap, hold, swipe) |
| `ai_inference_task` | 5 | 0 | Pipeline: Wake Word → STT → Intent/LLM → TTS |
| `sd_logger_task` | 1 | 1 | Escrita assíncrona logs, memórias, config |
| `power_mgmt_task` | 1 | 0 | Monitor bateria, deep sleep, wake sources |

### Comunicação Inter-Task
- **FreeRTOS Queues**: Comandos alto nível (`PetCommand_t`: `LOOK_AT`, `PLAY_SOUND`, `SHOW_EMOTION`, `SPEAK`)
- **Event Groups**: Estado global (`PET_STATE_SLEEPING`, `LISTENING`, `THINKING`, `SPEAKING`, `TRACKING`)
- **Ring Buffers**: Áudio PCM 16kHz mono entre capture ↔ inference ↔ playback

---

## 🧠 Pipeline de IA (On-Device)

```
┌─────────┐    ┌──────────────┐    ┌──────────┐    ┌─────────────┐    ┌─────────┐
│ Mic I2S │───▶│ VAD + Wake   │───▶│  STT     │───▶│  Intent /   │───▶│  TTS    │
│ 16kHz   │    │ Word (TFLite)│    │whisper.cpp│   │  LLM        │    │ (Piper) │
└─────────┘    └──────────────┘    └──────────┘    └─────────────┘    └────┬────┘
                                                                          │
                                                                          ▼
                                                                ┌─────────────────┐
                                                                │ Speaker I2S     │
                                                                │ (MAX98357A)     │
                                                                └─────────────────┘
```

### Modelos (ESP32-S3 com 8MB PSRAM)

| Função | Modelo | Tamanho | RAM | Latência | Status |
|--------|--------|---------|-----|----------|--------|
| Wake Word | TFLite Micro (custom "Ei Pet") | ~50 KB | < 100 KB | < 50 ms | ✅ Fase 1 |
| VAD | WebRTC VAD (built-in) | ~10 KB | < 5 KB | < 10 ms | ✅ Fase 1 |
| STT | whisper.cpp (tiny.pt) | ~75 MB | ~40 MB | 1-3 s | 🔄 Fase 2 |
| LLM/Intent | llama.cpp (Gemma-2B-Q4_K_M / SmolLM-360M) | ~1.5 GB | ~1.2 GB | 2-5 s | 🔄 Fase 3 |
| TTS | Piper (voice pt_BR) | ~50 MB | ~30 MB | 200-500 ms | ✅ Fase 1 |

### Estratégia de Fases

| Fase | Descrição | Arquitetura |
|------|-----------|-------------|
| **1** | Wake Word local + STT/LLM/TTS na nuvem | ESP32-S3 → WebSocket → Servidor (Whisper + Ollama + Piper) |
| **2** | STT local (whisper.cpp) | On-device STT, LLM/TTS ainda na nuvem |
| **3** | LLM local (llama.cpp quantizado) | Totalmente offline, só TTS pode ficar na nuvem |
| **4** | TTS local (Piper/ESP-TTS) | 100% on-device |

---

## 🎭 Comportamentos & Máquina de Estados

```mermaid
stateDiagram-v2
    [*] --> SLEEPING: Power on
    SLEEPING --> IDLE: Wake (touch/voice/timer)
    IDLE --> LISTENING: Voice activity detected
    IDLE --> TRACKING: Face/sound detected
    LISTENING --> PROCESSING: Wake word triggered
    TRACKING --> PROCESSING: Target acquired + voice
    PROCESSING --> SPEAKING: TTS ready
    PROCESSING --> ACTION: Move servos / express
    SPEAKING --> IDLE: TTS done
    ACTION --> IDLE: Animation done
    IDLE --> SLEEPING: Timeout / "dormir" command
```

### Personalidade & Memória (LittleFS no SD)

```
sdcard/
├── personality.json      # Traços, nome, humor base, preferências
├── schedule.json         # Rotinas diárias (acordar, dormir, check-ins)
├── memories/
│   ├── 2026-01-15.json   # Log do dia: interações, emoções, fatos aprendidos
│   └── ...
├── learned/
│   ├── user_facts.json   # Nome do dono, gostos, rotinas, aniversários
│   └── preferences.json  # Tópicos favoritos, tom de voz preferido
└── logs/
    └── system.log        # Debug, erros, métricas de performance
```

---

## 📁 Estrutura do Repositório

```
desktop-pet-robot/
├── firmware/                    # ESP-IDF Project
│   ├── main/
│   │   ├── tasks/               # FreeRTOS tasks
│   │   │   ├── task_audio_capture.c
│   │   │   ├── task_audio_playback.c
│   │   │   ├── task_servos.c
│   │   │   ├── task_display.c
│   │   │   ├── task_touch.c
│   │   │   ├── task_ai_inference.c
│   │   │   ├── task_sd_logger.c
│   │   │   └── task_power_mgmt.c
│   │   ├── drivers/             # Drivers de hardware
│   │   │   ├── drv_ssd1306.c
│   │   │   ├── drv_servo.c
│   │   │   ├── drv_i2s_mic.c
│   │   │   ├── drv_i2s_amp.c
│   │   │   ├── drv_mpr121.c
│   │   │   └── drv_sdcard.c
│   │   ├── ai/                  # Pipeline de IA
│   │   │   ├── wake_word.c
│   │   │   ├── vad.c
│   │   │   ├── stt_whisper.c
│   │   │   ├── llm_llama.cpp
│   │   │   └── tts_piper.c
│   │   ├── behaviors/           # Máquina de estados + personalidade
│   │   │   ├── state_machine.c
│   │   │   ├── personality.c
│   │   │   ├── tracking.c
│   │   │   └── expressions.c
│   │   ├── storage/             # LittleFS + logging
│   │   │   ├── fs_manager.c
│   │   │   ├── memory_store.c
│   │   │   └── logger.c
│   │   ├── main.c               # Entry point, task creation
│   │   ├── pet_config.h         # Configuração centralizada
│   │   └── pet_types.h          # Structs compartilhadas
│   ├── components/              # Componentes ESP-IDF customizados
│   ├── models/                  # Modelos binários (não versionados)
│   │   ├── wake_word.tflite
│   │   ├── whisper_tiny.bin
│   │   ├── gemma_2b_q4.bin
│   │   └── piper_pt_br.onnx
│   ├── CMakeLists.txt
│   ├── sdkconfig.defaults
│   └── partitions.csv
├── hardware/
│   ├── kicad/                   # Esquemático + PCB
│   │   ├── schematic.kicad_sch
│   │   ├── pcb.kicad_pcb
│   │   └── bom.csv
│   └── 3d/                      # STLs para impressão 3D
│       ├── head.stl
│       ├── base.stl
│       ├── neck.stl
│       └── electronics_tray.stl
├── server/                      # Servidor local opcional (Fase 1)
│   ├── docker-compose.yml
│   ├── whisper-api/             # FastAPI + whisper.cpp
│   ├── llm-api/                 # Ollama / llama.cpp server
│   └── tts-api/                 # Piper TTS server
├── docs/
│   ├── architecture.md
│   ├── pinout.md
│   ├── ai_pipeline.md
│   ├── training_wake_word.md
│   └── assembly_guide.md
├── .gitignore
├── LICENSE
└── README.md
```

---

## 🚀 Como Começar

### Pré-requisitos
- ESP-IDF v5.1+ instalado (`idf.py --version`)
- Python 3.10+
- Git
- (Opcional) Docker para servidor local

### Build do Firmware

```bash
cd firmware

# Configurar target (ESP32-S3)
idf.py set-target esp32s3

# Configurar opções (menuconfig)
idf.py menuconfig
# -> Component config -> ESP32-S3-specific -> Enable PSRAM
# -> Partition Table -> Custom -> partitions.csv

# Build
idf.py build

# Flash
idf.py -p /dev/ttyUSB0 flash monitor
```

### Particionamento (partitions.csv)
```csv
# Name,   Type, SubType, Offset,  Size, Flags
nvs,      data, nvs,     0x9000,  0x6000,
phy_init, data, phy,     0xf000,  0x1000,
factory,  app,  factory, 0x10000, 1M,
storage,  data, fat,     ,        4M,   # LittleFS para modelos + memórias
```

> Modelos grandes (whisper, llama, piper) ficam na partição `storage` (LittleFS), não no flash do app.

---

## 🎯 Roadmap

### ✅ Sprint 1: Hardware Bring-up (1-2 sem)
- [ ] Esquemático KiCad + PCB
- [ ] Testar cada periférico isolado
- [ ] Validar pinout e power design
- [ ] Comprar ESP32-S3 N16R8

### 🔄 Sprint 2: Firmware Base (2-3 sem)
- [ ] FreeRTOS tasks + queues + event groups
- [ ] Drivers: SSD1306 (U8g2), Servo (LEDC), SD (LittleFS), I2S (Mic+Amp), MPR121
- [ ] Power mgmt: deep sleep + wake sources (touch, timer, GPIO)

### ⏳ Sprint 3: Pipeline Áudio + Wake Word (2 sem)
- [ ] I2S capture → ring buffer → WebRTC VAD
- [ ] Wake Word: TFLite Micro + modelo custom (Edge Impulse)
- [ ] TTS: integração Piper (streaming)

### ⏳ Sprint 4: IA & Comportamentos (3-4 sem)
- [ ] STT: whisper.cpp tiny (on-device) OU WebSocket para servidor
- [ ] Intent parsing + LLM (llama.cpp)
- [ ] Tracking servos (PID para seguir som/rosto)
- [ ] Expressões no SSD1306 (olhos, piscar, emoções)

### ⏳ Sprint 5: Memória & Personalidade (1-2 sem)
- [ ] SD logging assíncrono (LittleFS + queue)
- [ ] Sistema de memórias: armazenar/recuperar fatos
- [ ] Evolução de personalidade baseada em interações

### ⏳ Sprint 6: Polish & Expansão (contínuo)
- [ ] Câmera (ESP32-S3 + ESP-DL face detection)
- [ ] App mobile (BLE/WiFi) para config, logs, memórias
- [ ] OTA updates
- [ ] Case final + documentação de montagem

---

## 📚 Recursos Úteis

| Tópico | Link |
|--------|------|
| ESP-IDF Programming Guide | https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/ |
| ESP-ADF (Audio) | https://github.com/espressif/esp-adf |
| Edge Impulse (Wake Word) | https://edgeimpulse.com/ |
| whisper.cpp | https://github.com/ggerganov/whisper.cpp |
| llama.cpp | https://github.com/ggerganov/llama.cpp |
| Piper TTS | https://github.com/rhasspy/piper |
| U8g2 (Display) | https://github.com/olikraus/u8g2 |
| ESP-DL (Computer Vision) | https://github.com/espressif/esp-dl |
| LittleFS | https://github.com/littlefs-project/littlefs |

---

## 🤝 Contribuindo

1. Fork o projeto
2. Crie branch: `git checkout -b feature/nova-funcionalidade`
3. Commit: `git commit -m 'feat: adiciona nova funcionalidade'`
4. Push: `git push origin feature/nova-funcionalidade`
5. Abra Pull Request

---

## 📄 Licença

MIT License - veja [LICENSE](LICENSE) para detalhes.

---

## 🙏 Agradecimentos

- **Espressif** pelo ESP32-S3 e ESP-IDF
- **ggerganov** por whisper.cpp, llama.cpp
- **Rhasspy** por Piper TTS
- **Edge Impulse** por ferramentas de TinyML
- **Comunidade ESP32** por drivers e exemplos

---

> **Feito com ❤️ para trazer um pouco de vida à sua mesa de trabalho.**