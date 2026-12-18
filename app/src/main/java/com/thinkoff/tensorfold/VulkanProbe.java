package com.thinkoff.tensorfold;

/** Explicit, read-only Vulkan inventory. Called only when the user copies diagnostics. */
final class VulkanProbe {
    private static boolean loaded;

    private VulkanProbe() {}

    static String describe() {
        try {
            if (!loaded) {
                System.loadLibrary("tensorfold_vulkan_probe");
                loaded = true;
            }
            return probeNative();
        } catch (LinkageError | RuntimeException e) {
            return "Vulkan capability probe unavailable: " + e.getMessage();
        }
    }

    private static native String probeNative();
}
