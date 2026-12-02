# Wake Word Training Guide (Edge Impulse)

This guide walks through creating a custom wake word model ("Ei Pet" / "Hey Pet") using Edge Impulse and deploying it to ESP32-S3 via TensorFlow Lite Micro.

## Prerequisites

- Edge Impulse account (free tier works)
- Microphone for recording (phone, laptop, or ESP32-S3 itself)
- Python 3.8+ for data preprocessing
- ~2 hours for data collection + training

## Step 1: Create Edge Impulse Project

1. Go to https://studio.edgeimpulse.com/
2. Create new project: **"Desktop Pet Wake Word"**
3. Project type: **Audio** → **Keyword Spotting**
4. Target device: **Custom** (we'll export TFLite Micro)

## Step 2: Data Collection

### Required Samples

| Class | Minimum | Recommended | Duration |
|-------|---------|-------------|----------|
| **Wake Word** ("Ei Pet") | 50 | 100+ | 1-2 seconds each |
| **Noise** (background) | 200 | 500+ | 1-5 seconds each |
| **Unknown** (other words) | 100 | 200+ | 1-2 seconds each |

### Wake Word Samples
Record variations:
- Different speakers (male, female, child)
- Different distances (0.5m, 1m, 2m, 3m)
- Different angles (front, side, behind)
- Different speeds (fast, normal, slow)
- Different emotions (neutral, excited, sleepy)
- With background noise (TV, music, typing, fan)

**Phrases to record:**
- "Ei Pet" (primary)
- "Ei Pet!" (excited)
- "Ei Pet?" (questioning)
- "Hey Pet" (English variant)
- "Oi Pet" (Portuguese variant)

### Noise Samples
Record in your actual environment:
- Quiet room
- Room with TV/music playing
- Typing on keyboard
- Fan/AC running
- People talking in background
- Street noise (window open)
- Robot servo noise (when moving)

### Unknown Word Samples
Record similar-sounding words:
- "Ei pessoal", "Ei gente"
- "Hey Siri", "Alexa", "Okay Google"
- "Oi tudo bem", "Oi amigo"
- Random words: "casa", "carro", "comida", "tempo"

## Step 3: Upload Data to Edge Impulse

### Option A: Web Uploader
1. Go to **Data acquisition** tab
2. Click **Upload data**
3. Select files, assign labels
4. Upload in batches of 20-50

### Option B: CLI (Faster for Large Datasets)
```bash
# Install CLI
npm install -g edge-impulse-cli

# Login
edge-impulse-login

# Upload with labels
edge-impulse-uploader --category training --label "wake" wake_samples/*.wav
edge-impulse-uploader --category training --label "noise" noise_samples/*.wav
edge-impulse-uploader --category training --label "unknown" unknown_samples/*.wav
```

### Option C: Direct from ESP32-S3 (Best for Real Data)
```c
// Firmware: Record 1s samples on button press
// Label via serial menu
// Upload via WiFi to Edge Impulse API
```

## Step 4: Design Impulse

### Signal Processing Block
1. **Block**: **Audio (MFCC)**
2. **Parameters**:
   - Frame length: **0.02s** (20ms)
   - Frame stride: **0.01s** (10ms) - 50% overlap
   - Filter number: **13** (standard MFCC)
   - FFT length: **256**
   - Win size: **512** (auto)
   - Noise floor: **-52 dB**

### Learning Block
1. **Block**: **Classification (Neural Network)**
2. **Architecture** (Start with this, then optimize):
   ```
   Input: 13 coefficients × 99 frames = 1287 features
   │
   ├── Conv1D(16 filters, kernel=3, stride=1) + ReLU
   │   └── BatchNormalization
   ├── MaxPooling1D(pool_size=2)
   ├── Conv1D(32 filters, kernel=3, stride=1) + ReLU
   │   └── BatchNormalization
   ├── GlobalAveragePooling1D
   ├── Dropout(0.3)
   ├── Dense(32) + ReLU
   │   └── BatchNormalization
   ├── Dropout(0.2)
   └── Dense(3 classes) + Softmax
   ```

3. **Training Settings**:
   - Epochs: **50-100** (with early stopping)
   - Batch size: **32**
   - Learning rate: **0.001** (Adam)
   - Validation split: **20%**
   - Data augmentation: **Enabled**
     - Add noise: 0.01-0.05
     - Time stretch: 0.9-1.1
     - Pitch shift: -2 to +2 semitones

## Step 5: Train & Evaluate

### Training
1. Click **Start training**
2. Monitor metrics:
   - **Accuracy**: Target >95%
   - **Loss**: Should converge <0.2
   - **Confusion matrix**: Check per-class performance

### Expected Results
| Metric | Target |
|--------|--------|
| Overall Accuracy | >95% |
| Wake Word Recall | >95% |
| Wake Word Precision | >95% |
| Noise Recall | >98% |
| Unknown Recall | >90% |
| False Positives/hour | <1 |

### Common Issues & Fixes

| Issue | Fix |
|-------|-----|
| Low wake word recall | Add more wake word samples, reduce noise floor |
| High false positives | Add more noise samples, increase threshold |
| Confusion with "Hey Siri" | Add more "unknown" samples with similar words |
| Overfitting (train 99%, val 80%) | More dropout, data augmentation, less epochs |
| Underfitting | More complex model, more epochs, more data |

## Step 6: Optimize for Microcontroller

### Model Size Reduction
1. **Quantization**: Enable **Quantized (int8)** in deployment
2. **Pruning**: Reduce filters if model >100KB
   - Try: Conv1D(8) → Conv1D(16) instead of 16→32
3. **Knowledge Distillation**: Train tiny student from large teacher

### Target Metrics for ESP32-S3
| Metric | Target |
|--------|--------|
| Model size (.tflite) | <100KB |
| RAM (arena) | <150KB |
| Inference time | <30ms |
| Flash usage | <200KB |

## Step 7: Deploy & Export

### TensorFlow Lite Micro Export
1. Go to **Deployment** tab
2. Select **TensorFlow Lite Micro** library
3. **Quantization**: **Int8** (full integer)
4. **Optimization**: **Size** (not speed)
5. Click **Build**
4. Download **`.zip`** containing:
   - `model.tflite` - Quantized model
   - `model.h` / `model.cc` - C++ array
   - `tflite-model/` - TFLite Micro library

### Alternative: Raw .tflite File
1. In deployment, select **TensorFlow Lite** (not Micro)
2. Download `.tflite` file
3. Convert to C array manually:
   ```bash
   xxd -i model.tflite > wake_word_model.h
   ```

## Step 8: Integrate into Firmware

### Copy Files
```bash
# Copy to firmware
cp model.tflite firmware/models/wake_word.tflite
# Or embed in flash
cp wake_word_model.h firmware/main/ai/
```

### Load at Runtime (Recommended - saves Flash)
```c
// ai_wake_word.c
esp_err_t ai_wake_word_init(const char* model_path) {
    FILE* f = fopen(model_path, "rb");
    fseek(f, 0, SEEK_END);
    size_t model_size = ftell(f);
    fseek(f, 0, SEEK_SET);

    // Allocate in PSRAM
    uint8_t* model_buf = heap_caps_malloc(model_size, MALLOC_CAP_SPIRAM);
    fread(model_buf, 1, model_size, f);
    fclose(f);

    // TFLite Micro setup
    static tflite::MicroErrorReporter error_reporter;
    const tflite::Model* model = tflite::GetModel(model_buf);
    
    static tflite::MicroMutableOpResolver<10> resolver;
    resolver.AddConv1D();
    resolver.AddMaxPool1D();
    resolver.AddFullyConnected();
    resolver.AddSoftmax();
    resolver.AddReshape();
    resolver.AddQuantize();
    resolver.AddDequantize();
    // ... add ops your model uses

    // Arena in PSRAM (100KB)
    static uint8_t tensor_arena[100 * 1024] __attribute__((section(".psram")));
    
    static tflite::MicroInterpreter interpreter(
        model, resolver, tensor_arena, sizeof(tensor_arena), &error_reporter
    );
    
    interpreter.AllocateTensors();
    input_tensor = interpreter.input(0);
    output_tensor = interpreter.output(0);
}
```

### MFCC Feature Extraction (On-Device)
```c
// Use ESP-DSP for MFCC
#include "esp_dsp.h"

esp_err_t compute_mfcc(const int16_t* audio, size_t samples, float* mfcc_out) {
    // 1. Pre-emphasis filter
    // 2. Frame into 20ms windows with 10ms hop
    // 3. Hamming window
    // 4. FFT (256-point)
    // 5. Mel filterbank (13 filters)
    // 6. Log energy
    // 7. DCT → 13 MFCC coefficients
    // 8. Normalize (mean=0, std=1) using training stats
    
    // Use dsps_fft2r_fc32, dsps_mfcc_f32 from esp-dsp
}
```

## Step 9: Test & Calibrate

### On-Device Testing
```c
// Test harness in firmware
void test_wake_word() {
    // Play test sounds from SD
    // Measure: detection rate, latency, false positives
    // Log results to SD
}
```

### Threshold Tuning
```c
// Adjust based on testing
#define PET_WAKE_WORD_THRESHOLD   0.7f  // Default
// If too many false positives: 0.8-0.9
// If missing wake words: 0.5-0.6
```

### Continuous Improvement
1. Log false positives/negatives on device
2. Periodically download logs
3. Add to Edge Impulse dataset
4. Retrain monthly

## Alternative: Use Pre-trained Models

If you don't want to train:

| Model | Wake Word | Size | License |
|-------|-----------|------|---------|
| **Hey ESP** | "Hey ESP" | 40KB | Apache 2.0 |
| **Picovoice Porcupine** | Custom | ~50KB | Free tier (3 keywords) |
| **Snowboy** | "Hey Snowboy" | ~30KB | Discontinued |
| **Mycroft Precise** | "Hey Mycroft" | ~100KB | Apache 2.0 |

### Picovoice Porcupine (Easiest for Custom)
1. Go to https://console.picovoice.ai/
2. Train custom keyword "Ei Pet" (free for 3 keywords)
3. Download `.pv` file
4. Use Porcupine C SDK on ESP32-S3

## Troubleshooting

| Problem | Solution |
|---------|----------|
| Model too large (>200KB) | Reduce layers, quantize to int8, use depthwise conv |
| Inference >50ms | Use ESP-DSP optimized ops, reduce input frames |
| High false positives | Collect more noise data, increase threshold |
| Misses wake word | Lower threshold, more wake word samples, check mic gain |
| Crashes on AllocateTensors | Increase tensor arena size, check PSRAM enabled |

## Resources

- Edge Impulse Docs: https://docs.edgeimpulse.com/
- TFLite Micro: https://github.com/tensorflow/tflite-micro
- ESP-DSP: https://github.com/espressif/esp-dsp
- Picovoice: https://picovoice.ai/
- Keyword Spotting Paper: "Keyword Spotting for Resource-Constrained Devices" (Google)

---

*Guide Version: 1.0 | Last Updated: 2026-01-15*