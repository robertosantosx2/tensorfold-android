package com.thinkoff.tensorfold;

public final class VulkanCapabilityPolicyTest {
    private static void check(VulkanCapabilityPolicy.Status actual, VulkanCapabilityPolicy.Status expected, String message) {
        if (actual != expected) throw new AssertionError(message + ": expected " + expected + ", got " + actual);
    }

    public static void main(String[] args) {
        check(VulkanCapabilityPolicy.evaluate("Device 0: Adreno\\n  API: 1.1.87; driverVersion: 1\\n  storageBuffer16BitAccess: false"),
                VulkanCapabilityPolicy.Status.UNSUPPORTED, "Vulkan 1.1 is below the engine's 1.2 requirement");
        check(VulkanCapabilityPolicy.evaluate("Device 0: GPU\\n  API: 1.2.0; driverVersion: 1\\n  storageBuffer16BitAccess: false"),
                VulkanCapabilityPolicy.Status.UNSUPPORTED, "missing 16-bit storage support blocks the engine");
        check(VulkanCapabilityPolicy.evaluate("Device 0: GPU\\n  API: 1.3.280; driverVersion: 1\\n  storageBuffer16BitAccess: true"),
                VulkanCapabilityPolicy.Status.SUPPORTED, "all mandatory reported capabilities pass");
        check(VulkanCapabilityPolicy.evaluate("Vulkan capability probe unavailable"),
                VulkanCapabilityPolicy.Status.UNKNOWN, "probe failures fail closed");
        check(VulkanCapabilityPolicy.evaluate("Device 0: GPU\\n  API: unknown\\n  storageBuffer16BitAccess: true"),
                VulkanCapabilityPolicy.Status.UNKNOWN, "malformed API version is unknown");
        check(VulkanCapabilityPolicy.evaluate("Device 0: GPU\\n  API: 1.2.0; driverVersion: 1"),
                VulkanCapabilityPolicy.Status.UNKNOWN, "missing feature report is unknown");
    }
}
