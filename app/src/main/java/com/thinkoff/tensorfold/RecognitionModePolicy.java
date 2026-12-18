package com.thinkoff.tensorfold;

/** Selects the best recognizer supported by the Android release and installed services. */
final class RecognitionModePolicy {
    enum Mode { NONE, SYSTEM_SERVICE, ON_DEVICE }

    private RecognitionModePolicy() {}

    static Mode select(int sdk, boolean serviceAvailable, boolean onDeviceAvailable) {
        if (!serviceAvailable) return Mode.NONE;
        return sdk >= 31 && onDeviceAvailable ? Mode.ON_DEVICE : Mode.SYSTEM_SERVICE;
    }
}
