package com.thinkoff.tensorfold;

public final class RecognitionModePolicyTest {
    private static void check(RecognitionModePolicy.Mode actual, RecognitionModePolicy.Mode expected, String message) {
        if (actual != expected) throw new AssertionError(message + ": expected " + expected + ", got " + actual);
    }

    public static void main(String[] args) {
        check(RecognitionModePolicy.select(29, true, false), RecognitionModePolicy.Mode.SYSTEM_SERVICE,
                "Android 10 uses the system recognition service");
        check(RecognitionModePolicy.select(30, true, false), RecognitionModePolicy.Mode.SYSTEM_SERVICE,
                "Android 11 uses the system recognition service");
        check(RecognitionModePolicy.select(31, true, true), RecognitionModePolicy.Mode.ON_DEVICE,
                "Android 12 prefers the on-device recognizer when available");
        check(RecognitionModePolicy.select(31, true, false), RecognitionModePolicy.Mode.SYSTEM_SERVICE,
                "newer Android falls back when on-device recognition is unavailable");
        check(RecognitionModePolicy.select(35, false, false), RecognitionModePolicy.Mode.NONE,
                "missing recognition service disables voice input");
    }
}
