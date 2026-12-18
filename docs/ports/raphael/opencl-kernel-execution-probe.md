# Raphael OpenCL kernel execution probe

Issue #11 confirmed that the Xiaomi Mi 9T Pro exposes a Qualcomm OpenCL 2.0 platform and an Adreno device. The earlier inventory-only probe did not prove that the app could create a context, compile a kernel, allocate buffers, enqueue work, or read results.

This change extends the inventory probe with a bounded FP32 vector-add kernel executed independently on each enumerated OpenCL device.

## Test

- Creates an OpenCL context and command queue for the selected device.
- Compiles a minimal OpenCL C 1.2 kernel at runtime.
- Allocates three small buffers and transfers two 257-element input arrays.
- Executes vector addition and reads the output back.
- Compares every output against the CPU result, including a non-workgroup-aligned tail.
- Releases all OpenCL objects on success and failure.
- Reports the failing API stage and OpenCL error code instead of treating inventory as execution success.

## Interpretation

`KERNEL_TEST=PASS` proves only that this tiny OpenCL kernel executed correctly on the reported device. It does not prove that TensorFold's Vulkan shaders can be translated, that OpenCL has enough usable memory for a model, or that a Transformer backend exists. No throughput or sustained thermal claim is made.

The test is intentionally small (257 FP32 elements) to keep memory and runtime impact negligible on Raphael. Device-reported global memory is not treated as currently free memory.

## Raphael acceptance

The Xiaomi report must show `KERNEL_TEST=PASS` for the Adreno device. If it fails, the stage/error pair will direct the next fix. Only after this primitive passes should we prototype a TensorFold-relevant operator and compare it with a CPU reference.

References:
- [OpenCL API specification](https://registry.khronos.org/OpenCL/specs/3.0-unified/html/OpenCL_API.html)
