#include <jni.h>
#include <android/NeuralNetworks.h>
#include <stdio.h>
#include <string.h>

JNIEXPORT jstring JNICALL
Java_com_thinkoff_tensorfold_NnapiProbe_probeNative(JNIEnv *env, jclass cls) {
    (void) cls;
    char out[8192] = "NNAPI capability probe (device inventory only)\n";
    uint32_t count = 0;
    int result = ANeuralNetworks_getDeviceCount(&count);
    if (result != ANEURALNETWORKS_NO_ERROR) {
        snprintf(out + strlen(out), sizeof(out) - strlen(out),
                 "STATUS: API_ERROR (%d)\n", result);
        return (*env)->NewStringUTF(env, out);
    }

    snprintf(out + strlen(out), sizeof(out) - strlen(out),
             "STATUS: ENUMERATED\nDevice count: %u\n", count);
    for (uint32_t i = 0; i < count; ++i) {
        ANeuralNetworksDevice *device = NULL;
        result = ANeuralNetworks_getDevice(i, &device);
        if (result != ANEURALNETWORKS_NO_ERROR || !device) {
            snprintf(out + strlen(out), sizeof(out) - strlen(out),
                     "device[%u]: query failed (%d)\n", i, result);
            continue;
        }

        const char *name = NULL;
        const char *version = NULL;
        int type = -1;
        int name_result = ANeuralNetworksDevice_getName(device, &name);
        int version_result = ANeuralNetworksDevice_getVersion(device, &version);
        int type_result = ANeuralNetworksDevice_getType(device, &type);
        snprintf(out + strlen(out), sizeof(out) - strlen(out),
                 "device[%u]: %s; version=%s; type=%d (query=%d/%d/%d)\n",
                 i, name_result == ANEURALNETWORKS_NO_ERROR && name ? name : "unknown",
                 version_result == ANEURALNETWORKS_NO_ERROR && version ? version : "unknown",
                 type_result == ANEURALNETWORKS_NO_ERROR ? type : -1,
                 name_result, version_result, type_result);
    }

    snprintf(out + strlen(out), sizeof(out) - strlen(out),
             "Operation support: NOT_QUERIED (requires a concrete NNAPI model graph).\n");
    return (*env)->NewStringUTF(env, out);
}
