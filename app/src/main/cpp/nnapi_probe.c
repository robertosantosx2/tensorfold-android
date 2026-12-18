#include <jni.h>
#include <android/NeuralNetworks.h>
#include <stdio.h>
#include <string.h>

JNIEXPORT jstring JNICALL
Java_com_thinkoff_tensorfold_NnapiProbe_probeNative(JNIEnv *env, jclass cls) {
    (void) cls;
    char out[8192] = "NNAPI capability probe (enumeration only)\n";
    uint32_t count = 0;
    int result = ANeuralNetworks_getDeviceCount(&count);
    if (result != ANEURALNETWORKS_NO_ERROR) {
        snprintf(out + strlen(out), sizeof(out) - strlen(out),
                 "STATUS: API_ERROR (%d)\n", result);
        return (*env)->NewStringUTF(env, out);
    }
    snprintf(out + strlen(out), sizeof(out) - strlen(out),
             "STATUS: ENUMERATED\nDevice count: %u\n", count);
    static const int ops[] = {
        ANEURALNETWORKS_ADD, ANEURALNETWORKS_MUL,
        ANEURALNETWORKS_FULLY_CONNECTED, ANEURALNETWORKS_CONV_2D,
        ANEURALNETWORKS_SOFTMAX
    };
    static const char *names[] = {"ADD", "MUL", "FULLY_CONNECTED", "CONV_2D", "SOFTMAX"};
    for (uint32_t i = 0; i < count; ++i) {
        ANeuralNetworksDevice *device = NULL;
        result = ANeuralNetworks_getDevice(i, &device);
        if (result != ANEURALNETWORKS_NO_ERROR || !device) {
            snprintf(out + strlen(out), sizeof(out) - strlen(out),
                     "device[%u]: query failed (%d)\n", i, result);
            continue;
        }
        const char *name = NULL, *version = NULL;
        int type = -1;
        ANeuralNetworksDevice_getName(device, &name);
        ANeuralNetworksDevice_getVersion(device, &version);
        ANeuralNetworksDevice_getType(device, &type);
        snprintf(out + strlen(out), sizeof(out) - strlen(out),
                 "device[%u]: %s; version=%s; type=%d\n", i,
                 name ? name : "unknown", version ? version : "unknown", type);
        for (size_t op = 0; op < sizeof(ops)/sizeof(ops[0]); ++op) {
            bool supported = false;
            result = ANeuralNetworksDevice_getType(device, &type);
            if (result == ANEURALNETWORKS_NO_ERROR)
                result = ANeuralNetworksModel_getSupportedOperationsForDevices(
                    NULL, 0, NULL);
            (void) supported;
            (void) result;
            /* Android's public API exposes operation support through a model, not a
               device-level opcode query. Keep this explicit rather than guessing. */
            snprintf(out + strlen(out), sizeof(out) - strlen(out),
                     "  %s: NOT_QUERIED (requires model graph)\n", names[op]);
        }
    }
    return (*env)->NewStringUTF(env, out);
}
