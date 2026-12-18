# TensorFold ARM64 CPU backend gap analysis for Raphael

Date: 2026-12-18  
Target: Xiaomi Mi 9T Pro (raphael), Snapdragon 855 / SM8150, ARM64, Android 10 / API 29.  
TensorFold pin: `android-0.6`, `b92329e6f02f66e12c71bcb8ae7a5312737b8679`.

## Decision

A strict TensorFold port needs a CPU execution backend inside TensorFold (or an upstream TensorFold backend accepted as part of the same engine). The pinned Android build has no such backend. Do not treat the auxiliary llama.cpp artifact, the NEON vector-add probe, host tests, or NNAPI/OpenCL inventory as a TensorFold CPU implementation.

The current LFM3-1.7B candidate has an additional blocker: the pinned TensorFold Vulkan config parser does not recognize `model_type: lfm3`. Therefore the work is not merely "replace Vulkan kernels with NEON"; first establish model architecture and checkpoint compatibility, then build the CPU execution path.

## Source audit

### Engine families

- `engines/vulkan_tf/README.md` describes a standalone Vulkan 1.2–1.4 inference engine and GPU/SPIR-V compute path.
- `engines/mlx_tf/README.md` describes a separate Apple Silicon runtime using handwritten Metal shaders.
- The pinned tree exposes those two engine families; there is no `engines/cpu_tf`, ARM64 CPU transformer runtime, or production NEON graph executor in this pin.
- `engines/vulkan_tf/src/host_tests.zig` imports test owners without creating a Vulkan device. Host execution of those tests validates selected pure helpers and contracts, not a CPU implementation of the model forward pass.
- The app's `scripts/build-native.sh` invokes only `vulkan_m1/build_android_lib.sh`, links `libtensorfold_vulkan.so`, and builds the JNI bridge against that library.
- `app/src/main/cpp/chat_jni.c` calls `tf_vk_chat_generate_messages`; `native_backend_dispatch.h` deliberately implements Vulkan-only dispatch and fails closed. There is no CPU model-generation symbol.

### LFM3 architecture admission

At the pinned engine commit, `engines/vulkan_tf/src/config_json.zig` recognizes:
- `lfm2` and `lfm2_vl`;
- `lfm2_moe`.

Unknown `model_type` values return `UnsupportedModelType`. There is no `lfm3` branch. The current app's LFM3 BF16 manifest and model-picker entry therefore do not prove that TensorFold can load this architecture. The app now keeps LFM3 out of the normal runnable model catalog until this gate is resolved.

The official LFM3-1.7B model is a hybrid architecture with 13 gated short-convolution layers, 5 sliding-window attention layers and 6 global-attention layers. Do not assume the existing LFM2 mapping is interchangeable. A dedicated parser/graph review must establish the exact semantics and tensor inventory before implementation.

### What the existing CPU evidence means

| Evidence | What it proves | What it does not prove |
|---|---|---|
| ARM64 NEON vector-add probe | NDK can compile and execute a small SIMD primitive when run on-device | Transformer operators, graph execution or token generation |
| Zig host tests | Selected parser, math, packing and helper contracts can run without a Vulkan device | Model forward pass on CPU |
| llama.cpp b11960 cross-build | A separate runtime's static CPU libraries cross-compile for Android arm64-v8a/API 28+ | TensorFold CPU support or Raphael runtime load |
| llama.cpp LFM3 GGUF host smoke | Separate runtime loads the pinned GGUF and decodes on x86_64 CPU | TensorFold model format, ARM64 execution or phone memory/performance |
| OpenCL / NNAPI / Hexagon probes | Bounded capability or diagnostic information | A complete LFM3 transformer backend |

## Required TensorFold CPU architecture

Do not start by adding isolated NEON kernels to the Android JNI layer. The engine needs a coherent CPU execution path with explicit ownership of weights, scratch, KV/convolution state, scheduling and cancellation.

### Stage 0 — model contract (blocking)

1. Freeze the exact LFM3 source revision, config, tokenizer, template, special-token IDs, tensor names/shapes and license.
2. Add a parser branch only after mapping all 24 layer types and their attention/short-convolution semantics.
3. Validate checkpoint loading and every required tensor against a deterministic inventory.
4. Decide which source format the TensorFold CPU path accepts. Keep the existing BF16 safetensors path distinct from the optional GGUF/llama.cpp experiment.

Exit gate: model config and checkpoint inventory pass on host; unsupported layers/tensors fail closed.

### Stage 1 — scalar CPU reference

1. Introduce a TensorFold-native CPU engine target and a small backend interface shared with the existing C ABI.
2. Implement scalar reference operations first: tensor views/strides, embedding, normalization, dense projection, activation, reductions, attention, short convolution, residuals, KV/cache updates and sampling.
3. Keep all accumulation types, rounding, quantization scales, padding and tail behavior explicit.
4. Implement one-thread deterministic execution before adding parallel scheduling.

Exit gate: operator unit tests and at least one complete model-layer/block forward pass match a trusted reference within documented tolerances.

### Stage 2 — ARM64 optimization

1. Add runtime feature detection from Android/Linux HWCAP; never dispatch solely because the build machine supports an instruction.
2. Keep portable AArch64 scalar fallback.
3. Add NEON FP16, dot-product (SDOT/UDOT) and quantized matvec kernels as separate translation units with independent parity tests.
4. Measure operator speed and numerical error separately. Do not make FP16 accumulation the default without reference comparisons.

Exit gate: scalar/NEON parity across deterministic shapes, tails, alignments, quantization boundaries and randomized seeds.

### Stage 3 — full inference lifecycle

1. Wire tokenizer, prompt formatting, prefill, decode, KV and short-convolution state, stop/cancel and reset.
2. Define bounded CPU thread count and scratch allocation from live `MemAvailable`, not only total RAM.
3. Add repeated-session, cancellation and allocation-failure tests.
4. Preserve one-generation-at-a-time semantics shared by chat and Connect.

Exit gate: host end-to-end generation and cancellation pass with reproducible receipts; no unsupported path falls through to Vulkan.

### Stage 4 — Android integration and Raphael

1. Build a separate `libtensorfold_cpu.so` or an explicitly named CPU library; do not alias it to `libtensorfold_vulkan.so`.
2. Add backend admission before model load and make the UI report the selected backend/model capability accurately.
3. Test API 29 load/unload, JNI callback lifetime, stop/reset, low-memory handling and app lifecycle.
4. Only after user-authorized installation, measure Raphael cold load, prefill/decode, first-token latency, peak PSS, available memory, cancellation and sustained thermal behavior.
5. Validate Spanish ASR/TTS and Connect separately on top of a working TensorFold model.

Exit gate: reproducible device receipts for correctness, memory, performance and thermal stability. No CI or host result substitutes for this.

## Recommendation

The next implementation PR should not claim a complete CPU backend. First land the LFM3 architecture/checkpoint contract and a TensorFold CPU backend skeleton only when its API and ownership model are agreed. Implement the scalar reference before NEON optimization. Keep llama.cpp as a separately labelled auxiliary runtime unless the product scope explicitly changes to accept a second engine.

No phone installation, settings change, unlock, flash or firmware operation is part of this plan.
