# Raphael NNAPI FP32 batch-matmul probe

The graph diagnostic retains its FP32 ADD smoke test and adds a separate NNAPI BATCH_MATMUL graph:

- A is 2x3 and B is 3x2, both FP32.
- Both adjoint flags are scalar BOOL constants set to false.
- The output is compared with the CPU reference [58, 64, 139, 154] at absolute tolerance 1e-5.
- Support, compilation and execution are queried per enumerated NNAPI device, with explicit stage/error reporting.

This tests a basic dense projection-shaped operator through NNAPI device assignment. It does not test quantized Q4/Q8, FP16, large tensors, fused Transformer blocks, LFM3 layer parity, or a full model. A device reporting PASS is only evidence for this small FP32 graph.
