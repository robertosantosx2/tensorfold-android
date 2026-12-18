# Raphael Android voice and Connect integration gates

Date: 2026-12-18  
Target: Xiaomi Mi 9T Pro (raphael), Android 10 / API 29.

## Scope and evidence boundary

This is an integration contract for the existing Android app. Pure-Java tests and a successful APK build validate policy and packaging; they do not prove that speech services are installed on Raphael or that Connect can reach a running local model.

## Voice input on API 29

- `RecognitionModePolicy.select(29, ...)` selects Android's system `RecognitionService`, not `createOnDeviceSpeechRecognizer` (the dedicated API is Android 12 / API 31+).
- `SpeechLoop` requests microphone permission at runtime and runs as a foreground, half-duplex listen → generate → speak → listen loop.
- The system recognizer can be online or offline depending on the installed provider and language assets. `EXTRA_PREFER_OFFLINE` is a preference hint, not proof of offline execution.
- On-device Spanish ASR availability and recognition quality must be observed on the phone. Do not label Android 10 ASR as offline until the provider and assets are verified.

## Voice output

- The app rejects TTS voices that require a network connection.
- `SpeechLocalePolicy` scores exact locale matches above same-language regional variants (for example, es-ES above es-MX).
- If no matching offline voice exists, voice mode fails visibly instead of silently selecting a network voice.
- The host policy tests cover locale selection; only a device run can prove the installed es-ES voice works.

## Connect API contract

- `ConnectServer` exposes OpenAI-compatible `GET /v1/models` and `POST /v1/chat/completions`.
- Default listener is loopback-only (127.0.0.1); the separate Server mode can expose the service on local network addresses with its own key and network-origin checks.
- Requests use bearer authorization. Local app grants and Server-mode credentials are separate.
- A single process-wide generation lock is shared with chat; overlapping requests receive a busy response rather than racing the engine.
- Function calls are parsed against the caller's declared tool names and parameter schema. The caller, not the model or server, executes the function. Tool results must match pending call IDs.
- The current endpoint rejects image content; image/multimodal Connect is not part of this acceptance scope.

## CI gates

| Workflow | Automated coverage | Not covered |
|---|---|---|
| Android Java build | Android Java compilation, pure Java voice/text suite, native dispatch test | Installed speech providers, device JNI behavior |
| Offline voice locale policy | API 29/31 recognizer selection, offline locale scoring, Vulkan capability policy | Actual offline ASR/TTS assets or speech quality |
| Connect tool protocol | HTTP framing, auth parsing, tool schema parsing, pending result linkage, streamed/non-streamed call serialization | Live socket lifecycle, a running model, external app interoperability |
| Android native APK | Pinned TensorFold build, JNI bridge and APK assembly | Raphael device load/decode or memory fit |

The voice and Connect policy workflows now run for pull requests and on `main`, rather than only on historical topic branches.

## Device acceptance after explicit installation permission

1. Confirm Android 10 build/API level and app package version.
2. Confirm installed speech recognition provider and Spanish offline language pack; disable network temporarily for the test and record whether ASR still returns text.
3. Confirm an offline es-ES TTS voice is installed and completes a spoken utterance with network disabled.
4. Start Connect on loopback; verify unauthorized requests fail and an authorized app can call `/v1/models`.
5. With a supported TensorFold model actually generating, test non-streaming and SSE streaming completions, busy handling, cancellation, and one valid tool call/result round trip.
6. If Server mode is tested, use only a trusted local network and verify off-network requests are rejected.

No device test has been performed by this documentation change. Do not infer it from CI.
