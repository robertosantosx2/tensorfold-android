# Raphael Android low-memory profile

Status: PLAN / NOT YET IMPLEMENTED. No device measurements have been collected.

Target: Xiaomi Mi 9T Pro (raphael), Snapdragon 855 / SM8150, Adreno 640, ARM64, 6 GB marketed RAM. Android remains the operating system.

App base: current fork main, initially inherited from upstream app 0.6. Engine pin: `a9e3f7a7b8357f000118165fce48bf8b7e7d6bed`.

## Confirmed app constraints

- `minSdk 28`, `targetSdk 36`, `compileSdk 36`, Java 17, arm64-v8a.
- Native Vulkan setup requests API 1.2 (`VkApplicationInfo.apiVersion = VK_API_VERSION_1_2`) and the Android shader build targets Vulkan 1.2. The app's previous 1.1 feature check was too weak; the port now checks 1.2.
- The app requires Vulkan 1.2 for its model execution path.
- README's tested devices have 12 GB RAM or more. No evidence currently establishes 6 GB viability.
- Fast mode's documented 3584 MB expert cache is for 12 GB phones and must not be copied as a 6 GB default.
- LFM3-1.7B uses the engine's shared dense Vulkan path (`vk_dense.zig`), not an independent LFM3 Vulkan backend.
- App engine pin must remain explicit and reproducible.

## Current source audit

The app already has a device warning in `DeviceSupport`, but its small-model warning said the model "may well run" on any untested device. That wording overstates the evidence for Raphael. A pure-Java `ModelDeviceAdmission` policy now reports the actual tested baseline (Adreno 840 and 10 GiB reported RAM), keeps Adreno 640 / 6 GB as UNTESTED, and explicitly says download remains allowed while inference is unverified. Five host-side scenarios cover the warning behavior.

The app already has resumable downloads and SHA-256 model verification; the catalog workstream should audit edge cases and tests rather than replace these systems wholesale.

## Work items

1. Trace the existing startup/device diagnostics and identify the correct place for a read-only device capability profile.
2. Collect Vulkan API version, required feature bits, storage-buffer limits, memory heaps, and driver identity.
3. Build a conservative memory budget that separates Java/PSS, native allocations, mapped model pages, Vulkan heap, and Android system pressure.
4. Add model admission warnings and a safe default cache policy only after measuring actual peaks.
5. Exercise cold load, prefill, decode, voice concurrency, repeated sessions, and low-memory recovery.
6. Make GPU self-check fail closed and expose actionable diagnostics without chat contents.

The shared Android Java compile gate has now been merged to `main`; the next PR update will exercise this branch against the same Android 0.6 compile task.

The shared Android compile workflow now bootstraps SDK 36 directly through the runner's `sdkmanager`; this branch is being rechecked against that corrected gate.

## Acceptance

- No claim that 6 GB is sufficient without on-device load/prefill/decode evidence.
- No 3584 MB cache assumption copied from 12 GB profiles.
- No silent CPU fallback represented as GPU success.
- Diagnostics must omit chat text, secrets, and API keys.
- Model/app/engine commits and Android/driver versions recorded for every measurement.

## Safety boundary

No ADB, installation, flashing, bootloader unlock, firmware, kernel, partition, or phone-system operations are authorized by this plan.
