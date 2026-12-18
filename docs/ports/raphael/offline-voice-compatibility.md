# Raphael Android offline voice compatibility

Status: **ANDROID 10 RECOGNITION FALLBACK AND OFFLINE TTS SELECTION POLICY IMPLEMENTED; SPANISH OFFLINE SERVICE AVAILABILITY UNVERIFIED.**

Target: Xiaomi Mi 9T Pro (`raphael`), Android 10 / API 29.

## Implemented in the fork

- App PR #3 releases the TextToSpeech service when voice mode stops, including the asynchronous initialization race.
- App PR #9 prefers an offline TTS voice matching the complete system locale (for example `es-ES`) before falling back to another voice in the same language.
- App PR #12 uses the installed Android `RecognitionService` on API 28–30 instead of disabling speech input solely because the API-31 on-device recognizer API is unavailable.
- The API 31+ on-device recognizer path remains preferred when the platform reports it available.
- `EXTRA_PREFER_OFFLINE` is treated as a preference hint, not a guarantee of offline recognition.
- Network-required TTS voices are not selected as an offline fallback; text chat remains available if voice services are unavailable.

## Not yet verified on Raphael

- Whether an offline Spanish (Spain) recognition service and language assets are installed and usable.
- Whether an offline `es-ES` TTS voice is installed and produces intelligible speech.
- Recognition latency, transcription quality, audio focus and memory pressure while other app services are active.
- Full listen → model → speak behavior, which also depends on a working inference backend.

The measured Adreno 640 does not satisfy the pinned engine's Vulkan requirements, so this project does not claim a working end-to-end voice conversation on Raphael.

## Remaining gates

1. Inventory installed recognition/TTS services and offline language packs using read-only diagnostics.
2. Test Spanish recognition and TTS separately, explicitly verifying that network access is not required.
3. Exercise pause/resume, cancellation, audio-route changes, microphone release and TTS shutdown.
4. Measure service memory and startup cost before defining a low-memory profile.
5. Keep text-only chat available when offline voice is unavailable.

No network speech fallback is claimed. No device-system modification is in scope.
