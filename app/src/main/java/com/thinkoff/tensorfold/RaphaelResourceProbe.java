package com.thinkoff.tensorfold;

import android.app.Activity;
import android.app.ActivityManager;
import android.content.Context;
import android.os.Build;
import android.os.Debug;
import android.os.PowerManager;

import java.util.Locale;

/** Public-API-only process memory and thermal-status snapshot; no sysfs or device writes. */
final class RaphaelResourceProbe {
    private RaphaelResourceProbe() {}

    static String describe(Activity activity) {
        StringBuilder out = new StringBuilder("Raphael resource snapshot (public Android APIs)\n");
        try {
            ActivityManager am = (ActivityManager) activity.getSystemService(Context.ACTIVITY_SERVICE);
            ActivityManager.MemoryInfo mi = new ActivityManager.MemoryInfo();
            if (am != null) {
                am.getMemoryInfo(mi);
                out.append(String.format(Locale.US,
                        "MemTotal: %.1f MiB; MemAvailable: %.1f MiB; lowMemory=%s; threshold=%.1f MiB\n",
                        mi.totalMem / 1048576.0, mi.availMem / 1048576.0, mi.lowMemory,
                        mi.threshold / 1048576.0));
            } else {
                out.append("ActivityManager: unavailable\n");
            }
            out.append(String.format(Locale.US, "Process PSS: %.1f MiB\n",
                    Debug.getPss() / 1024.0));
            Runtime rt = Runtime.getRuntime();
            out.append(String.format(Locale.US,
                    "App heap: used=%.1f MiB; committed=%.1f MiB; max=%.1f MiB\n",
                    (rt.totalMemory() - rt.freeMemory()) / 1048576.0,
                    rt.totalMemory() / 1048576.0, rt.maxMemory() / 1048576.0));
        } catch (RuntimeException e) {
            out.append("Memory snapshot error: ").append(e.getClass().getSimpleName()).append('\n');
        }

        if (Build.VERSION.SDK_INT >= 29) {
            try {
                PowerManager pm = (PowerManager) activity.getSystemService(Context.POWER_SERVICE);
                if (pm != null) {
                    int status = pm.getCurrentThermalStatus();
                    out.append("Android thermal status: ").append(thermalLabel(status))
                            .append(" (").append(status).append(")\n");
                } else {
                    out.append("Android thermal status: unavailable (no PowerManager)\n");
                }
            } catch (RuntimeException e) {
                out.append("Android thermal status unavailable: ")
                        .append(e.getClass().getSimpleName()).append('\n');
            }
        } else {
            out.append("Android thermal status: API requires Android 10+\n");
        }
        out.append("Note: PSS is process-wide; thermal status is a system severity level, not a sensor temperature.\n");
        return out.toString();
    }

    private static String thermalLabel(int status) {
        switch (status) {
            case PowerManager.THERMAL_STATUS_NONE: return "NONE";
            case PowerManager.THERMAL_STATUS_LIGHT: return "LIGHT";
            case PowerManager.THERMAL_STATUS_MODERATE: return "MODERATE";
            case PowerManager.THERMAL_STATUS_SEVERE: return "SEVERE";
            case PowerManager.THERMAL_STATUS_CRITICAL: return "CRITICAL";
            case PowerManager.THERMAL_STATUS_EMERGENCY: return "EMERGENCY";
            case PowerManager.THERMAL_STATUS_SHUTDOWN: return "SHUTDOWN";
            default: return "UNKNOWN";
        }
    }
}
