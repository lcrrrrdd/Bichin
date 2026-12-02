# AI Pipeline Documentation

## Overview

The Desktop Pet Robot features a multi-stage AI pipeline running on ESP32-S3 with 8MB PSRAM. The pipeline evolves through 4 phases from hybrid cloud/edge to fully on-device.

## Phase Comparison

| Component | Phase 1 (Hybrid) | Phase 2 (STT Local) | Phase 3 (LLM Local) | Phase 4 (Full Local) |
|-----------|------------------|---------------------|---------------------|----------------------|
| Wake Word | ✅ On-device | ✅ On-device | ✅ On-device | ✅ On-device |
| VAD | ✅ On-device | ✅ On-device | ✅ On-device | ✅ On-device |
| STT | ☁️ Cloud (Whisper) | ✅ whisper.cpp | ✅ whisper.cpp | ✅ whisper.cpp |
| LLM/Intent | ☁️ Cloud (Ollama) | ☁️ Cloud (Ollama) | ✅ llama.cpp | ✅ llama.cpp |
| TTS | ☁️ Cloud (Piper) | ☁️ Cloud (Piper) | ☁️ Cloud (Piper) | ✅ Piper/ESP-TTS |
| **RAM Required** | ~200KB | ~40MB | ~1.2GB | ~1.5GB |
| **Latency** | 1-3s | 1-3s | 2-5s | 2-5s |
| **Offline** | ❌ | ❌ (STT only) | ✅ | ✅ |

---

## Stage 1: Voice Activity Detection (VAD)

### Implementation: WebRTC VAD
- **Library**: `webrtc_vad` (included in ESP-ADF or standalone)
- **Input**: 16kHz, 16-bit mono, 10/20/30ms frames
- **Output**: Boolean speech/silence + probability
- **Modes**: 0=Quality, 1=Low Bitrate, 2=Aggressive, 3=Very Aggressive
- **RAM**: ~5KB
- **CPU**: <1% at 20ms frames

### Configuration
```c
// pet_config.h
#define PET_VAD_FRAME_MS          30
#define PET_VAD_AGGRESSIVENESS    2
```

### Integration
```c
// In audio capture task
vad_result_t result = ai_vad_process(audio_frame, frame_samples);
if (result.voice_detected) {
    xEventGroupSetBits(pet_state_events, PET_EVENT_BIT_VOICE_DETECTED);
    // Start buffering for wake word
}
```

---

## Stage 2: Wake Word Detection

### Implementation: TensorFlow Lite Micro
- **Model**: Custom "Ei Pet" / "Hey Pet" trained via Edge Impulse
- **Input**: 16kHz → MFCC features (typically 40 features × 49 frames)
- **Output**: Class probabilities (Wake Word / Noise / Unknown)
- **Threshold**: 0.7 (configurable)
- **Model Size**: ~50KB (quantized INT8)
- **RAM**: ~100KB (arena + buffers)
- **Latency**: <50ms per inference

### Training Pipeline (Edge Impulse)
1. **Data Collection**
   - Record 50+ "Hey Pet" samples (various speakers, distances, noise)
   - Record 200+ background noise samples (room, TV, music, typing)
   - Record 100+ negative words ("Hey Siri", "Alexa", "Okay Google")

2. **Impulse Design**
   ```
   Audio (1s) → MFCC (13 coeffs, 49 frames) → Neural Network
   ```

3. **NN Architecture** (TinyML optimized)
   ```
   Input: 13×49 = 637
   → Conv1D(16, kernel=3) + ReLU
   → MaxPool1D(2)
   → Conv1D(32, kernel=3) + ReLU
   → GlobalAvgPool1D
   → Dense(3) + Softmax  [Wake, Noise, Unknown]
   ```

4. **Training**
   - 50 epochs, batch 32, Adam lr=0.001
   - Data augmentation: noise mixing, time stretch, pitch shift
   - Target: >95% accuracy, <5% false positive/hr

5. **Deployment**
   - Export as **TensorFlow Lite Micro** (`.tflite` + `.cc`/`.h`)
   - Quantization: INT8 (full integer)
   - Copy to `firmware/models/wake_word.tflite`

### Runtime Integration
```c
// ai_wake_word.c
static tflite::MicroInterpreter* interpreter;
static TfLiteTensor* input_tensor;
static TfLiteTensor* output_tensor;

esp_err_t ai_wake_word_init(const char* model_path) {
    // Load model from SD/LittleFS
    // Allocate tensor arena in PSRAM (100KB)
    // Create interpreter with MicroMutableOpResolver
    // Get input/output tensor pointers
}

esp_err_t ai_wake_word_process(const int16_t* audio, size_t samples) {
    // 1. Compute MFCC features from audio
    // 2. Copy to input_tensor
    // 3. interpreter->Invoke()
    // 4. Read output_tensor[0] = wake_prob, [1] = noise_prob, [2] = unknown_prob
    // 5. if (wake_prob > threshold) trigger event
}
```

---

## Stage 3: Speech-to-Text (STT)

