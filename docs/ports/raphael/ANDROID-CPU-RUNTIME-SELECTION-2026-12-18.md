# Raphael Android CPU runtime selection (2026-12-18)

**Decision: advance llama.cpp as the first CPU-backend implementation candidate; do not yet claim it runs on Raphael.** Keep the existing TensorFold Vulkan path intact for compatible devices. Add a separate, explicitly selected CPU route for LFM3-1.7B only, subject to the gates below.

Target: Xiaomi Mi 9T Pro (raphael), Snapdragon 855 / SM8150, ARM64, Android 10 / API 29, Adreno 640. Preserve the installed Android system. This is a source/build investigation; it does not authorize installation or device mutation.

## Why the existing TensorFold engine cannot be the Raphael route

The app pins TensorFold `android-0.6` at `b92329e6f02f66e12c71bcb8ae7a5312737b8679`. Its Android native build script builds `libtensorfold_vulkan.so` from `vulkan_m1/build_android_lib.sh`; the JNI bridge dispatches to Vulkan only. The pinned engine requires Vulkan 1.2 and 16-bit storage-buffer access. The recorded Raphael probe is Vulkan 1.1.87 with `storageBuffer16BitAccess=false`. Therefore the current Vulkan backend is inadmissible on Raphael. CPU vector-add parity, OpenCL/NNAPI inventories and Qualcomm ELF inspection are not transformer inference.

## Candidate comparison

| Candidate | LFM3 evidence | Android ARM64 CPU evidence | Main risk | Decision |
|---|---|---|---|---|
| **llama.cpp** | Official LiquidAI GGUF repository; upstream LFM3 support merged in PR #31252 and model verified against the reference HF implementation | Upstream documents Android `arm64-v8a` NDK builds and CPU runtime dispatch; Android sample exists | Must pin a known-good commit, build the library for API 28+, verify Q4 model loading and actual Raphael memory/speed | **Primary candidate** |
| ExecuTorch XNNPACK | Third-party `experimentalmachines/LFM3-1.7B-ExecuTorch` export; its README says the model is traced from ExecuPack and matches reference FP32 logits | ExecuTorch supplies Android AAR/JNI and XNNPACK/portable kernels for arm64-v8a | Third-party export, custom ops/runtime compatibility, packaging size, exact quantized artifact and chat-template integration | Secondary comparison only |
| New TensorFold CPU engine | No production CPU transformer backend in the pinned engine | No Android CPU engine to reuse in the current pin | Reimplement all LFM3 operators, checkpoint loader, tokenizer, quantization and sampling | Do not start before comparative evidence shows a clear advantage |

### Grounded upstream references

