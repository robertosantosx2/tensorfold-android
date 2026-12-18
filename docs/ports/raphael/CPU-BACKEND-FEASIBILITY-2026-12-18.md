# Raphael ARM64 CPU inference feasibility audit — 2026-12-18

## Decision

**Do not claim or enable a CPU inference fallback in the current Android port.** The pinned TensorFold engine revision (`b92329e6f02f66e12c71bcb8ae7a5312737b8679`, branch `android-0.6`) exposes two production engine families in its source/build layout:

- `engines/vulkan_tf`: Vulkan compute engine.
- `engines/mlx_tf`: Apple MLX/Metal engine; its build links Objective-C and Apple Metal/Foundation frameworks.

The upstream README describes TensorFold as serving on Apple Silicon and NVIDIA GPUs. The Android fork builds and packages the Vulkan shared library. No general ARM64 CPU transformer execution backend is established by the reviewed source/build entrypoints.

This is a source/build audit, not a claim that no CPU code exists anywhere in dependencies. Host-side tests, scalar reference math, tokenizer code, memory management, and the ARM64 NEON probe are not equivalent to a production CPU model backend.

## Target and constraints

- Device: Xiaomi Mi 9T Pro / `raphael`, Snapdragon 855 / SM8150, ARM64, Android 10 / API 29.
- Preserve the currently installed Android system. No bootloader unlock, flashing, repartitioning, kernel replacement or firmware replacement.
- Keep Vulkan preflight fail-closed: measured Adreno 640 reports Vulkan 1.1.87 and lacks `storageBuffer16BitAccess`, while the pinned engine requires Vulkan 1.2 and that feature.
- Candidate first model remains LFM3-1.7B, but model support on a new CPU backend is not proven.

## What has been demonstrated

1. The Android app can build its pinned native Vulkan engine and APK in GitHub Actions.
2. The device's Vulkan capability probe demonstrates that the current Vulkan engine requirements are not met.
3. The ARM64 NEON PR (#25) compiles and tests a vector-add primitive. This validates a small SIMD operation and its JNI/NDK packaging path only.
4. OpenCL and NNAPI probes enumerate loader/platform/device capabilities. They do not execute model kernels or graphs.
5. The JNI dispatch correction (#21) prevents a failed Vulkan request from being retried through a legacy C symbol that reaches the same Vulkan implementation.

## Source evidence reviewed

Pinned upstream TensorFold source at `android-0.6` / `b92329e6f02f66e12c71bcb8ae7a5312737b8679`:

- `README.md`: production platform description is Apple Silicon and NVIDIA GPUs.
- `build.zig`: platform/product build orchestration; it wires host tests and GPU product builds.
- `engines/vulkan_tf/build.zig`: builds the Vulkan executable and dynamic C library.
- `engines/vulkan_tf/src/c_api.zig`: the Vulkan C API and model load/generation path.
- `engines/vulkan_tf/src/host_tests.zig`: host test aggregation; inclusion in host tests does not make these modules a CPU serving backend.
- `engines/mlx_tf/build.zig`: links `objc`, Metal, Foundation, ImageIO, CoreGraphics and CoreFoundation.

Android fork evidence:

- `engine-pin.json`: pins the exact upstream engine revision.
- `scripts/build-native.sh`: invokes the Android Vulkan engine build and packages its Vulkan JNI library plus diagnostic probes.
- `app/src/main/cpp/cpu_probe.c`: diagnostic NEON primitive, not a transformer runtime.
- [PR #21](https://github.com/robertosantosx2/tensorfold-android/pull/21): prevents the legacy Vulkan alias from being misrepresented as CPU fallback.
- [PR #25](https://github.com/robertosantosx2/tensorfold-android/pull/25): NEON vector-add parity probe only.

## Candidate implementation strategies

### A. Native TensorFold CPU backend

This would require a new engine backend, not a JNI fallback shim. Before implementation, define a backend contract for:

- ARM64 baseline and runtime feature dispatch (NEON mandatory baseline; optional dot-product/I8MM only after CPU feature detection).
- Supported model architectures and tensor/quantization formats for LFM3-1.7B.
- Numerically specified kernels: embedding, RMSNorm, RoPE, attention, KV cache, MLP/MoE as applicable, sampling and tokenizer integration.
- Memory mapping/admission, bounded scratch allocation, context growth, cancellation and cleanup.
- Thread pool policy appropriate for Snapdragon 855 big.LITTLE topology and Android scheduling.
- Exactness tests against a trusted reference and end-to-end prompt/decode tests.

### B. Integrate an existing ARM64 CPU inference engine

Evaluate a maintained Android-compatible CPU runtime only after verifying that it supports the exact LFM3 checkpoint architecture, tokenizer/chat template, weight format and required quantization. A generic GGUF loader or support for a different LFM family is insufficient. Any adapter must preserve cancellation, memory accounting, streaming, and model licensing.

### C. OpenCL / NNAPI / Hexagon

Keep these as separate candidate accelerators. Device enumeration is only a discovery step. Each requires a concrete kernel/graph implementation and correctness tests for the actual model. Hexagon additionally requires a supported and legally distributable execution path; finding vendor ELF libraries is not evidence that FastRPC/HTA can be invoked safely.

## Go/no-go gates before a CPU implementation PR

1. Publish a model-format/architecture compatibility matrix for the exact LFM3 checkpoint.
2. Select either a native TensorFold CPU backend or a supported external runtime, with pinned source and license audit.
3. Build a minimal ARM64 Android proof that loads one real tensor and runs a numerically checked kernel.
4. Add host reference parity tests and Android NDK compile/link tests.
5. Add a complete single-layer or equivalent transformer-block test before wiring JNI.
6. Only then add the model-load/generate path and app backend selection.
7. On Raphael, measure cold load, prefill, decode, peak PSS, sustained thermals, cancellation and repeated sessions. Compare output tokens against a reference.

**No-go today:** do not route inference to the NEON probe, scalar host tests, OpenCL/NNAPI enumeration, or the legacy Vulkan symbol. Do not mark the device supported until the end-to-end gates pass.

## Current conclusion

The most defensible next step is a separate upstream compatibility investigation for LFM3 on an existing ARM64 CPU runtime, alongside a small native-kernel feasibility proof. A full CPU backend is a substantial new implementation and should not be hidden inside the diagnostics APK integration PR.
