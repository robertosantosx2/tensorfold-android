#include <jni.h>
#include <dlfcn.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct ANeuralNetworksDevice ANeuralNetworksDevice;
typedef int32_t (*get_device_count_fn)(uint32_t *);
typedef int32_t (*get_device_fn)(uint32_t, ANeuralNetworksDevice **);
typedef int32_t (*get_name_fn)(const ANeuralNetworksDevice *, const char **);
typedef int32_t (*get_version_fn)(const ANeuralNetworksDevice *, const char **);
typedef int32_t (*get_type_fn)(const ANeuralNetworksDevice *, int32_t *);

JNIEXPORT jstring JNICALL
Java_com_thinkoff_tensorfold_NnapiProbe_probeNative(JNIEnv *env, jclass cls) {
    (void) cls;
    char out[8192] = "NNAPI capability probe (runtime-resolved device inventory only)\n";
    void *lib = dlopen("libneuralnetworks.so", RTLD_NOW | RTLD_LOCAL);
    if (!lib) {
        snprintf(out + strlen(out), sizeof(out) - strlen(out),
                 "STATUS: NNAPI_LIBRARY_UNAVAILABLE\n%s\n", dlerror());
        return (*env)->NewStringUTF(env, out);
    }

    get_device_count_fn get_count = (get_device_count_fn)dlsym(lib, "ANeuralNetworks_getDeviceCount");
    get_device_fn get_device = (get_device_fn)dlsym(lib, "ANeuralNetworks_getDevice");
    get_name_fn get_name = (get_name_fn)dlsym(lib, "ANeuralNetworksDevice_getName");
    get_version_fn get_version = (get_version_fn)dlsym(lib, "ANeuralNetworksDevice_getVersion");
    get_type_fn get_type = (get_type_fn)dlsym(lib, "ANeuralNetworksDevice_getType");
    if (!get_count || !get_device || !get_name || !get_version || !get_type) {
        snprintf(out + strlen(out), sizeof(out) - strlen(out),
                 "STATUS: NNAPI_DEVICE_ENUMERATION_API_UNAVAILABLE\n");
        dlclose(lib);
        return (*env)->NewStringUTF(env, out);
    }

    uint32_t count = 0;
    int32_t result = get_count(&count);
    if (result != 0) {
        snprintf(out + strlen(out), sizeof(out) - strlen(out),
                 "STATUS: API_ERROR (%d)\n", result);
        dlclose(lib);
        return (*env)->NewStringUTF(env, out);
    }

    snprintf(out + strlen(out), sizeof(out) - strlen(out),
             "STATUS: ENUMERATED\nDevice count: %u\n", count);
    for (uint32_t i = 0; i < count; ++i) {
        ANeuralNetworksDevice *device = NULL;
        result = get_device(i, &device);
        if (result != 0 || !device) {
            snprintf(out + strlen(out), sizeof(out) - strlen(out),
                     "device[%u]: query failed (%d)\n", i, result);
            continue;
        }

        const char *name = NULL, *version = NULL;
        int32_t type = -1;
        int32_t nr = get_name(device, &name);
        int32_t vr = get_version(device, &version);
        int32_t tr = get_type(device, &type);
        snprintf(out + strlen(out), sizeof(out) - strlen(out),
                 "device[%u]: %s; version=%s; type=%d (query=%d/%d/%d)\n",
                 i, nr == 0 && name ? name : "unknown",
                 vr == 0 && version ? version : "unknown",
                 tr == 0 ? type : -1, nr, vr, tr);
    }

    snprintf(out + strlen(out), sizeof(out) - strlen(out),
             "Operation support: NOT_QUERIED (requires a concrete NNAPI model graph).\n");
    dlclose(lib);
    return (*env)->NewStringUTF(env, out);
}
