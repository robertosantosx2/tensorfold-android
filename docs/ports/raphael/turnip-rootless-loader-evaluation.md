# Raphael rootless Turnip driver evaluation

**Status: investigation / integration design only. No driver is bundled, loaded, installed, or tested on the phone by this change.**

## Device and current blocker

Target: Xiaomi Mi 9T Pro (`raphael`), Snapdragon 855 / SM8150, Adreno 640, Android 10 (API 29).

The existing stock Vulkan probe on this phone reports Vulkan 1.1.87 and
`storageBuffer16BitAccess=false`. TensorFold's current dense Vulkan path
requires Vulkan 1.2 and 16-bit storage-buffer access, so the existing
fail-closed preflight is correct and must not be weakened.

A custom Mesa Turnip driver is worth evaluating because community Android
builds publish Adreno 6xx drivers and a public compatibility matrix records
Adreno 640 / Snapdragon 855-class testing on a Galaxy S10. This is adjacent
hardware evidence, not proof for raphael, MIUI Android 10, or this kernel.

## Candidate projects

- [faux123/turnip-faux123-driver](https://github.com/faux123/turnip-faux123-driver):
  strongest public Adreno 640 / Snapdragon 855-class evidence found so far;
  its matrix must be checked at a pinned revision before any use.
- [nihui/mesa-turnip-android-driver](https://github.com/nihui/mesa-turnip-android-driver):
  documents loading a private Turnip library through an application-side
  Vulkan loader; its ncnn simplevk example is a reference, not a drop-in
  TensorFold integration.
- [GameNative/mesa-turnip](https://github.com/GameNative/mesa-turnip):
  Mesa/Turnip Android build and packaging pipeline.
- [TomerGamerTV/adreno-vulkan-drivers](https://github.com/TomerGamerTV/adreno-vulkan-drivers):
  Android 10+ / Adreno 6xx package builds; exact SM8150 compatibility remains
  unverified.
- [bylaws/libadrenotools](https://github.com/bylaws/libadrenotools):
  reference for application-private driver loading. It requires explicit
  integration in the host app and is not a universal system driver switch.

## Critical limitation

A newer Vulkan API version reported by Turnip cannot manufacture a hardware
feature that the Adreno 640 implementation does not expose. In particular,
if Turnip also reports `storageBuffer16BitAccess=false`, the existing dense
TensorFold Vulkan path remains incompatible. Do not equate Vulkan 1.2/1.3
enumeration with 16-bit storage support.

Therefore the first useful experiment is a capability-only loader probe,
not model startup.

## Proposed staged implementation

1. Pin a specific Turnip release/source commit and record its license,
   Android API floor, ABI, firmware assumptions, package hash and provenance.
2. Build an optional app-private driver payload for arm64-v8a. Do not replace
   `/vendor/lib64`, alter global Vulkan settings, require root, or install a
   Magisk module.
3. Add a private loader abstraction in the Android native layer. Keep the
   stock system loader as the default and fallback. Never change the process
   loader globally for unrelated code.
4. Enumerate Vulkan instance/device/extensions/features and report:
   driver identity, API version, vendor/device IDs, `storageBuffer16BitAccess`,
   descriptor limits, push-constant limits, storage-buffer range and alignment.
5. Compare stock and private-driver capability reports on the same APK.
   The first probe must stop before TensorFold engine/device/pipeline creation.
6. Only if the complete existing engine contract passes, add a separate,
   explicit opt-in runtime experiment. Preserve the stock path and fail closed
   on every missing feature or loader error.

## Acceptance and stop conditions

- Build and package the optional loader for Android API 29 / arm64-v8a.
- Verify that stock Vulkan behavior is unchanged when the option is disabled.
- Verify that private-driver loading failure falls back to stock enumeration
  without crashing or changing system state.
- Confirm the exact Adreno 640 device identity and all TensorFold feature gates.
- Do not claim TensorFold inference unless a later, separately reviewed
  model-level parity and thermal/memory test passes.
- Stop the GPU-engine track if the private driver still lacks 16-bit storage.
  Continue the CPU/OpenCL paths rather than weakening the gate.

## Safety boundary

This work is app-private and read-only with respect to the phone. No bootloader
unlock, root, Magisk, firmware/kernel/partition modification, system driver
replacement, ADB install, or device-side test is included or authorized here.