### Phase 1-2: Cloud Whisper (WebSocket)
```c
// Server: FastAPI + whisper.cpp
// Client: ESP32 WebSocket
// Protocol:
//   Robot → Server: Binary audio frames (16kHz PCM)
//   Server → Robot: JSON { "text": "...", "language": "pt", "segments": [...] }
```

### Phase 2-4: Local whisper.cpp
- **Model**: `tiny.pt` (39M params) or `base.pt` (74M params)
- **Quantization**: INT8/GGML (GGUF format)
- **Size**: ~75MB (tiny) / ~142MB (base)
- **RAM**: ~40MB (tiny) / ~80MB (base)
- **Latency**: 1-3s (tiny) / 3-8s (base) on ESP32-S3 240MHz
- **Languages**: Multilingual (99 languages)

### Integration (whisper.cpp)
```c
// ai_stt_whisper.c
struct whisper_context* ctx;
struct whisper_state* state;

esp_err_t ai_stt_init(const char* model_path) {
    // Load model from SD to PSRAM
    ctx = whisper_init_from_file_with_params(model_path, params);
    state = whisper_init_state(ctx);
}

esp_err_t ai_stt_transcribe(const int16_t* audio, size_t samples, char* text, size_t max_len) {
    // 1. Convert int16 to float (-1.0 to 1.0)
    // 2. whisper_full() with params (language=pt, translate=false)
    // 3. Extract text from segments
    // 4. Free state
}
```

### Whisper Parameters for Embedded
```c
struct whisper_full_params params = {
    .strategy = WHISPER_SAMPLING_GREEDY,
    .n_threads = 2,           // ESP32-S3 dual core
    .language = "pt",         // Portuguese
    .translate = false,
    .no_context = true,       // No previous context
    .single_segment = true,   // Force single segment
    .print_progress = false,
    .print_realtime = false,
    .print_timestamps = false,
};
```

---

## Stage 4: Intent Parsing & LLM

### Phase 1-2: Cloud LLM (Ollama)
```json
// Request
{
  "model": "gemma2:2b",
  "messages": [
    {"role": "system", "content": "You are a cute desktop pet named Peta..."},
    {"role": "user", "content": "What time is it?"}
  ],
  "stream": true
}

// Response (streaming)
{"token": "It", "done": false}
{"token": "'s", "done": false}
{"token": " ", "done": false}
{"token": "3", "done": false}
{"token": ":", "done": false}
{"token": "30", "done": false}
{"token": "PM", "done": true}
```

### Phase 3-4: Local llama.cpp
- **Models** (quantized GGUF):
  - `gemma-2b-q4_k_m.gguf` (1.5GB, best quality)
  - `smollm-360m-q4_k_m.gguf` (300MB, faster)
  - `phi-3-mini-q4_k_m.gguf` (2.3GB, good balance)
- **Context**: 2048-4096 tokens
- **RAM**: Model size + context + KV cache
- **Threads**: 2 (ESP32-S3 dual core)
- **Sampling**: Top-k=40, Top-p=0.9, Temp=0.7

### Intent System (Lightweight Alternative)
For simple commands, use rule-based + tiny classifier instead of full LLM:
```c
// Intents: wake, sleep, time, weather, joke, pet, dance, sing, tell_story
// Classifier: TFLite Micro (TF-IDF + Logistic Regression) ~20KB
// Fallback: LLM for open-ended conversation
```

---

## Stage 5: Text-to-Speech (TTS)

### Phase 1-3: Cloud Piper
```c
// Server: Piper TTS (ONNX Runtime)
// Voices: pt_BR-faber-medium, pt_BR-edresson-low, en_US-lessac-medium
// Streaming: Chunked WAV/PCM over WebSocket
```

### Phase 4: Local TTS Options

#### Option A: Piper (ONNX Runtime)
- **Model**: `pt_BR-faber-medium.onnx` (~50MB)
- **Runtime**: ONNX Runtime Web / Micro
- **RAM**: ~30MB
- **Latency**: 200-500ms
- **Quality**: High (neural)

#### Option B: ESP-TTS (Espressif)
- **Model**: Chinese/English only currently
- **RAM**: ~2MB
- **Latency**: <100ms
- **Quality**: Formant-based (robotic)

#### Option C: Coqui TTS (XTTS-v2)
- **Model**: Too large for ESP32-S3 (>1GB)
- **Not feasible** on current hardware

#### Option D: Custom Small TTS
- **Approach**: Train tiny Tacotron2/Glow-TTS on Portuguese
- **Target**: <10MB model, <5MB RAM
- **Quality**: Acceptable for pet responses

---

## Memory Management Strategy

### PSRAM Allocation Plan (8MB = 8,388,608 bytes)

| Allocation | Size | Purpose |
|------------|------|---------|
| Audio Ring Buffers | 256 KB | Capture (128KB) + Playback (128KB) |
| VAD State | 8 KB | WebRTC VAD internal |
| Wake Word (TFLite) | 128 KB | Arena + tensors |
| Whisper.cpp (Phase 2+) | 40 MB | Model weights + KV cache |
| Llama.cpp (Phase 3+) | 1.2 GB | Model + KV cache (2048 ctx) |
| Piper TTS (Phase 4+) | 30 MB | ONNX model + buffers |
| Frame Buffers | 512 KB | Display, camera (future) |
| Free Heap | ~6.5 GB | Dynamic allocations |
| **Total** | **~7.9 GB** | **< 8MB** ✅ |

