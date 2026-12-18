#include <jni.h>
#include <arm_neon.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/auxv.h>
#include <asm/hwcap.h>

JNIEXPORT jstring JNICALL
Java_com_thinkoff_tensorfold_CpuProbe_probeNative(JNIEnv *env, jclass cls) {
    (void)cls;
    float a[257], b[257], ref[257], got[257];
    for (int i = 0; i < 257; ++i) { a[i] = (float)i * 0.25f - 9.0f; b[i] = (float)i * -0.125f + 2.0f; }
    for (int i = 0; i < 257; ++i) ref[i] = a[i] + b[i];
    int i = 0;
    for (; i + 4 <= 257; i += 4) {
        float32x4_t va = vld1q_f32(a + i), vb = vld1q_f32(b + i);
        vst1q_f32(got + i, vaddq_f32(va, vb));
    }
    for (; i < 257; ++i) got[i] = a[i] + b[i];
    int mismatches = 0;
    for (i = 0; i < 257; ++i) if (got[i] != ref[i]) ++mismatches;
    unsigned long hw = getauxval(AT_HWCAP);
    int neon = (hw & HWCAP_ASIMD) != 0;
#ifdef HWCAP_ASIMDDP
    int dot = (hw & HWCAP_ASIMDDP) != 0;
#else
    int dot = -1;
#endif
    char out[512];
    snprintf(out, sizeof(out),
             "ARM64 CPU primitive probe\nNEON runtime feature: %s\nDot-product HWCAP: %s\n"
             "NEON vector-add: %s (257 elements, tail covered, mismatches=%d)\n"
             "Scope: primitive correctness only; no model inference or throughput claim.\n",
             neon ? "yes" : "no", dot < 0 ? "not exposed by NDK headers" : (dot ? "yes" : "no"),
             mismatches ? "FAIL" : "PASS", mismatches);
    return (*env)->NewStringUTF(env, out);
}
