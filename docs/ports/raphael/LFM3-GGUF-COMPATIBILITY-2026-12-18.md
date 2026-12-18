# LFM3-1.7B GGUF compatibility contract for Raphael (2026-12-18)

**Status: upstream llama.cpp/model compatibility is promising; Raphael execution remains untested.** This document describes an auxiliary LFM3 GGUF + llama.cpp experiment, not a TensorFold model format or TensorFold CPU backend.

Target device: Xiaomi Mi 9T Pro (`raphael`), Snapdragon 855 / SM8150, ARM64, Android 10 / API 29. No device changes are part of this research.

## Model identity and architecture

The official [LiquidAI/LFM3-1.7B model card](https://huggingface.co/LiquidAI/LFM3-1.7B) describes a 1.73B-parameter text-only model with:
- 24 layers: 13 gated short-convolution layers, 5 sliding-window attention layers and 6 global-attention layers.
- 128,000-token vocabulary and 256K-token advertised context.
- Spanish among the supported languages.
- LFM Open License v1.0.
- A hybrid architecture, not a conventional dense decoder-only transformer.

The model card lists GGUF for llama.cpp/Ollama/LM Studio and ONNX Runtime as additional formats. This GGUF path is separate from the current TensorFold BF16 safetensors/Vulkan path. The official [LiquidAI/LFM3-1.7B-GGUF repository](https://huggingface.co/LiquidAI/LFM3-1.7B-GGUF) labels the architecture `lfm3` and explicitly documents llama.cpp support at build b11960 / v0.8.0 or newer.

## Official GGUF variants

The official GGUF model page lists the following sizes:

| Quantization | Published size | Raphael status |
|---|---:|---|
| Q4_0 QAD | 1.05 GB | Candidate; QAD is quantization-aware distilled |
| Q4_K_M | 1.10 GB | Primary candidate for an optional auxiliary llama.cpp experiment |
| Q5_K_M | 1.26 GB | Later comparison only |
| Q6_K | 1.43 GB | Not first target |
| Q8_0 | 1.85 GB | Not first target |
| BF16 / F16 | 3.47 GB | Not first target |

These are published model file sizes, not peak runtime memory. They exclude KV/cache state, activations, compute scratch, allocator overhead, JNI/app memory and Android system pressure. The previous Vulkan buffer estimates do not establish CPU memory fit.

The model page includes a QAD Q4_0 file, `LFM3-1.7B-QAD-Q4_0.gguf`, and states it was trained to recover accuracy lost to Q4_0 quantization. It should be compared with Q4_K_M, not assumed superior.

## Tokenizer and prompt contract

LFM3 uses a ChatML-style template. The official model card and the llama.cpp implementation must be treated as the source of truth for:
- tokenizer vocabulary and merges;
- BOS/EOS and all control/special token IDs;
- exact message delimiters and role handling;
- tool-call and tool-result formatting;
- assistant continuation and end-of-turn semantics;
- stop-token behavior and streaming decode.

Do not reuse the app's generic ChatML parser as a substitute for the model's actual tokenizer/template implementation. The current Java parser only transforms one legacy raw ChatML form into a JSON message list for the existing TensorFold Vulkan C ABI; it is not an LFM3 tokenizer.

## Runtime evidence

- [llama.cpp PR #31252](https://github.com/ggml-org/llama.cpp/pull/31252) is merged. It adds LFM3-1.7B and LFM3-VL-2B support and records conformance against the reference Hugging Face implementation for text/chat logprobs, image sizing, tool calls, structured output and image input. It also notes quantization smoke tests on Mac and CUDA. These checks do not prove Snapdragon 855 CPU performance.
- [llama.cpp Android guide](https://github.com/ggml-org/llama.cpp/blob/master/docs/android.md) documents Android ARM64 app integration.
- [llama.cpp build guide](https://github.com/ggml-org/llama.cpp/blob/master/docs/build.md) documents Android `arm64-v8a` NDK CPU builds, API 28, portable compilation and runtime CPU feature selection.
- The pinned TensorFold source does **not** currently admit the official LFM3 `model_type`: `engines/vulkan_tf/src/config_json.zig` recognizes `lfm2`, `lfm2_vl` and `lfm2_moe`, then rejects unrecognized model types with `UnsupportedModelType`. It does not contain an `lfm3` branch. Therefore the app's existing LFM3 BF16 manifest is not proof of a working TensorFold model path, even on a Vulkan 1.2 device. The device's separate Vulkan capability failure is an additional blocker, not the only one.
- The alternative [ExecuTorch export](https://huggingface.co/experimentalmachines/LFM3-1.7B-ExecuTorch) is third-party and documents custom ExecuPack tracing and XNNPACK files. Keep it as a secondary comparison only; it is not TensorFold.

## Current app manifest versus proposed CPU artifact

The app currently bundles `app/src/main/assets/lfm3-1.7b.manifest.json`, which pins the BF16 safetensors repository `LiquidAI/LFM3-1.7B` at revision `f382538cba9c99c6706a608e91c567c7b530b751`. Its `model.safetensors` is 3,457,635,448 bytes; the manifest also includes the tokenizer, config, chat template and license. That is the existing app download manifest; the pinned TensorFold config parser does not currently recognize the LFM3 model architecture, so it must not be described as a validated TensorFold Vulkan model input.

If a separately approved llama.cpp route is added, it must use a separate manifest, folder and model ID (or an explicit format discriminator) for the official `LiquidAI/LFM3-1.7B-GGUF` artifact. Keep both download contracts distinct until the CPU backend is integrated and the existing Vulkan behavior is regression-tested. Never pass a GGUF path to the TensorFold safetensors loader.

## First immutable artifact candidate

The official Q4_K_M file is now identified at an immutable revision:
- Repository: `LiquidAI/LFM3-1.7B-GGUF`
- Revision: `fa4368c4338a022b713374116ea8945ae416ee93`
- File: `LFM3-1.7B-Q4_K_M.gguf`
- Exact byte size: 1,099,627,808 (about 1.1 GB)
- SHA-256: `3793e1e6e2266919d6e015287221b41100175a98eddaba92e111aed3b05c93c4`
- Immutable file URL: `https://huggingface.co/LiquidAI/LFM3-1.7B-GGUF/resolve/fa4368c4338a022b713374116ea8945ae416ee93/LFM3-1.7B-Q4_K_M.gguf`

This is metadata from the official Hugging Face file page, not a local re-download and hash calculation. The implementation PR must re-verify the fetched bytes against this digest before writing the manifest. The QAD Q4_0 file remains a comparison candidate and is not the first integration target.

## Immutable artifact requirements before implementation

No mutable Hugging Face `main` revision may be used for a release manifest. Before an implementation PR:
1. Resolve and record the immutable model repository commit.
2. Record exact file name, quantization, byte size and SHA-256 for the chosen GGUF.
3. Record the model card and LFM Open License v1.0 alongside the model manifest.
4. Record llama.cpp source commit and the merged LFM3 support commit relationship.
5. Verify the GGUF metadata and tensor inventory with the pinned runtime's model inspection tools.
6. Keep model downloads HTTPS-only, resumable and hash-verified using the app's existing download policy.

## Acceptance matrix

| Gate | Required evidence | Current status |
|---|---|---|
| Official model and license | LiquidAI model card, GGUF repository, LFM Open License v1.0 | Source published; immutable file hash and size verified in host CI; app license packaging pending |
| Architecture | GGUF metadata says `lfm3`; expected 24-layer hybrid layout | Documented by model card; artifact inspection pending |
| Tokenizer/template | Token IDs and ChatML/tool fixtures match reference | Pending |
| Auxiliary runtime | llama.cpp b11960 includes LFM3 support; exact official GGUF loaded and decoded on host CPU | Host smoke passed; not TensorFold and not Raphael device inference |
| Android ABI/API | Static llama.cpp CPU libraries cross-compile for `arm64-v8a` / API 28+ | Cross-build passed; JNI shared-library integration and API 29 device load pending |
| CPU operator parity | Deterministic reference comparison and regression suite | Pending |
| Raphael memory | Cold-load and peak PSS/scratch/KV receipt | Not tested |
| Raphael generation | Prefill/decode, first token, output parity and cancellation receipt | Not tested |
| Spanish | Spanish prompts and tool calls produce valid output | Not tested |
| Voice / Connect | Voice ASR/TTS plus Connect calls through running local model | Not tested |

## Recommended initial device envelope

For an optional llama.cpp experiment, use Q4_K_M as the first candidate because it is an official quantization and is slightly larger than QAD Q4_0; preserve QAD Q4_0 as a controlled quality/size comparison. Start with a 2K context and one active generation. Raise context or concurrency only from measured headroom. Do not infer a 256K context capability from the model's advertised maximum.

## Non-claims

No inference has been demonstrated on Raphael. No TensorFold CPU backend is merged into the app. The pinned TensorFold Vulkan config parser also rejects `model_type: lfm3`; a future backend must first establish exact LFM3 architecture/config/checkpoint support. The auxiliary llama.cpp workflow is not part of TensorFold inference. No model file has been downloaded to the phone. Published file size is not peak RAM. Spanish language support in the model card is not a quality benchmark. A passing host or CI test is not a device PASS.
