package com.thinkoff.tensorfold;

import java.util.Locale;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

/** Pure, conservative admission warning for the small dense models. This never blocks a download. */
final class ModelDeviceAdmission {
    enum Level { LIKELY, UNTESTED, TOO_OLD }

    static final class Verdict {
        final Level level;
        final String reason;
        Verdict(Level level, String reason) {
            this.level = level;
            this.reason = reason;
        }
    }

    /** Small-model success has only been demonstrated on Adreno 840-class devices with at least 10 GB reported RAM. */
    static final int SMALLEST_TESTED_ADRENO = 840;
    static final long SMALLEST_TESTED_RAM_BYTES = 10_000L * 1024 * 1024;
    static final int REQUIRED_VULKAN = 0x00402000; // VK_API_VERSION_1_2
    private static final Pattern ADRENO = Pattern.compile("Adreno[^0-9]*([0-9]{3})");

    private ModelDeviceAdmission() {}

    static Verdict judgeSmall(String gpu, long ramBytes, boolean vulkan12) {
        if (!vulkan12) {
            return new Verdict(Level.TOO_OLD,
                    "This phone doesn't report Vulkan 1.2, which the model's GPU code needs.");
        }

        Matcher matcher = ADRENO.matcher(gpu == null ? "" : gpu);
        Integer adreno = matcher.find() ? Integer.valueOf(matcher.group(1)) : null;
        boolean gpuBelowBaseline = adreno == null || adreno < SMALLEST_TESTED_ADRENO;
        boolean ramBelowBaseline = ramBytes <= 0 || ramBytes < SMALLEST_TESTED_RAM_BYTES;

        if (!gpuBelowBaseline && !ramBelowBaseline) return new Verdict(Level.LIKELY, "");

        StringBuilder reason = new StringBuilder("Not validated on this device: ");
        if (gpuBelowBaseline) {
            if (adreno == null) {
                reason.append(gpu == null || gpu.isBlank() ? "the GPU is unidentified" : gpu + " is not in the tested Adreno family");
            } else {
                reason.append("Adreno ").append(adreno).append(" is below the smallest tested GPU (Adreno ")
                        .append(SMALLEST_TESTED_ADRENO).append(')');
            }
        }
        if (gpuBelowBaseline && ramBelowBaseline) reason.append("; ");
        if (ramBelowBaseline) {
            if (ramBytes <= 0) reason.append("reported RAM is unavailable");
            else reason.append(String.format(Locale.US, "reported RAM is %.1f GiB, below the %.1f GiB tested baseline",
                    ramBytes / 1073741824.0, SMALLEST_TESTED_RAM_BYTES / 1073741824.0));
        }
        reason.append(". Download is allowed, but successful model loading and inference are unverified.");
        return new Verdict(Level.UNTESTED, reason.toString());
    }
}
