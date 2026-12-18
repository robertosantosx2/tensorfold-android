package com.thinkoff.tensorfold;

/** Bounded CPU SIMD primitive test against a scalar reference. */
final class CpuProbe {
    private static boolean loaded;
    private static String report;
    private CpuProbe() {}

    static synchronized String describe() {
        if (report != null) return report;
        try {
            if (!loaded) {
                System.loadLibrary("tensorfold_cpu_probe");
                loaded = true;
            }
            report = probeNative();
        } catch (LinkageError | RuntimeException e) {
            report = "ARM64 CPU probe unavailable: " + e.getMessage();
        }
        return report;
    }

    private static native String probeNative();
}