- [TensorFold engine pin](../../engine-pin.json)
- [llama.cpp LFM3 support PR #31252](https://github.com/ggml-org/llama.cpp/pull/31252): merged 2026-10-27; adds LiquidAI LFM3-1.7B and LFM3-VL-2B; text/chat logprobs, image sizing, tool calls and structured output were checked against the reference HF implementation. Its PR states F32/Q8_0/Q4_0 quantization smoke tests on Mac and CUDA; that is not an Android/SM8150 test.
- Initial reproducible runtime pin: release tag `b11960` / llama.cpp v0.8.0, immutable commit `8642541b255bfb5dc39cd351a178be09013a55d6`. The official GGUF model page explicitly lists b11960 as the minimum supported build.
- Immutable first model candidate: `LiquidAI/LFM3-1.7B-GGUF` revision `fa4368c4338a022b713374116ea8945ae416ee93`, file `LFM3-1.7B-Q4_K_M.gguf`, published size 1.1 GB, SHA-256 `3793e1e6e2266919d6e015287221b41100175a98eddaba92e111aed3b05c93c4`. The file-page metadata exposes both the immutable resolve URL and SHA-256; verify again when generating the app manifest.
- [llama.cpp Android build guide](https://github.com/ggml-org/llama.cpp/blob/master/docs/android.md)
- [llama.cpp build guide](https://github.com/ggml-org/llama.cpp/blob/master/docs/build.md): Android `arm64-v8a`, Android platform 28, portable CPU build and runtime feature selection. KleidiAI is optional; do not enable it until the Snapdragon 855 CPU features and exact build are verified.
- [LiquidAI official LFM3 GGUF repository](https://huggingface.co/LiquidAI/LFM3-1.7B-GGUF)
- [ExecuTorch Android runtime](https://docs.pytorch.org/executorch/stable/llm/llama-demo-android.html)
- [Third-party LFM3 ExecuTorch export](https://huggingface.co/experimentalmachines/LFM3-1.7B-ExecuTorch)

## Existing app LFM3 asset is not the GGUF candidate

The current app asset `lfm3-1.7b.manifest.json` pins `LiquidAI/LFM3-1.7B` revision `f382538cba9c99c6706a608e91c567c7b530b751` and downloads the BF16 `model.safetensors` (3,457,635,448 bytes), tokenizer/config/template and license. The pinned TensorFold Vulkan path quantizes that source during load. The official GGUF candidate is a different repository and artifact (`LiquidAI/LFM3-1.7B-GGUF`, Q4_K_M or QAD Q4_0). The CPU integration must add a separate immutable GGUF manifest/model folder and route it only to llama.cpp; do not silently replace the existing BF16 manifest or feed a GGUF file to the Vulkan loader.

## Recommended integration shape

1. Build llama.cpp as an isolated, pinned Android `arm64-v8a` native dependency using the NDK. Initial build target: Android API 28, portable CPU, no Vulkan, no OpenCL, no CUDA, no server binary, no OpenMP dependency unless measured necessary.
2. Embed the llama.cpp library through a dedicated JNI adapter. Do not route it through `tf_vk_chat_generate_messages` or the legacy Vulkan alias.
3. Preserve a narrow engine contract: load/unload, generate from structured messages, token callback, stop/cancel, reset, and explicit error reporting.
4. Add backend/model admission before load. Raphael must select CPU explicitly; Vulkan remains rejected by the existing capability gate. A download never implies runtime compatibility.
5. Keep the first supported model allowlist narrow: official LiquidAI LFM3-1.7B GGUF Q4_K_M or QAD Q4_0 after exact checkpoint/tokenizer/template validation. Do not advertise MiniCPM5 or Qwen4 on the CPU route without independent architecture support and tests.
6. Connect and chat must call the same selected engine interface. Existing Connect tool orchestration remains above inference; it is not end-to-end validated until a model actually runs.

## Implementation gates (all required)

### Source/build gate
- Pin llama.cpp to the exact commit that contains LFM3 support (PR #31252 or later) and record the commit, submodules, build options and artifact hashes.
- Build a minimal shared library for Android `arm64-v8a`, API 28+, with only required components. Confirm APK size and ABI dependencies.
- Host unit tests and Android Java/JNI compile pass. No dependency on an external server process or localhost HTTP.

### Model/correctness gate
- Use an official LiquidAI GGUF checkpoint and pin its immutable Hugging Face revision plus exact file SHA-256. Do not use a moving `main` pointer in release manifests.
- Verify architecture metadata `lfm3`, tensor names/shapes, tokenizer vocabulary and special-token IDs, chat template and quantization type.
- Run deterministic tokenization/template tests and reference prompts in Spanish and English.
- Compare greedy output against the reference implementation with documented tolerances and investigate token divergence; a successful model load is not parity.

### Raphael device gate (not yet run)
- User-visible installation must be explicitly permitted first. No sideload bypass, unlocking, flashing or system changes.
- Record cold load, peak PSS/RSS, available memory, context allocation, prefill/decode tokens/s, first-token latency, cancellation latency and repeated-session behavior.
- Start at a conservative 2K context; compare 4K only after measured memory headroom. Do not assume the advertised 256K model context fits this phone.
- Run a sustained thermal test and report throttling/temperature severity. No speed or usability claim before this.
- Verify Spanish voice input/output separately; Android speech services are not part of the LLM runtime.

## Explicit non-claims

- This research does not prove that llama.cpp will fit, compile cleanly in this repository, or perform acceptably on Raphael.
- Official GGUF support and Android ARM64 build support are separate upstream facts, not an end-to-end device result.
- ExecuTorch's Android AAR availability does not prove that a third-party LFM3 export runs on API 29 or this device.
- No APK has been installed and no phone state has been changed.

## Next implementation PR

If this selection is accepted by source inspection and CI, the next PR should add only the pinned llama.cpp Android build + JNI adapter behind a disabled-by-default backend flag, with host/JNI tests and no model auto-download. A separate device-validation PR must follow user-authorized installation and collect the receipts above.
