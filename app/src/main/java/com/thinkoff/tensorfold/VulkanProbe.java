package com.thinkoff.tensorfold;

/** Explicit, read-only Vulkan inventory. Called only when the user copies diagnostics. */
final class VulkanProbe {
    private static boolean loaded;
    private static String cachedReport;

    private VulkanProbe() {}

    static synchronized String describe() {
        if (cachedReport != null) return cachedReport;
        try {
            if (!loaded) {
                System.loadLibrary("tensorfold_vulkan_probe");
                loaded = true;
            }
            cachedReport = probeNative();
        } catch (LinkageError | RuntimeException e) {
            cachedReport = "Vulkan capability probe unavailable: " + e.getMessage();
        }
        return cachedReport;
    }

    private static native String probeNative();
}
