# Raphael OpenCL matrix-multiply parity probe

The OpenCL diagnostic runs two bounded kernels per enumerated device:

- A 257-element FP32 vector addition smoke test.
- A 2x3 by 3x2 FP32 matrix multiplication, compared with the CPU result [58, 64, 139, 154].

Both tests allocate tiny buffers, finish synchronously, compare finite outputs with an absolute tolerance of 1e-5, and release all OpenCL resources. The matrix case is a first dense-projection-shaped arithmetic check, not a quantized LFM3 operator, a performance benchmark, or evidence that the full model can execute on OpenCL.

The next acceptance step is to compare TensorFold's Q4/Q8 group-64 projection and LFM3 layer intermediates before selecting OpenCL as an inference backend.
