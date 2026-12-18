#include <jni.h>
#include <dlfcn.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef int32_t cl_int;
typedef uint32_t cl_uint;
typedef uint64_t cl_ulong;
typedef intptr_t cl_platform_info;
typedef intptr_t cl_device_info;
typedef void *cl_platform_id;
typedef void *cl_device_id;
#define CL_SUCCESS 0
#define CL_DEVICE_TYPE_ALL 0xFFFFFFFFULL

static const char *cl_error_name(cl_int rc) {
    switch (rc) {
        case 0: return "CL_SUCCESS";
        case -1: return "CL_DEVICE_NOT_FOUND";
        case -30: return "CL_INVALID_VALUE";
        case -31: return "CL_INVALID_DEVICE_TYPE";
        case -32: return "CL_INVALID_PLATFORM";
        default: return "CL_UNKNOWN_ERROR";
    }
}
#define CL_PLATFORM_PROFILE 0x0900
#define CL_PLATFORM_VERSION 0x0901
#define CL_PLATFORM_NAME 0x0902
#define CL_PLATFORM_VENDOR 0x0903
#define CL_DEVICE_NAME 0x102B
#define CL_DEVICE_VENDOR 0x102C
#define CL_DEVICE_VERSION 0x102F
#define CL_DRIVER_VERSION 0x102D
#define CL_DEVICE_EXTENSIONS 0x1030
#define CL_DEVICE_GLOBAL_MEM_SIZE 0x101F
#define CL_DEVICE_MAX_MEM_ALLOC_SIZE 0x1010
#define CL_DEVICE_MAX_COMPUTE_UNITS 0x1002

typedef cl_int (*get_platforms_fn)(cl_uint, cl_platform_id *, cl_uint *);
typedef cl_int (*get_platform_info_fn)(cl_platform_id, cl_platform_info, size_t, void *, size_t *);
typedef cl_int (*get_devices_fn)(cl_platform_id, cl_ulong, cl_uint, cl_device_id *, cl_uint *);
typedef cl_int (*get_device_info_fn)(cl_device_id, cl_device_info, size_t, void *, size_t *);

static void info_string(get_platform_info_fn fn, cl_platform_id p, cl_platform_info key,
                        char *dst, size_t cap) {
    size_t n = 0; dst[0] = 0;
    if (fn(p, key, cap - 1, dst, &n) != CL_SUCCESS) snprintf(dst, cap, "unavailable");
    dst[cap - 1] = 0;
}
static void device_string(get_device_info_fn fn, cl_device_id d, cl_device_info key,
                          char *dst, size_t cap) {
    size_t n = 0; dst[0] = 0;
    if (fn(d, key, cap - 1, dst, &n) != CL_SUCCESS) snprintf(dst, cap, "unavailable");
    dst[cap - 1] = 0;
}

JNIEXPORT jstring JNICALL
Java_com_thinkoff_tensorfold_OpenClProbe_probeNative(JNIEnv *env, jclass cls) {
    (void) cls;
    char out[8192] = "OpenCL capability probe (dynamic loader; inventory only)\n";
    void *lib = dlopen("libOpenCL.so", RTLD_NOW | RTLD_LOCAL);
    if (!lib) {
        snprintf(out + strlen(out), sizeof(out) - strlen(out),
                 "STATUS: LOADER_MISSING_OR_NOT_VISIBLE\n%s\n", dlerror());
        return (*env)->NewStringUTF(env, out);
    }
    get_platforms_fn platforms = (get_platforms_fn)dlsym(lib, "clGetPlatformIDs");
    get_platform_info_fn pinfo = (get_platform_info_fn)dlsym(lib, "clGetPlatformInfo");
    get_devices_fn devices = (get_devices_fn)dlsym(lib, "clGetDeviceIDs");
    get_device_info_fn dinfo = (get_device_info_fn)dlsym(lib, "clGetDeviceInfo");
    if (!platforms || !pinfo || !devices || !dinfo) {
        snprintf(out + strlen(out), sizeof(out) - strlen(out),
                 "STATUS: REQUIRED_SYMBOL_MISSING\n");
        dlclose(lib);
        return (*env)->NewStringUTF(env, out);
    }
    cl_uint count = 0;
    cl_int rc = platforms(0, NULL, &count);
    if (rc != CL_SUCCESS || count == 0) {
        snprintf(out + strlen(out), sizeof(out) - strlen(out),
                 "STATUS: NO_PLATFORM (%s/%d count=%u)\n", cl_error_name(rc), rc, count);
        dlclose(lib);
        return (*env)->NewStringUTF(env, out);
    }
    cl_platform_id ps[8]; if (count > 8) count = 8;
    rc = platforms(count, ps, NULL);
    snprintf(out + strlen(out), sizeof(out) - strlen(out),
             "STATUS: ENUMERATED\nPlatforms: %u (showing at most 8)\n", count);
    for (cl_uint i = 0; rc == CL_SUCCESS && i < count; ++i) {
        char name[256], vendor[256], version[256];
        info_string(pinfo, ps[i], CL_PLATFORM_NAME, name, sizeof(name));
        info_string(pinfo, ps[i], CL_PLATFORM_VENDOR, vendor, sizeof(vendor));
        info_string(pinfo, ps[i], CL_PLATFORM_VERSION, version, sizeof(version));
        snprintf(out + strlen(out), sizeof(out) - strlen(out),
                 "platform[%u]: %s; vendor=%s; version=%s\n", i, name, vendor, version);
        cl_uint dc = 0; rc = devices(ps[i], CL_DEVICE_TYPE_ALL, 0, NULL, &dc);
        if (rc != CL_SUCCESS || dc == 0) {
            snprintf(out + strlen(out), sizeof(out) - strlen(out),
                     "  devices: none or query failed (%s, %d, count=%u)\n", cl_error_name(rc), rc, dc);
            continue;
        }
        cl_device_id ds[8]; if (dc > 8) dc = 8;
        rc = devices(ps[i], CL_DEVICE_TYPE_ALL, dc, ds, NULL);
        for (cl_uint k = 0; rc == CL_SUCCESS && k < dc; ++k) {
            char dn[256], dv[256], dr[256], ext[1024];
            device_string(dinfo, ds[k], CL_DEVICE_NAME, dn, sizeof(dn));
            device_string(dinfo, ds[k], CL_DEVICE_VENDOR, dv, sizeof(dv));
            device_string(dinfo, ds[k], CL_DRIVER_VERSION, dr, sizeof(dr));
            device_string(dinfo, ds[k], CL_DEVICE_EXTENSIONS, ext, sizeof(ext));
            cl_ulong mem = 0, alloc = 0; cl_uint cu = 0;
            dinfo(ds[k], CL_DEVICE_GLOBAL_MEM_SIZE, sizeof(mem), &mem, NULL);
            dinfo(ds[k], CL_DEVICE_MAX_MEM_ALLOC_SIZE, sizeof(alloc), &alloc, NULL);
            dinfo(ds[k], CL_DEVICE_MAX_COMPUTE_UNITS, sizeof(cu), &cu, NULL);
            snprintf(out + strlen(out), sizeof(out) - strlen(out),
                     "  device[%u]: %s; vendor=%s; driver=%s; global_mem=%llu; max_alloc=%llu; compute_units=%u\n  extensions=%s\n",
                     k, dn, dv, dr, (unsigned long long)mem, (unsigned long long)alloc, cu, ext);
        }
    }
    dlclose(lib);
    return (*env)->NewStringUTF(env, out);
}
