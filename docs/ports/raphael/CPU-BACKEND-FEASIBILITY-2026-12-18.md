# Raphael ARM64 CPU inference feasibility audit — 2026-12-18

## Decision

**Do not claim or enable a CPU inference fallback for the currently integrated LFM3-1.7B Android path.** A deeper audit of the exact pinned TensorFold tree (`b92329e6f02f66e12c71bcb8ae7a5312737b8679`) finds reusable production CPU work that the earlier high-level audit missed:

- `zig/build/cpu.zig` builds a native CPU server whose current model family is Qwen3.5-2B (`zig/src/families/qwen3_5/cpu.zig` and its CPU backend/forward/kernels/state modules).
- The same pinned tree contains a separate Ling-3.0-tiny CPU decoder (`zig/src/families/ling/cpu.zig`, `cpu_forward.zig`, `cpu_gguf*.zig`) and a documented GGUF workflow.
- LFM3 has host-side checkpoint/config, arithmetic and prefill admission tests (`zig/build/lfm3_host.zig`) and CUDA/Metal production paths, but the pinned tree does **not** expose an LFM3 CPU model forward/backend equivalent to the Qwen3.5 CPU engine.

Therefore this is not a generic absence of CPU inference in TensorFold. It is a **model-family gap**: CPU inference exists for other architectures, but not for the LFM3-1.7B model currently selected by the Android app. The ARM64 NEON diagnostic remains only a primitive correctness probe.

## Exact source findings

Pinned engine: `robertosantosx2/TensorFold` commit `b92329e6f02f66e12c71bcb8ae7a5312737b8679`.

- `zig/build/cpu.zig`: assembles the native CPU server and explicitly wires the Qwen3.5 CPU family.
- `zig/src/families/qwen3_5/cpu.zig`, `cpu_backend.zig`, `cpu_forward.zig`, `cpu_kernels.zig`, `cpu_mixers.zig`, `cpu_model.zig`, `cpu_ops.zig`, `cpu_pool.zig`, `cpu_qualify.zig`, and `cpu_state.zig`: existing model-specific CPU implementation to study for reusable execution, memory, threading and parity patterns.
- `zig/src/families/ling/cpu*.zig` and `zig/tests/ling_cpu_decode.zig`: a second, separate CPU decode implementation for Ling-3.0-tiny; its documented GGUF is about 4.82 GB and is not a sensible first target for this 6 GB Android device without a measured memory admission proof.
- `zig/build/lfm3_host.zig`, `zig/src/families/lfm3/forward.zig`, and `zig/src/families/lfm3/kernels.zig`: LFM3 host checks and model-family math, not a production CPU serving path. The model's existing native recipe is Metal-specific.

The previous statement that TensorFold had only Vulkan and MLX engine families was too broad for the full pinned source tree; this revision corrects it.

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

### A. Extend TensorFold's existing CPU engine to LFM3

This is the preferred source-native route to investigate. Reuse the CPU engine's lane/API, thread-pool, memory-admission, quantized projection and exactness patterns where model-independent. LFM3 still needs its own CPU model forward, operator wiring and checkpoint-format support; it is not a JNI fallback shim. Before implementation, define a backend contract for:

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
