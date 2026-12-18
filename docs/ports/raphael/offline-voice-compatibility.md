# Raphael Android offline voice compatibility

Status: PLAN / NOT YET IMPLEMENTED.

Target: Xiaomi Mi 9T Pro (raphael), Android ARM64, 6 GB RAM.

App base: current fork main, initially inherited from upstream app 0.6.

## Known design from upstream README

The app uses Android's on-device speech recognizer and Android TextToSpeech. Listening is disabled while the model generates and speaks (semiduplex). The recognizer/TTS depend on system-provided offline services and language packs; Spanish offline availability is not established for this target.

## Current source audit and implementation

The app already:
- Requires Android 12+ and checks `SpeechRecognizer.isOnDeviceRecognitionAvailable`.
- Requests the system-default locale and `EXTRA_PREFER_OFFLINE=true` for recognition.
- Selects a matching TTS voice only when `Voice.isNetworkConnectionRequired()` is false; it does not silently fall back to a network voice.
- Uses a foreground-only half-duplex loop and destroys the recognizer between listening turns.

The port now shuts down the TextToSpeech service when Voice is stopped, rather than retaining it for the lifetime of the activity. If stop occurs during asynchronous TTS initialization, the completion callback observes the inactive state and releases the service. This reduces idle voice memory pressure; the impact still needs runtime measurement.

Spanish support follows the device's default locale and installed offline recognizer/TTS packs. The actual Spanish offline service availability on Raphael remains unverified.

## Work items

1. Trace SpeechLoop/SpeechText lifecycle, permission handling, recognizer creation, audio focus, cancellation, and TTS shutdown.
2. Detect API availability and on-device recognizer support at runtime; avoid assuming all Android 12+ devices expose it.
3. Detect offline Spanish recognition and voice availability without falling back to network services.
4. Make recognizer/TTS lifecycle robust across pause/resume, app backgrounding, route changes, interruptions, and model stop.
5. Ensure microphone capture is released before TTS starts; ensure listening cannot capture the app's own speech.
6. Account for recognizer/TTS memory and service startup when defining low-memory admission.
7. Provide explicit diagnostics and a useful text-only mode when offline voice services are unavailable.

The shared Android Java compile gate has now been merged to `main`; the next PR update will compile the TTS lifecycle change as part of the Android 0.6 app. No compile result is claimed yet.

The shared Android compile workflow now bootstraps SDK 36 directly through the runner's `sdkmanager`; this branch is being rechecked against that corrected gate.

## Acceptance

- No network speech fallback.
- Clear Spanish offline availability status, not a generic "voice supported" claim.
- No leaked microphone/audio-focus resources on cancellation or lifecycle transitions.
- Listening remains off during generation and speech.
- Voice can be disabled independently when memory pressure is high.

## Safety boundary

No ADB, installation, flashing, bootloader unlock, firmware, kernel, partition, or phone-system operations are authorized.
