# Raphael Android low-memory profile

Status: PARTIALLY IMPLEMENTED — software admission safeguards and CI checks are merged; no Adreno 640 device measurements have been collected.

Target: Xiaomi Mi 9T Pro (raphael), Snapdragon 855 / SM8150, Adreno 640, ARM64, 6 GB marketed RAM. Android remains the operating system.

App base: current fork main, initially inherited from upstream app 0.6. Engine pin: `a9e3f7a7b8357f000118165fce48bf8b7e7d6bed`.

## Confirmed app constraints

- `minSdk 28`, `targetSdk 36`, `compileSdk 36`, Java 17, arm64-v8a.
- Native Vulkan setup requests API 1.2 (`VkApplicationInfo.apiVersion = VK_API_VERSION_1_2`) and the Android shader build targets Vulkan 1.2. The app's previous 1.1 feature check was too weak; the port now checks 1.2.
- The app requires Vulkan 1.2 for its model execution path.
- README's tested devices have 12 GB RAM or more. No evidence currently establishes 6 GB viability.
- Fast mode's documented 3584 MB expert cache is for 12 GB phones and must not be copied as a 6 GB default.
- LFM3-1.7B has an Android execution path through the shared dense Vulkan engine (`vk_dense.zig` → `vk_dense_chat.zig` → `vk_android_chat.zig`). Backend presence is confirmed statically; Adreno 640 compatibility is not.
- App engine pin must remain explicit and reproducible.

## Current source audit

The app already has a device warning in `DeviceSupport`, but its small-model warning said the model "may well run" on any untested device. That wording overstates the evidence for Raphael. A pure-Java `ModelDeviceAdmission` policy now reports the actual tested baseline (Adreno 840 and 10 GiB reported RAM), keeps Adreno 640 / 6 GB as UNTESTED, and explicitly says download remains allowed while inference is unverified. Five host-side scenarios cover the warning behavior.

The app already has resumable downloads and SHA-256 model verification; the catalog workstream should audit edge cases and tests rather than replace these systems wholesale.

## Static LFM3 memory estimate (not a device measurement)

The published LFM3-1.7B configuration reports hidden size 2048, intermediate size 7680, 24 layers (13 convolution and 11 attention), 16 attention heads, 4 KV heads, head dimension 128 and vocabulary 128,000. Applying the pinned dense engine's `checkMemory` formula to those dimensions gives an estimated Vulkan-buffer requirement of:

- 8-bit default: **1.82 GiB at 2K context**, **1.86 GiB at 4K context**.
- 4-bit experimental mode: **1.01 GiB at 2K**, **1.05 GiB at 4K**.

The estimate includes quantized weights, scale/bias arrays, attention state and the engine's 64 MiB allowance. It excludes Android process/PSS, tokenizer, allocator overhead, temporary CPU quantization scratch, mapped-file residency, driver/pipeline allocations and other apps. Treat it as a static lower-bound estimate, not a 6 GB fit claim. Confirm the exact pinned config hash before using it as a reproducible measurement.

The engine's current admission test accepts `need <= MemAvailable + 1 GiB`, assuming Android can reclaim cached apps. That is not a protected 1 GiB system reserve and should not be treated as a guarantee against memory pressure.

Do not switch LFM3 to 4-bit just to force a fit. The engine source records substantial 4-bit output divergence for MiniCPM5-2B; there is no equivalent LFM3-specific 4-bit quality result in this audit.

Sources: [LFM3-1.7B config](https://huggingface.co/LiquidAI/LFM3-1.7B/blob/main/config.json) · [LFM3-1.7B model card](https://huggingface.co/LiquidAI/LFM3-1.7B).

The pinned Android 0.6 engine now includes fail-closed checks for Vulkan 1.2, 16-bit storage buffers, descriptor counts, push-constant limits, and ranged-buffer alignment/bounds. This change still requires a device run to determine whether Adreno 640 meets those requirements.

## Work items

1. Trace the existing startup/device diagnostics and identify the correct place for a read-only device capability profile.
2. Collect Vulkan API version, required feature bits, storage-buffer limits, memory heaps, and driver identity.
3. Build a conservative memory budget that separates Java/PSS, native allocations, mapped model pages, Vulkan heap, and Android system pressure.
4. Add model admission warnings and a safe default cache policy only after measuring actual peaks.
5. Exercise cold load, prefill, decode, voice concurrency, repeated sessions, and low-memory recovery.
6. Make GPU self-check fail closed and expose actionable diagnostics without chat contents.

## Acceptance

- No claim that 6 GB is sufficient without on-device load/prefill/decode evidence.
- No 3584 MB cache assumption copied from 12 GB profiles.
- No silent CPU fallback represented as GPU success.
- Diagnostics must omit chat text, secrets, and API keys.
- Model/app/engine commits and Android/driver versions recorded for every measurement.

## Safety boundary

No ADB, installation, flashing, bootloader unlock, firmware, kernel, partition, or phone-system operations are authorized by this plan.
