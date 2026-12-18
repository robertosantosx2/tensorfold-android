# Raphael NNAPI graph probe diagnostics

The Raphael report in upstream Android issue #11 showed `MODEL_BUILD_ERROR: 4` (`ANEURALNETWORKS_BAD_DATA`) before any per-device support query could run. The root cause was a wrong operand enum: the probe used value `2` for `INT32`, but NNAPI defines `ANEURALNETWORKS_INT32 = 1` and `ANEURALNETWORKS_UINT32 = 2`. The activation operand was therefore declared as UINT32, making the ADD model invalid and producing `BAD_DATA`. The probe now uses the correct INT32 value. It also reports the exact failing API stage so future construction errors are actionable.

This change reports the exact failing NNAPI API stage and maps the returned status code to its symbolic name. It also uses a one-element `bool` result array for `ANeuralNetworksModel_getSupportedOperationsForDevices`, matching the API's per-operation result contract (the test graph currently contains one operation).

## What the probe does

- Builds a bounded FP32 ADD graph with two four-element inputs, a scalar INT32 `FUSED_NONE` constant, and one four-element output.
- Identifies graph inputs/outputs and finalizes the model.
- Queries ADD support independently for each NNAPI device.
- Compiles explicitly for each supporting device and executes the graph.
- Checks all four output values against the CPU reference with an absolute tolerance of `1e-5`.
- Reports build, support-query, compilation, execution, and parity failures separately.

## Scope and safety

This is a small NNAPI conformance probe, not an LLM/Transformer workload and not evidence that a device can run TensorFold. It allocates only tiny buffers and does not change device settings or persistent state. Android 10/API 29 APIs are resolved dynamically so the app's API 28 minimum remains intact.

## Raphael acceptance

The next device report must show a successful model build and then a per-device result. A successful CPU/reference-device run does not count as DSP/GPU/HTA acceleration. Each Qualcomm target must independently report support, compile, execute, and pass parity before it can be considered a usable backend candidate.

References:
- [Android NNAPI model construction guide](https://developer.android.com/ndk/guides/neuralnetworks)
- [NNAPI reference](https://developer.android.com/ndk/reference/group/neural-networks)
