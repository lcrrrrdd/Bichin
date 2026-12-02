# Local AI Server (Optional - Phase 1)

This directory contains a Docker Compose setup for running Whisper STT, LLM, and Piper TTS locally. This allows the robot to work in **Phase 1** with cloud-level AI capabilities while running entirely on your local network.

## Architecture

```
┌─────────────┐     WebSocket      ┌──────────────────┐
│   Robot     │ ◄────────────────► │   Local Server   │
│  (ESP32-S3) │   Audio + Text     │                  │
└─────────────┘                    │  ┌────────────┐  │
                                   │  │  Whisper   │  │
                                   │  │  (STT)     │  │
                                   │  └────────────┘  │
                                   │  ┌────────────┐  │
                                   │  │   Ollama   │  │
                                   │  │   (LLM)    │  │
                                   │  └────────────┘  │
                                   │  ┌────────────┐  │
                                   │  │  Piper TTS │  │
                                   │  └────────────┘  │
                                   └──────────────────┘
```

## Quick Start

```bash
cd server
docker-compose up -d
```

This starts:
- **Whisper API** (port 8001) - FastAPI + whisper.cpp
- **Ollama** (port 11434) - LLM server (Gemma 2B, Llama 3.2, etc.)
- **Piper TTS** (port 8002) - FastAPI + Piper
- **Redis** (port 6379) - Session/queue management

## Services

### Whisper STT (`whisper-api/`)
- **Model**: `tiny` or `base` (multilingual)
- **Input**: 16kHz mono WAV/PCM via WebSocket or HTTP
- **Output**: JSON with transcript, language, segments
- **Latency**: ~500ms-2s on CPU, ~100ms on GPU

### LLM (`ollama/`)
- **Models**: Gemma 2B, Llama 3.2 3B, Phi-3 Mini, SmolLM
- **Context**: 4K-8K tokens
- **Input**: Chat completion API (OpenAI compatible)
- **Output**: Streaming tokens

### Piper TTS (`piper-api/`)
- **Voices**: pt_BR (Portuguese), en_US, es_ES, etc.
- **Input**: Text via HTTP/WebSocket
- **Output**: 16kHz mono PCM/WAV streaming
- **Latency**: ~200-500ms

## Robot Integration

The robot connects via WebSocket:

```python
# Firmware pseudocode
ws = websocket.connect("ws://192.168.1.100:8000/ws")

# Send audio frames
ws.send_binary(audio_pcm_data)

# Receive transcript
msg = ws.recv()
transcript = json.loads(msg)["text"]

# Send to LLM
ws.send(json.dumps({"type": "llm", "text": transcript}))

# Receive TTS audio
audio_chunk = ws.recv_binary()
play_audio(audio_chunk)
```

## Configuration

### Environment Variables (`.env`)

```bash
# Whisper
WHISPER_MODEL=tiny
WHISPER_LANGUAGE=pt
WHISPER_DEVICE=cpu  # or cuda

# Ollama
OLLAMA_MODEL=gemma2:2b
OLLAMA_NUM_CTX=4096
OLLAMA_NUM_THREADS=4

# Piper
PIPER_VOICE=pt_BR-faber-medium
PIPER_LENGTH_SCALE=1.0
PIPER_NOISE_SCALE=0.667

# Network
SERVER_HOST=0.0.0.0
SERVER_PORT=8000
```

### Model Downloads

```bash
# Whisper models (auto-downloaded)
# Ollama models
docker exec -it ollama ollama pull gemma2:2b
docker exec -it ollama ollama pull llama3.2:3b

# Piper voices
# Downloaded automatically on first use
```

## Hardware Requirements

| Component | Minimum | Recommended |
|-----------|---------|-------------|
| CPU | 4 cores | 8+ cores |
| RAM | 8 GB | 16+ GB |
| GPU | Optional | NVIDIA 8GB+ VRAM |
| Storage | 10 GB | 50 GB SSD |
| Network | WiFi 5 | WiFi 6 / Ethernet |

## API Endpoints

### WebSocket `/ws`
- **Binary**: Audio frames (16kHz mono PCM)
- **Text (JSON)**:
  - `{"type": "stt", "audio": "base64..."}` → `{"type": "stt_result", "text": "..."}`
  - `{"type": "llm", "messages": [...]}` → `{"type": "llm_token", "token": "..."}`
  - `{"type": "tts", "text": "..."}` → Binary audio chunks

### REST
- `POST /stt` - Upload WAV, get transcript
- `POST /llm` - Chat completion
- `POST /tts` - Text to speech (returns WAV)
- `GET /health` - Service status
- `GET /models` - List available models

## Development

### Local Development (without Docker)

```bash
# Whisper
cd whisper-api
pip install -r requirements.txt
python -m uvicorn main:app --reload --port 8001

# Piper
cd piper-api
pip install -r requirements.txt
python -m uvicorn main:app --reload --port 8002

# Ollama (separate install)
ollama serve
```

### Adding Custom Models

```yaml
# docker-compose.override.yml
services:
  ollama:
    environment:
      - OLLAMA_MODEL=my-custom-model
    volumes:
      - ./models:/models
```

## Troubleshooting

| Issue | Solution |
|-------|----------|
| High latency | Use GPU (CUDA), smaller models, reduce context |
| OOM errors | Reduce `OLLAMA_NUM_CTX`, use quantized models |
| Audio choppy | Check network, increase buffer sizes |
| Model not found | Run `ollama pull <model>` |

## Security

⚠️ **This is for local network only!** No authentication by default.

For production:
- Add TLS certificates
- Implement API keys
- Restrict to robot MAC address
- Use VPN/Tailscale for remote access

## Phase 2+ Migration

When robot runs models on-device:
1. Remove server dependency
2. Keep server for:
   - Model training/finetuning
   - Cloud backup of memories
   - Remote monitoring dashboard
   - Firmware OTA updates

## License

Same as main project (MIT).