package com.thinkoff.tensorfold;

/** NNAPI device inventory plus a bounded FP32 ADD graph probe; not an LLM workload. */
final class NnapiProbe {
    private static boolean loaded;
    private static String report;
    private NnapiProbe() {}

    static synchronized String describe() {
        if (report != null) return report;
        try {
            if (!loaded) {
                System.loadLibrary("tensorfold_nnapi_probe");
                loaded = true;
            }
            report = probeNative() + "\n" + probeGraphNative();
        } catch (LinkageError | RuntimeException e) {
            report = "NNAPI capability probe unavailable: " + e.getMessage();
        }
        return report;
    }

    private static native String probeNative();
    private static native String probeGraphNative();
}
