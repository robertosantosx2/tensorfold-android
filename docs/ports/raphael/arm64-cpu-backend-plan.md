# Raphael ARM64 CPU backend plan

Status: **CPU FEATURES CONFIRMED / TENSORFOLD CPU EXECUTION NOT IMPLEMENTED OR MEASURED**  
Target: Xiaomi Mi 9T Pro (raphael), Snapdragon 855, Android 10 / API 29, arm64-v8a.

## Device evidence

The device's `/proc/cpuinfo` reports these AArch64 features on sampled cores:

`fp asimd evtstrm aes pmull sha1 sha2 crc32 atomics fphp asimdhp cpuid asimdrdm lrcpc dcpop asimddp`

This confirms Advanced SIMD (NEON), half-precision scalar/vector arithmetic, and dot-product instructions are advertised by the running kernel. It does not measure throughput or prove that TensorFold currently has a usable CPU inference backend.

## Backend strategy

Build a portable scalar reference first, then dispatch to independently tested AArch64 kernels:

1. **Baseline NEON:** vector loads/stores, activation, reductions, elementwise operations, and quantized dot products where formats permit.
2. **FP16:** use FP16 arithmetic only after runtime feature detection and numerical tests; distinguish FP16 storage from FP16 accumulation.
3. **Dot-product:** compile a separate `asimddp` translation unit using `SDOT/UDOT` intrinsics when compiler support exists. Runtime dispatch must check the actual HWCAP bit (for example `HWCAP_ASIMDDP`) before calling it.
4. **Fallback:** scalar AArch64 implementation for unsupported instructions or compiler configurations.

Do not infer the exact microarchitecture from CPU part values or feature strings alone. Keep kernels independent from the model graph until operator contracts and tensor layouts are known.

## Required operator sequence

Start with exact, bounded unit tests for:
- vector add / multiply / activation;
- FP16 convert, multiply, and accumulation;
- int8 dot products with explicit zero points and scales;
- row-wise reductions and RMSNorm;
- quantized matrix-vector multiplication;
- only then attention and MoE-specific operators.

Every optimized kernel must compare against a scalar reference across tails, unaligned sizes, zero-length/one-element edge cases, overflow boundaries, and randomized deterministic inputs. Use tolerances appropriate to each datatype and document accumulation order.

## Performance and thermal validation

Measure warm-up separately from steady state. Record wall time, CPU time, thread count, governor/frequency if readable, RSS/PSS, available memory, and thermal-zone readings before and after bounded runs. Repeat long enough to detect frequency collapse, but never execute an unbounded stress test. Avoid pinning all cores or overriding governor/thermal controls.

## Integration gates

- No CPU backend is advertised until a complete operator path for at least one supported model is wired and parity-tested.
- CPU thread count and scratch memory must be budgeted against the phone's 6 GB RAM class and dynamic `MemAvailable`.
- A CPU backend is not a guarantee that LFM3-1.7B fits or performs acceptably.
- Vulkan remains rejected by the current device capability gate.
- No model load or performance number is claimed by this design document.

## Next implementation step

Inspect the pinned engine's existing scalar/CPU kernels and tensor abstractions before adding duplicate kernels. Prefer adapting reusable upstream code over creating a parallel operator stack.
