# Raphael Android engine boundary: TensorFold is the runtime

This project ports **TensorFold** to Android. TensorFold is the inference engine and the only engine whose build or runtime results count as TensorFold validation.

## Production engine path

- `engine-pin.json` pins the user's TensorFold fork and an exact commit.
- `.github/workflows/android-native-apk.yml` checks out that exact TensorFold commit into `engine/`.
- `scripts/build-native.sh` invokes TensorFold's `vulkan_m1/build_android_lib.sh`, then builds the Android JNI bridge against `libtensorfold_vulkan.so`.
- The APK packages `libtensorfold_vulkan.so` and `libtensorfold_chat.so`. The bridge calls TensorFold's exported chat ABI.
- The Raphael Vulkan preflight and CPU/OpenCL/NNAPI/Hexagon probes are capability/diagnostic work; they do not substitute another inference engine.

A green `android-native-apk` job is the relevant CI evidence that the pinned TensorFold engine and app JNI integration build and package. It does **not** prove the phone can execute the engine or that a model fits in RAM/VRAM; those require device-side tests.

## llama.cpp workflow: auxiliary, not the app engine

`.github/workflows/raphael-llama-cpp-android.yml` is a separate cross-build experiment for an ARM64 CPU library. It checks out `ggml-org/llama.cpp` into its own directory and runs `scripts/build-llama-cpp-android.sh`. Its artifact is named `llama-cpp-android-arm64-cpu`.

That workflow:
- is not called by `scripts/build-native.sh`;
- does not supply the TensorFold engine checkout or TensorFold JNI bridge;
- does not determine whether the TensorFold APK builds;
- must never be treated as evidence that TensorFold itself compiles, runs, or supports a model.

Some TensorFold-side Hexagon kernel work has source lineage/adaptations from llama.cpp's ggml-hexagon kernels. That is kernel provenance, not a dependency on the llama.cpp runtime or its Android CPU library. Keep attribution and applicable license notices with the adapted code.

## Required reporting language

Report these as separate results:
1. **TensorFold build/package:** pinned engine + JNI + Android APK workflow.
2. **Auxiliary llama.cpp cross-build:** optional independent artifact, not part of TensorFold acceptance.
3. **Raphael hardware execution:** only measured after running TensorFold on the actual device with explicit model, backend, memory, correctness, and thermal results.

Never use a successful llama.cpp workflow as a TensorFold pass or describe llama.cpp as the TensorFold backend.