### Allocation Rules
1. **Static allocations** at startup (models, arenas)
2. **PSRAM preferred** for large buffers (`MALLOC_CAP_SPIRAM`)
3. **Internal RAM** for time-critical (ISR, DMA descriptors)
4. **Monitor** with `esp_get_free_heap_size()` and `heap_caps_get_free_size(MALLOC_CAP_SPIRAM)`

---

## Model Deployment Pipeline

### 1. Model Conversion
```bash
# Whisper: PyTorch → GGML → GGUF
python convert.py whisper_tiny.pt --out whisper_tiny.gguf --quantize q4_k

# Llama: HF → GGUF (use llama.cpp convert script)
python convert-hf-to-gguf.py gemma-2b --outfile gemma-2b-q4_k_m.gguf --outtype q4_k_m

# Piper: ONNX (already in correct format)
# Download from https://huggingface.co/rhasspy/piper-voices
```

### 2. Model Storage (LittleFS on SD)
```
/sdcard/models/
├── wake_word.tflite          # ~50KB
├── whisper_tiny.gguf         # ~75MB
├── gemma_2b_q4_k_m.gguf      # ~1.5GB
├── piper_pt_br.onnx          # ~50MB
└── face_detect.bin           # ~1MB (future)
```

### 3. Loading at Runtime
```c
// Load from SD to PSRAM
FILE* f = fopen("/sdcard/models/wake_word.tflite", "rb");
fseek(f, 0, SEEK_END);
size_t size = ftell(f);
fseek(f, 0, SEEK_SET);

void* model_buf = heap_caps_malloc(size, MALLOC_CAP_SPIRAM);
fread(model_buf, 1, size, f);
fclose(f);

// Initialize interpreter with model_buf
```

---

## Performance Optimization

### CPU Affinity
- **Core 0**: Audio I/O, VAD, Wake Word, STT, LLM, TTS (compute heavy)
- **Core 1**: Servos, Display, Touch, SD, Power (I/O bound)

### Compiler Optimizations
```cmake
# sdkconfig.defaults
CONFIG_COMPILER_OPTIMIZATION_SIZE=y  # -Os for code size
# For AI hot paths, use -O3 in component CMakeLists:
target_compile_options(ai_stt_whisper PRIVATE -O3)
target_compile_options(ai_llm_llama PRIVATE -O3)
```

### DSP Acceleration
- ESP32-S3 has **vector instructions** (RVV 0.7.1)
- Enable in `sdkconfig`: `CONFIG_COMPILER_RVV_AUTO_VECTORIZATION=y`
- Use `esp-dsp` library for FFT, MFCC, matrix ops
- whisper.cpp and llama.cpp have RVV optimizations

### Memory Access Patterns
- **Sequential access** for model weights (cache friendly)
- **Avoid fragmentation**: Allocate large blocks at startup
- **Use PSRAM for models**, IRAM for hot code

---

## Testing & Benchmarking

### Latency Targets
| Stage | Target | Measurement |
|-------|--------|-------------|
| VAD | <10ms | Frame in → decision out |
| Wake Word | <50ms | Audio chunk → trigger |
| STT (tiny) | <3s | Speech end → text |
| LLM (Gemma-2B) | <5s | Prompt → first token |
| TTS (Piper) | <500ms | Text → first audio chunk |
| **End-to-End** | **<5s** | Wake → Response start |

### Accuracy Targets
| Metric | Target |
|--------|--------|
| Wake Word Recall | >95% |
| Wake Word Precision | >99% (false positive <1/hr) |
| STT WER (Portuguese) | <15% |
| Intent Accuracy | >90% |
| TTS MOS | >3.5 |

### Benchmark Commands
```bash
# On ESP32-S3 (via serial monitor)
> bench vad
> bench wake_word
> bench stt "test_audio.wav"
> bench llm "Hello, how are you?"
> bench tts "Olá, tudo bem?"
> bench memory
```

---

## Future Improvements

### Model Optimization
- **Quantization**: Q4_K_M → Q3_K_M (smaller, slight quality loss)
- **Pruning**: Remove redundant attention heads
- **Distillation**: Train smaller student from larger teacher
- **Speculative Decoding**: Small draft model + large verify model

### Architecture
- **Streaming STT**: Partial results as user speaks
- **Streaming LLM**: Token-by-token response
- **Streaming TTS**: Phoneme-level generation
- **Multimodal**: Vision + Audio fusion (with camera)

### Hardware
- **ESP32-P4**: More CPU, more PSRAM, H.264 encoder
- **External SPIRAM**: 32MB/64MB modules
- **NPU Accelerator**: For INT8 inference

---

*Document Version: 1.0 | Last Updated: 2026-01-15*