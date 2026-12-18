# Raphael compute backend contract

Status: **ARCHITECTURE BASELINE / NO NEW BACKEND CLAIMED AVAILABLE**  
Target: Xiaomi Mi 9T Pro (raphael), Android 10, Snapdragon 855, Adreno 640, Hexagon 690 family.

## Purpose

Define one capability and admission contract for CPU, OpenCL, Hexagon/HTA, NNAPI, and Vulkan. A backend is selectable only after it reports verified capabilities and passes the relevant execution/parity gates. Merely finding a shared library, Android API, thermal sensor, or hardware block is not sufficient.

## Backend states

- `UNAVAILABLE`: loader, public API, or required device is absent.
- `PRESENT_UNVERIFIED`: hardware/library/API is observed but execution has not been demonstrated.
- `PROBE_FAILED`: a probe ran and failed; preserve the reason.
- `PROBE_PASSED`: bounded primitive executed and matched its reference.
- `OPERATOR_VALIDATED`: required operator set passed correctness tests.
- `MODEL_VALIDATED`: a complete model path passed load, generation, memory, and stability tests.
- `DISABLED_BY_POLICY`: safety/resource policy prevents use.

Do not collapse these states into a single boolean.

## Capability record

Every backend should report:

- stable backend identifier and implementation/version;
- availability state and diagnostic reason;
- device identity, API/runtime version, driver version;
- supported datatypes, layouts, operations, and limits;
- maximum allocation and usable memory estimate (if available);
- alignment, work-group/thread limits, and synchronization model;
- required libraries, public APIs, permissions, and linker namespace constraints;
- probe result, reference implementation, tolerances, and test coverage;
- thermal/power policy hooks and known limitations.

Missing fields must be explicit unknowns, not guessed defaults.

## Memory and scheduling rules

- Maintain a global memory budget, not independent per-backend allocations.
- Reserve headroom for Android, Java heap, app native allocations, model loading peaks, voice, and Connect.
- Treat GPU heaps as advertised capacity, not free memory.
- Use bounded scratch buffers and release temporary allocations promptly.
- Serialize model load and high-memory prefill until peak overlap is measured.
- Sample thermal status/zones before and after bounded workloads; never override system thermal policy.
- Start with one execution backend per operator. Cross-device partitioning requires explicit tensor-transfer costs, synchronization, and parity tests.

## Backend admission

1. Capability enumeration succeeds.
2. Bounded primitive executes.
3. Numerical parity passes against CPU reference.
4. Required operator coverage passes.
5. Memory peak and failure cleanup are measured.
6. Sustained performance/thermal behavior is acceptable.
7. Only then may the scheduler select the backend for the validated workload.

A backend may remain available for one operation without being eligible for a full model.

## Raphael current snapshot

| Backend | Evidence | State |
|---|---|---|
| ARM64 CPU | NEON, FP16, dot-product advertised by kernel | PRESENT_UNVERIFIED |
| Adreno OpenCL | `/vendor/lib64/libOpenCL.so` exists | PRESENT_UNVERIFIED |
| Hexagon / HTA | FastRPC, HTA runtime/controller, HTA NN HAL library exist | PRESENT_UNVERIFIED |
| NNAPI | Android 10 API exists; vendor device count unknown | PRESENT_UNVERIFIED |
| Vulkan TensorFold engine | Vulkan 1.1.87; 16-bit storage false; engine requires 1.2 + feature | DISABLED_BY_POLICY |

## Non-goals

This contract does not promise that all accelerators can be combined simultaneously, that current proprietary Qualcomm runtimes support SM8150, or that a 1.7B model fits the device. It is an admission framework, not a performance claim.
