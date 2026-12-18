package com.thinkoff.tensorfold;

/** Explicit NNAPI device inventory; does not compile or execute a model. */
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
            report = probeNative() + "\\n" + probeGraphNative();
        } catch (LinkageError | RuntimeException e) {
            report = "NNAPI capability probe unavailable: " + e.getMessage();
        }
        return report;
    }

    private static native String probeNative();\n    private static native String probeGraphNative();
}
