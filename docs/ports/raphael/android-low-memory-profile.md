# Raphael Android low-memory profile

Status: **GPU INFERENCE BLOCKED BY A CONFIRMED VULKAN CAPABILITY MISMATCH.** Software admission safeguards are merged; LFM3 memory figures remain static estimates.

Target: Xiaomi Mi 9T Pro (`raphael`), Snapdragon 855 / SM8150, Adreno 640, 6 GB marketed RAM, Android 10 / API 29.

App source: current fork `main`. Engine pin: `android-0.6`, commit `b92329e6f02f66e12c71bcb8ae7a5312737b8679`.

## Device-observed Vulkan capabilities

The read-only Vulkan probe reports:

- Physical-device API: **1.1.87**.
- `storageBuffer16BitAccess`: **false**.
- `maxStorageBufferRange`: **536,870,912 bytes**.
- `maxPushConstantsSize`: **128 bytes**.

The pinned engine requires Vulkan 1.2 and 16-bit storage-buffer access. The device therefore fails mandatory requirements. App PR #15 runs this probe before native engine startup and refuses unsupported or unknown configurations rather than entering the GPU engine and crashing.

This is a fail-closed safety gate, not a successful inference path. The probe does not run shaders, allocate model buffers or establish model compatibility.

## LFM3-1.7B memory estimate

LFM3-1.7B remains the smallest plausible model to investigate if a compatible backend becomes available. Its shared dense execution path in this engine pin is Vulkan (`vk_dense.zig`).

Static estimate from the engine admission formula:

- 8-bit path: approximately **1.82 GiB at 2K context** and **1.86 GiB at 4K**.
- 4-bit experimental path: approximately **1.01 GiB at 2K** and **1.05 GiB at 4K**.

These estimates exclude Android process/PSS, tokenizer/runtime overhead, temporary CPU scratch, mapped-file residency, driver/pipeline allocations and competing apps. They are not a 6 GB fit guarantee. Do not select 4-bit merely to reduce the estimate; no LFM3-specific 4-bit quality gate has been demonstrated here.

## Implemented safeguards

- Model admission distinguishes the tested baseline from untested Adreno/RAM combinations and does not block downloads solely on that warning.
- Vulkan API, required feature bits and device limits are checked before engine startup.
- Unknown or missing mandatory capability data fails closed.
- The model catalog and downloader retain pinned metadata, per-file SHA-256 verification, validated HTTP resume ranges and HTTPS-only redirect policy.
- Android Java and native APK build workflows run in GitHub Actions.

## Remaining gates

1. A genuine ARM64 Android CPU backend or another supported backend is required; the current Vulkan engine cannot run on the measured Raphael capabilities.
2. Any candidate backend must support LFM3-1.7B on Android API 29, expose cancellation/stop semantics, and have a reproducible native build.
3. Measure cold load, prefill, decode, peak PSS/RSS, sustained thermals and repeat sessions on Raphael.
4. Only then set a safe cache/memory profile and decide whether 6 GB is sufficient.

No successful model load, inference, quality test, performance benchmark or memory peak on Raphael is claimed.

## Safety boundary

The project preserves the installed Android system. No flashing, bootloader unlock, firmware, kernel, partition or system changes are part of this work.
