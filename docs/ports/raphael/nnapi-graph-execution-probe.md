# Raphael NNAPI graph execution probe

This probe extends the read-only device inventory with a deliberately tiny NNAPI graph: two four-element FP32 tensors, one ADD operation, and one FP32 output tensor.

For each enumerated NNAPI device it:
- asks `ANeuralNetworksModel_getSupportedOperationsForDevices` whether the graph is supported;
- creates a compilation explicitly targeting that one device;
- executes the graph with fixed inputs;
- compares the output against the CPU reference and reports maximum absolute error.

All NNAPI symbols are resolved dynamically from `libneuralnetworks.so`. Missing symbols, compile failures, execution failures, and parity failures remain distinct outcomes. The probe does not load an LLM, allocate large tensors, change device settings, or claim that support for ADD implies support for transformer operators.
