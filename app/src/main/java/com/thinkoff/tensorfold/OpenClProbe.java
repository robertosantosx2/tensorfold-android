package com.thinkoff.tensorfold;

/** Explicit OpenCL loader/platform/device inventory. Does not create contexts or run kernels. */
final class OpenClProbe {
    private static boolean loaded;
    private static String report;
    private OpenClProbe() {}

    static synchronized String describe() {
        if (report != null) return report;
        try {
            if (!loaded) {
                System.loadLibrary("tensorfold_opencl_probe");
                loaded = true;
            }
            report = probeNative();
        } catch (LinkageError | RuntimeException e) {
            report = "OpenCL capability probe unavailable: " + e.getMessage();
        }
        return report;
    }

    private static native String probeNative();
}
