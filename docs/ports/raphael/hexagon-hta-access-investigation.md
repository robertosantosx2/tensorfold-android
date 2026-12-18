# Raphael Hexagon / HTA access investigation

Status: **FIRMWARE COMPONENTS CONFIRMED / APPLICATION ACCESS UNPROVEN**  
Target: Xiaomi Mi 9T Pro (raphael), Snapdragon 855 / SM8150, Android 10.

## Device evidence

Read-only ADB inventory found:

- `/vendor/lib64/libadsprpc.so`
- `/vendor/lib64/libcdsprpc.so`
- `/vendor/lib64/libhta_controller.so`
- `/vendor/lib64/libhta_hexagon_runtime.so`
- `/vendor/lib64/unnhal-acc-hta.so`

Thermal zones also expose `q6-hvx-usr`, `cmpss-usr`, and `npu-usr`. These names support the existence of Qualcomm DSP/HTA-related firmware paths and sensors. They do not prove that third-party applications can open the RPC domains or submit workloads.

The NNAPI service inventory did not show a neural service. This does not invalidate the HTA libraries: the firmware may use a private HAL, a vendor service, or an interface not surfaced by the current service-list filter.

## Investigation plan

Proceed in strictly read-only stages:

1. Inspect ELF class, machine, SONAME, DT_NEEDED, exported symbols, and build IDs for the five libraries. Do not copy proprietary blobs into the repository.
2. Enumerate vendor service-manager registrations and inspect accessible VINTF manifests, init service declarations, and HAL manifests for HTA, neural, DSP, FastRPC, and Qualcomm AI names.
3. Inspect the app's linker namespace visibility and the manifest's optional native-library declarations. A library's existence under `/vendor/lib64` is not proof that an ordinary app can load it.
4. Identify required DSP skeletons, signed firmware, RPC domains, URI/PD, and version compatibility from local metadata. Do not invoke unknown RPC functions.
5. Compare available symbols and ABI requirements with documented legacy Qualcomm SNPE / Hexagon SDK interfaces for SM8150. Do not assume current QAIRT support for Snapdragon 855.
6. Only after ABI, permissions, and a documented safe entry point are established, design a minimal no-op or bounded vector test. No model execution in this phase.

## Safety and compatibility boundaries

- No root, bootloader unlock, firmware flashing, partition writes, or service reconfiguration.
- No direct invocation of undocumented FastRPC or HTA entry points.
- No shipping or redistribution of Qualcomm proprietary libraries or firmware.
- Treat SELinux denials, inaccessible linker namespaces, and missing DSP skeletons as definitive application-access blockers unless a supported public interface is found.

## Decision criteria

| Result | Decision |
|---|---|
| Libraries present only | Continue ABI/service research; no backend claim. |
| Publicly callable, version-matched runtime | Build an isolated capability probe. |
| RPC works but operator API unavailable | Keep as research; do not integrate into TensorFold. |
| Supported operator API plus parity tests | Prototype a Hexagon backend behind an explicit feature gate. |

## Current conclusion

Hexagon/HTA is a high-value research path, not yet an available TensorFold compute backend. The existing engine pin mentions an HMX prefill skeleton built with Hexagon SDK tools; that artifact is separate from proof that the Android application can access the firmware's HTA runtime. Keep those claims distinct.
