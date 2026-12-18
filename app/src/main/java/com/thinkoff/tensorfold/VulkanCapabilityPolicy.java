package com.thinkoff.tensorfold;

import java.util.regex.Matcher;
import java.util.regex.Pattern;

/** Fail-closed preflight for the Vulkan requirements of the pinned TensorFold engine. */
final class VulkanCapabilityPolicy {
    enum Status { SUPPORTED, UNSUPPORTED, UNKNOWN }

    private static final Pattern API = Pattern.compile("(?m)^\\s*API: (\\d+)\\.(\\d+)\\.\\d+;");
    private static final Pattern STORAGE16 = Pattern.compile("(?m)^\\s*storageBuffer16BitAccess: (true|false)\\s*$");

    private VulkanCapabilityPolicy() {}

    static Status evaluate(String report) {
        if (report == null || report.trim().isEmpty()) return Status.UNKNOWN;
        Matcher api = API.matcher(report);
        Matcher storage16 = STORAGE16.matcher(report);
        if (!api.find() || !storage16.find()) return Status.UNKNOWN;
        final int major;
        final int minor;
        try {
            major = Integer.parseInt(api.group(1));
            minor = Integer.parseInt(api.group(2));
        } catch (NumberFormatException e) {
            return Status.UNKNOWN;
        }
        if (major < 1 || (major == 1 && minor < 2)) return Status.UNSUPPORTED;
        if (!"true".equals(storage16.group(1))) return Status.UNSUPPORTED;
        return Status.SUPPORTED;
    }
}
