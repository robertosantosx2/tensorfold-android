# Raphael NNAPI capability probe

Status: **ANDROID API AVAILABLE / VENDOR DRIVER NOT IDENTIFIED**  
Target: Xiaomi Mi 9T Pro (raphael), Android 10 / API 29.

## Evidence

Android 10 exposes the Neural Networks API (NNAPI) at platform level. The device's read-only service inventory did not show a neural/NNAPI service; filtered Qualcomm services included unrelated DPM, location, and performance services. This is inconclusive: service names and registration mechanisms vary, and a device may expose no NNAPI accelerator while still providing the Android API.

The firmware contains `unnhal-acc-hta.so`, but its presence does not establish a registered NNAPI device or a supported public application interface.

## Probe implementation

Add an opt-in JNI probe using the public NDK NNAPI API available at the app's minSdk/API level:

- Call `ANeuralNetworks_getDeviceCount`.
- For each device, query name, version, type, and extension metadata where available in the pinned NDK.
- Query supported operations for a deliberately small set of representative operations (for example ADD, MUL, FULLY_CONNECTED, CONV_2D, and softmax), reporting each independently.
- Record query errors separately from a valid zero-device result.
- Do not compile or execute a model in the enumeration phase.
- Do not assume that a device named Qualcomm, HTA, or GPU is necessarily suitable for transformer inference.

If a device is exposed, a later opt-in execution test may use a tiny deterministic graph, bounded tensors, CPU reference outputs, and explicit timeout/error handling. That test must be a separate change.

## Compatibility

- Android 10 / API 29 is the baseline; no API 31-only methods.
- Use NDK public headers and link only the public NNAPI library.
- No dependency on proprietary Qualcomm libraries.
- No permissions, root, or device configuration changes.
- A zero-device result must remain a valid report, not an app error.

## Acceptance

CI compiles the JNI probe for `arm64-v8a` with the pinned NDK and tests report formatting/policy on the host. A device run records the count and per-device capabilities. NNAPI is not an available backend until an execution graph passes numerical parity and performance/memory evaluation.

## Current conclusion

Keep NNAPI as an independent optional backend candidate. Do not infer driver absence solely from the current service-list output, and do not claim accelerator availability until NDK enumeration and execution are measured on raphael.
