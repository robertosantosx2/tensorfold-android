# Raphael Adreno 640 OpenCL probe

Status: **DESIGN READY / DEVICE EXECUTION PENDING**  
Target: Xiaomi Mi 9T Pro (raphael), Android 10 / API 29, Snapdragon 855, Adreno 640.

## Evidence

The device inventory reports `/vendor/lib64/libOpenCL.so` (120456 bytes). This proves that a vendor OpenCL loader library is installed; it does **not** prove that an app can load it through Android's linker namespaces, that a platform/device is enumerated, or that a usable compiler and queue are available.

The Vulkan 1.2 engine path is independently rejected on this device (Vulkan 1.1.87 and `storageBuffer16BitAccess=false`). OpenCL must therefore be evaluated as a separate backend, not treated as a Vulkan fallback.

## Probe contract

Implement an opt-in, read-only JNI probe in its own shared library. Resolve OpenCL entry points dynamically; do not link the app against an assumed vendor SDK or hard-code a vendor library path. The probe must:

1. Report loader open/resolve errors distinctly from an empty platform list.
2. Enumerate all platforms and devices, recording platform/vendor/version, device name/vendor/version, OpenCL C version, extensions, device type, global memory, max allocation, compute units, work-group limits, and image support.
3. Create a context and command queue only for a selected device after enumeration succeeds.
4. Compile a tiny deterministic vector-add kernel at runtime, execute it on bounded buffers, read results back, and compare every element against a CPU reference.
5. Record build logs on failure; cap all allocations and source/output lengths.
6. Release every OpenCL object and buffer on all exit paths.
7. Never load a model, mutate device settings, or persist vendor data beyond the user-requested diagnostic report.

The diagnostic must distinguish `LOADER_MISSING`, `SYMBOL_MISSING`, `NO_PLATFORM`, `NO_DEVICE`, `CONTEXT_FAILED`, `COMPILER_FAILED`, `KERNEL_FAILED`, `RESULT_MISMATCH`, and `PASS`. A successful vector-add is only proof of basic OpenCL execution, not proof that TensorFold operators or LFM3 are supported.

## Android constraints

- Keep ABI `arm64-v8a`, minSdk 28, and Android 10 compatibility.
- Use `dlopen`/dynamic symbol lookup so the app remains installable on devices without OpenCL.
- Treat linker namespace and SELinux denials as expected diagnostic outcomes; do not request privileged access.
- Do not add a required manifest native-library declaration for OpenCL.
- The probe must be opt-in and must never run during model startup.

## Acceptance

- CI compiles the probe with the pinned NDK and runs host-side policy/parser tests.
- A device report includes exact platform/device/compiler strings and the vector-add verdict.
- No GPU memory allocation or kernel dispatch occurs unless the user explicitly starts the diagnostic.
- No TensorFold backend is marked available until numerical parity and operator coverage are independently demonstrated.

## Next implementation gate

After this design is reviewed, add the JNI implementation and diagnostics UI as a separate code change. Device execution remains pending until a new APK is installed and the user explicitly runs the probe.
