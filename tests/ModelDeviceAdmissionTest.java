package com.thinkoff.tensorfold;

public final class ModelDeviceAdmissionTest {
    private static void check(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }

    public static void main(String[] args) {
        long sixGiB = 6L * 1024 * 1024 * 1024;
        long twelveGiB = 12L * 1024 * 1024 * 1024;

        ModelDeviceAdmission.Verdict raphael =
                ModelDeviceAdmission.judgeSmall("Qualcomm Adreno 640", sixGiB, true);
        check(raphael.level == ModelDeviceAdmission.Level.UNTESTED, "Raphael must remain untested, not falsely supported");
        check(raphael.reason.contains("Adreno 640") && raphael.reason.contains("Adreno 840"), "GPU evidence is explicit");
        check(raphael.reason.contains("6.0 GiB") && raphael.reason.contains("9.8 GiB"), "RAM evidence is explicit");
        check(raphael.reason.contains("Download is allowed") && raphael.reason.contains("unverified"), "warning is non-blocking");

        ModelDeviceAdmission.Verdict tested =
                ModelDeviceAdmission.judgeSmall("Adreno 840", twelveGiB, true);
        check(tested.level == ModelDeviceAdmission.Level.LIKELY && tested.reason.isEmpty(), "known tested baseline");

        ModelDeviceAdmission.Verdict oldGpu =
                ModelDeviceAdmission.judgeSmall("Adreno 750", twelveGiB, true);
        check(oldGpu.level == ModelDeviceAdmission.Level.UNTESTED, "older GPU is untested, not rejected");

        ModelDeviceAdmission.Verdict unknownGpu =
                ModelDeviceAdmission.judgeSmall("Mali-G71", 8L * 1024 * 1024 * 1024, true);
        check(unknownGpu.level == ModelDeviceAdmission.Level.UNTESTED, "other GPU is untested");

        ModelDeviceAdmission.Verdict noVulkan =
                ModelDeviceAdmission.judgeSmall("Adreno 840", twelveGiB, false);
        check(noVulkan.level == ModelDeviceAdmission.Level.TOO_OLD, "missing required Vulkan remains rejected");

        System.out.println("ModelDeviceAdmissionTest: 5 scenarios passed");
    }
}
