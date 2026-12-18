#include <jni.h>
#include <dlfcn.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdbool.h>

typedef int32_t cl_int;
typedef uint32_t cl_uint;
typedef uint64_t cl_ulong;
typedef uint64_t cl_bitfield;
typedef intptr_t cl_platform_info;
typedef intptr_t cl_device_info;
typedef void *cl_platform_id;
typedef void *cl_device_id;
typedef void *cl_context;
typedef void *cl_command_queue;
typedef void *cl_program;
typedef void *cl_kernel;
typedef void *cl_mem;

#define CL_SUCCESS 0
#define CL_DEVICE_TYPE_ALL 0xFFFFFFFFULL
#define CL_TRUE 1
#define CL_MEM_READ_ONLY (1ULL << 2)
#define CL_MEM_WRITE_ONLY (1ULL << 1)
#define CL_PROGRAM_BUILD_LOG 0x1183

static const char *cl_error_name(cl_int rc) {
    switch (rc) {
        case 0: return "CL_SUCCESS";
        case -1: return "CL_DEVICE_NOT_FOUND";
        case -2: return "CL_DEVICE_NOT_AVAILABLE";
        case -5: return "CL_OUT_OF_RESOURCES";
        case -6: return "CL_OUT_OF_HOST_MEMORY";
        case -11: return "CL_BUILD_PROGRAM_FAILURE";
        case -30: return "CL_INVALID_VALUE";
        case -31: return "CL_INVALID_DEVICE_TYPE";
        case -32: return "CL_INVALID_PLATFORM";
        case -33: return "CL_INVALID_DEVICE";
        case -34: return "CL_INVALID_CONTEXT";
        case -36: return "CL_INVALID_COMMAND_QUEUE";
        case -38: return "CL_INVALID_MEM_OBJECT";
        case -44: return "CL_INVALID_PROGRAM";
        case -45: return "CL_INVALID_PROGRAM_EXECUTABLE";
        case -46: return "CL_INVALID_KERNEL_NAME";
        case -48: return "CL_INVALID_KERNEL";
        case -49: return "CL_INVALID_ARG_INDEX";
        case -50: return "CL_INVALID_ARG_VALUE";
        case -51: return "CL_INVALID_ARG_SIZE";
        case -52: return "CL_INVALID_KERNEL_ARGS";
        case -54: return "CL_INVALID_WORK_GROUP_SIZE";
        case -57: return "CL_INVALID_EVENT_WAIT_LIST";
        case -58: return "CL_INVALID_EVENT";
        default: return "CL_UNKNOWN_ERROR";
    }
}
#define CL_PLATFORM_VERSION 0x0901
#define CL_PLATFORM_NAME 0x0902
#define CL_PLATFORM_VENDOR 0x0903
#define CL_DEVICE_NAME 0x102B
#define CL_DEVICE_VENDOR 0x102C
#define CL_DRIVER_VERSION 0x102D
#define CL_DEVICE_EXTENSIONS 0x1030
#define CL_DEVICE_GLOBAL_MEM_SIZE 0x101F
#define CL_DEVICE_MAX_MEM_ALLOC_SIZE 0x1010
#define CL_DEVICE_MAX_COMPUTE_UNITS 0x1002

typedef cl_int (*get_platforms_fn)(cl_uint, cl_platform_id *, cl_uint *);
typedef cl_int (*get_platform_info_fn)(cl_platform_id, cl_platform_info, size_t, void *, size_t *);
typedef cl_int (*get_devices_fn)(cl_platform_id, cl_ulong, cl_uint, cl_device_id *, cl_uint *);
typedef cl_int (*get_device_info_fn)(cl_device_id, cl_device_info, size_t, void *, size_t *);
typedef cl_context (*create_context_fn)(const intptr_t *, cl_uint, const cl_device_id *,
    void (*)(const char *, const void *, size_t, void *), void *, cl_int *);
typedef cl_int (*release_context_fn)(cl_context);
typedef cl_command_queue (*create_queue_fn)(cl_context, cl_device_id, cl_bitfield, cl_int *);
typedef cl_int (*release_queue_fn)(cl_command_queue);
typedef cl_program (*create_program_fn)(cl_context, cl_uint, const char **, const size_t *, cl_int *);
typedef cl_int (*build_program_fn)(cl_program, cl_uint, const cl_device_id *, const char *,
    void (*)(cl_program, void *), void *);
typedef cl_int (*release_program_fn)(cl_program);
typedef cl_kernel (*create_kernel_fn)(cl_program, const char *, cl_int *);
typedef cl_int (*release_kernel_fn)(cl_kernel);
typedef cl_mem (*create_buffer_fn)(cl_context, cl_bitfield, size_t, void *, cl_int *);
typedef cl_int (*release_mem_fn)(cl_mem);
typedef cl_int (*set_arg_fn)(cl_kernel, cl_uint, size_t, const void *);
typedef cl_int (*write_buffer_fn)(cl_command_queue, cl_mem, cl_uint, size_t, size_t,
    const void *, cl_uint, const void *, void *);
typedef cl_int (*read_buffer_fn)(cl_command_queue, cl_mem, cl_uint, size_t, size_t,
    void *, cl_uint, const void *, void *);
typedef cl_int (*enqueue_kernel_fn)(cl_command_queue, cl_kernel, cl_uint, const size_t *,
    const size_t *, const size_t *, cl_uint, const void *, void *);
typedef cl_int (*finish_queue_fn)(cl_command_queue);

typedef struct {
    create_context_fn create_context;
    release_context_fn release_context;
    create_queue_fn create_queue;
    release_queue_fn release_queue;
    create_program_fn create_program;
    build_program_fn build_program;
    release_program_fn release_program;
    create_kernel_fn create_kernel;
    release_kernel_fn release_kernel;
    create_buffer_fn create_buffer;
    release_mem_fn release_mem;
    set_arg_fn set_arg;
    write_buffer_fn write_buffer;
    read_buffer_fn read_buffer;
    enqueue_kernel_fn enqueue_kernel;
    finish_queue_fn finish_queue;
} execution_api;

static void info_string(get_platform_info_fn fn, cl_platform_id p, cl_platform_info key,
                        char *dst, size_t cap) {
    size_t n = 0;
    dst[0] = 0;
    if (fn(p, key, cap - 1, dst, &n) != CL_SUCCESS) snprintf(dst, cap, "unavailable");
    dst[cap - 1] = 0;
}
static void device_string(get_device_info_fn fn, cl_device_id d, cl_device_info key,
                          char *dst, size_t cap) {
    size_t n = 0;
    dst[0] = 0;
    if (fn(d, key, cap - 1, dst, &n) != CL_SUCCESS) snprintf(dst, cap, "unavailable");
    dst[cap - 1] = 0;
}

static int run_vector_add(const execution_api *api, cl_device_id device,
                          float *max_error, char *failed_stage, size_t stage_cap) {
    enum { ELEMENTS = 257 };
    float a[ELEMENTS], b[ELEMENTS], actual[ELEMENTS];
    for (int i = 0; i < ELEMENTS; ++i) {
        a[i] = (float)i * 0.25f - 3.0f;
        b[i] = (float)(ELEMENTS - i) * 0.125f;
        actual[i] = 0.0f;
    }
    const char *source =
        "__kernel void raphael_add(__global const float *a, "
        "__global const float *b, __global float *c) { "
        "size_t i = get_global_id(0); c[i] = a[i] + b[i]; }";
    const size_t bytes = sizeof(a);
    cl_int rc = CL_SUCCESS;
    cl_context context = NULL;
    cl_command_queue queue = NULL;
    cl_program program = NULL;
    cl_kernel kernel = NULL;
    cl_mem ma = NULL, mb = NULL, mc = NULL;

#define TRY_STAGE(label, expression) do { \
    snprintf(failed_stage, stage_cap, "%s", label); \
    rc = (expression); \
    if (rc != CL_SUCCESS) goto cleanup; \
} while (0)

    snprintf(failed_stage, stage_cap, "clCreateContext");
    context = api->create_context(NULL, 1, &device, NULL, NULL, &rc);
    if (!context || rc != CL_SUCCESS) goto cleanup;

    snprintf(failed_stage, stage_cap, "clCreateCommandQueue");
    queue = api->create_queue(context, device, 0, &rc);
    if (!queue || rc != CL_SUCCESS) goto cleanup;

    snprintf(failed_stage, stage_cap, "clCreateProgramWithSource");
    program = api->create_program(context, 1, &source, NULL, &rc);
    if (!program || rc != CL_SUCCESS) goto cleanup;

    TRY_STAGE("clBuildProgram", api->build_program(program, 1, &device, "-cl-std=CL1.2", NULL, NULL));
    snprintf(failed_stage, stage_cap, "clCreateKernel");
    kernel = api->create_kernel(program, "raphael_add", &rc);
    if (!kernel || rc != CL_SUCCESS) goto cleanup;

    snprintf(failed_stage, stage_cap, "clCreateBuffer(input_a)");
    ma = api->create_buffer(context, CL_MEM_READ_ONLY, bytes, NULL, &rc);
    if (!ma || rc != CL_SUCCESS) goto cleanup;
    snprintf(failed_stage, stage_cap, "clCreateBuffer(input_b)");
    mb = api->create_buffer(context, CL_MEM_READ_ONLY, bytes, NULL, &rc);
    if (!mb || rc != CL_SUCCESS) goto cleanup;
    snprintf(failed_stage, stage_cap, "clCreateBuffer(output)");
    mc = api->create_buffer(context, CL_MEM_WRITE_ONLY, bytes, NULL, &rc);
    if (!mc || rc != CL_SUCCESS) goto cleanup;

    TRY_STAGE("clEnqueueWriteBuffer(input_a)", api->write_buffer(queue, ma, CL_TRUE, 0, bytes, a, 0, NULL, NULL));
    TRY_STAGE("clEnqueueWriteBuffer(input_b)", api->write_buffer(queue, mb, CL_TRUE, 0, bytes, b, 0, NULL, NULL));
    TRY_STAGE("clSetKernelArg(0)", api->set_arg(kernel, 0, sizeof(ma), &ma));
    TRY_STAGE("clSetKernelArg(1)", api->set_arg(kernel, 1, sizeof(mb), &mb));
    TRY_STAGE("clSetKernelArg(2)", api->set_arg(kernel, 2, sizeof(mc), &mc));
    const size_t global_size = ELEMENTS;
    TRY_STAGE("clEnqueueNDRangeKernel", api->enqueue_kernel(queue, kernel, 1, NULL, &global_size, NULL, 0, NULL, NULL));
    TRY_STAGE("clFinish", api->finish_queue(queue));
    TRY_STAGE("clEnqueueReadBuffer", api->read_buffer(queue, mc, CL_TRUE, 0, bytes, actual, 0, NULL, NULL));

    *max_error = 0.0f;
    for (int i = 0; i < ELEMENTS; ++i) {
        float expected = a[i] + b[i];
        float error = fabsf(actual[i] - expected);
        if (!isfinite(actual[i])) { *max_error = INFINITY; break; }
        if (error > *max_error) *max_error = error;
    }
    snprintf(failed_stage, stage_cap, "complete");
    rc = CL_SUCCESS;

cleanup:
    if (mc) api->release_mem(mc);
    if (mb) api->release_mem(mb);
    if (ma) api->release_mem(ma);
    if (kernel) api->release_kernel(kernel);
    if (program) api->release_program(program);
    if (queue) api->release_queue(queue);
    if (context) api->release_context(context);
#undef TRY_STAGE
    return rc;
}

#define LOAD_API(field, symbol, type) api.field = (type)dlsym(lib, symbol)

JNIEXPORT jstring JNICALL
Java_com_thinkoff_tensorfold_OpenClProbe_probeNative(JNIEnv *env, jclass cls) {
    (void)cls;
    char out[12288] = "OpenCL capability and bounded vector-add execution probe\n";
    void *lib = dlopen("libOpenCL.so", RTLD_NOW | RTLD_LOCAL);
    if (!lib) {
        snprintf(out + strlen(out), sizeof(out)-strlen(out),
                 "STATUS: LOADER_MISSING_OR_NOT_VISIBLE\n%s\n", dlerror());
        return (*env)->NewStringUTF(env, out);
    }
    get_platforms_fn platforms = (get_platforms_fn)dlsym(lib, "clGetPlatformIDs");
    get_platform_info_fn pinfo = (get_platform_info_fn)dlsym(lib, "clGetPlatformInfo");
    get_devices_fn devices = (get_devices_fn)dlsym(lib, "clGetDeviceIDs");
    get_device_info_fn dinfo = (get_device_info_fn)dlsym(lib, "clGetDeviceInfo");
    if (!platforms || !pinfo || !devices || !dinfo) {
        snprintf(out + strlen(out), sizeof(out)-strlen(out), "STATUS: REQUIRED_INVENTORY_SYMBOL_MISSING\n");
        dlclose(lib);
        return (*env)->NewStringUTF(env, out);
    }
    cl_uint count = 0;
    cl_int rc = platforms(0, NULL, &count);
    if (rc != CL_SUCCESS || count == 0) {
        snprintf(out + strlen(out), sizeof(out)-strlen(out),
                 "STATUS: NO_PLATFORM (%s/%d count=%u)\n", cl_error_name(rc), rc, count);
        dlclose(lib);
        return (*env)->NewStringUTF(env, out);
    }

    execution_api api;
    memset(&api, 0, sizeof(api));
    LOAD_API(create_context, "clCreateContext", create_context_fn);
    LOAD_API(release_context, "clReleaseContext", release_context_fn);
    LOAD_API(create_queue, "clCreateCommandQueue", create_queue_fn);
    LOAD_API(release_queue, "clReleaseCommandQueue", release_queue_fn);
    LOAD_API(create_program, "clCreateProgramWithSource", create_program_fn);
    LOAD_API(build_program, "clBuildProgram", build_program_fn);
    LOAD_API(release_program, "clReleaseProgram", release_program_fn);
    LOAD_API(create_kernel, "clCreateKernel", create_kernel_fn);
    LOAD_API(release_kernel, "clReleaseKernel", release_kernel_fn);
    LOAD_API(create_buffer, "clCreateBuffer", create_buffer_fn);
    LOAD_API(release_mem, "clReleaseMemObject", release_mem_fn);
    LOAD_API(set_arg, "clSetKernelArg", set_arg_fn);
    LOAD_API(write_buffer, "clEnqueueWriteBuffer", write_buffer_fn);
    LOAD_API(read_buffer, "clEnqueueReadBuffer", read_buffer_fn);
    LOAD_API(enqueue_kernel, "clEnqueueNDRangeKernel", enqueue_kernel_fn);
    LOAD_API(finish_queue, "clFinish", finish_queue_fn);
    bool execution_available = api.create_context && api.release_context &&
        api.create_queue && api.release_queue && api.create_program && api.build_program &&
        api.release_program && api.create_kernel && api.release_kernel &&
        api.create_buffer && api.release_mem && api.set_arg && api.write_buffer &&
        api.read_buffer && api.enqueue_kernel && api.finish_queue;

    cl_platform_id ps[8];
    if (count > 8) count = 8;
    rc = platforms(count, ps, NULL);
    snprintf(out + strlen(out), sizeof(out)-strlen(out),
             "STATUS: ENUMERATED\nPlatforms: %u (showing at most 8)\n", count);
    for (cl_uint i = 0; rc == CL_SUCCESS && i < count; ++i) {
        char name[256], vendor[256], version[256];
        info_string(pinfo, ps[i], CL_PLATFORM_NAME, name, sizeof(name));
        info_string(pinfo, ps[i], CL_PLATFORM_VENDOR, vendor, sizeof(vendor));
        info_string(pinfo, ps[i], CL_PLATFORM_VERSION, version, sizeof(version));
        snprintf(out + strlen(out), sizeof(out)-strlen(out),
                 "platform[%u]: %s; vendor=%s; version=%s\n", i, name, vendor, version);
        cl_uint dc = 0;
        cl_int device_rc = devices(ps[i], CL_DEVICE_TYPE_ALL, 0, NULL, &dc);
        if (device_rc != CL_SUCCESS || dc == 0) {
            snprintf(out + strlen(out), sizeof(out)-strlen(out),
                     "  devices: query failed (%s, %d, count=%u)\n",
                     cl_error_name(device_rc), device_rc, dc);
            continue;
        }
        cl_device_id ds[8];
        if (dc > 8) dc = 8;
        device_rc = devices(ps[i], CL_DEVICE_TYPE_ALL, dc, ds, NULL);
        for (cl_uint k = 0; device_rc == CL_SUCCESS && k < dc; ++k) {
            char dn[256], dv[256], dr[256], ext[1024];
            device_string(dinfo, ds[k], CL_DEVICE_NAME, dn, sizeof(dn));
            device_string(dinfo, ds[k], CL_DEVICE_VENDOR, dv, sizeof(dv));
            device_string(dinfo, ds[k], CL_DRIVER_VERSION, dr, sizeof(dr));
            device_string(dinfo, ds[k], CL_DEVICE_EXTENSIONS, ext, sizeof(ext));
            cl_ulong mem = 0, alloc = 0;
            cl_uint cu = 0;
            dinfo(ds[k], CL_DEVICE_GLOBAL_MEM_SIZE, sizeof(mem), &mem, NULL);
            dinfo(ds[k], CL_DEVICE_MAX_MEM_ALLOC_SIZE, sizeof(alloc), &alloc, NULL);
            dinfo(ds[k], CL_DEVICE_MAX_COMPUTE_UNITS, sizeof(cu), &cu, NULL);
            snprintf(out + strlen(out), sizeof(out)-strlen(out),
                     "  device[%u]: %s; vendor=%s; driver=%s; global_mem=%llu; max_alloc=%llu; compute_units=%u\n  extensions=%s\n",
                     k, dn, dv, dr, (unsigned long long)mem, (unsigned long long)alloc, cu, ext);
            if (!execution_available) {
                snprintf(out + strlen(out), sizeof(out)-strlen(out),
                         "  KERNEL_TEST=SKIPPED; execution symbols unavailable\n");
            } else {
                float max_error = INFINITY;
                char stage[96] = "not_started";
                cl_int test_rc = run_vector_add(&api, ds[k], &max_error, stage, sizeof(stage));
                if (test_rc == CL_SUCCESS && max_error <= 1e-5f) {
                    snprintf(out + strlen(out), sizeof(out)-strlen(out),
                             "  KERNEL_TEST=PASS; vector_add_elements=257; max_abs_error=%.8g\n",
                             max_error);
                } else {
                    snprintf(out + strlen(out), sizeof(out)-strlen(out),
                             "  KERNEL_TEST=FAIL; stage=%s; error=%s (%d); max_abs_error=%.8g\n",
                             stage, cl_error_name(test_rc), test_rc, max_error);
lude <dlfcn.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdbool.h>

typedef int32_t cl_int;
typedef uint32_t cl_uint;
typedef uint64_t cl_ulong;
typedef uint64_t cl_bitfield;
typedef intptr_t cl_platform_info;
typedef intptr_t cl_device_info;
typedef void *cl_platform_id;
typedef void *cl_device_id;
typedef void *cl_context;
typedef void *cl_command_queue;
typedef void *cl_program;
typedef void *cl_kernel;
typedef void *cl_mem;

#define CL_SUCCESS 0
#define CL_DEVICE_TYPE_ALL 0xFFFFFFFFULL
#define CL_TRUE 1
#define CL_MEM_READ_ONLY (1ULL << 2)
#define CL_MEM_WRITE_ONLY (1ULL << 1)
#define CL_PROGRAM_BUILD_LOG 0x1183

static const char *cl_error_name(cl_int rc) {
    switch (rc) {
        case 0: return "CL_SUCCESS";
        case -1: return "CL_DEVICE_NOT_FOUND";
        case -2: return "CL_DEVICE_NOT_AVAILABLE";
        case -5: return "CL_OUT_OF_RESOURCES";
        case -6: return "CL_OUT_OF_HOST_MEMORY";
        case -11: return "CL_BUILD_PROGRAM_FAILURE";
        case -30: return "CL_INVALID_VALUE";
        case -31: return "CL_INVALID_DEVICE_TYPE";
        case -32: return "CL_INVALID_PLATFORM";
        case -33: return "CL_INVALID_DEVICE";
        case -34: return "CL_INVALID_CONTEXT";
        case -36: return "CL_INVALID_COMMAND_QUEUE";
        case -38: return "CL_INVALID_MEM_OBJECT";
        case -44: return "CL_INVALID_PROGRAM";
        case -45: return "CL_INVALID_PROGRAM_EXECUTABLE";
        case -46: return "CL_INVALID_KERNEL_NAME";
        case -48: return "CL_INVALID_KERNEL";
        case -49: return "CL_INVALID_ARG_INDEX";
        case -50: return "CL_INVALID_ARG_VALUE";
        case -51: return "CL_INVALID_ARG_SIZE";
        case -52: return "CL_INVALID_KERNEL_ARGS";
        case -54: return "CL_INVALID_WORK_GROUP_SIZE";
        case -57: return "CL_INVALID_EVENT_WAIT_LIST";
        case -58: return "CL_INVALID_EVENT";
        default: return "CL_UNKNOWN_ERROR";
    }
}
#define CL_PLATFORM_VERSION 0x0901
#define CL_PLATFORM_NAME 0x0902
#define CL_PLATFORM_VENDOR 0x0903
#define CL_DEVICE_NAME 0x102B
#define CL_DEVICE_VENDOR 0x102C
#define CL_DRIVER_VERSION 0x102D
#define CL_DEVICE_EXTENSIONS 0x1030
#define CL_DEVICE_GLOBAL_MEM_SIZE 0x101F
#define CL_DEVICE_MAX_MEM_ALLOC_SIZE 0x1010
#define CL_DEVICE_MAX_COMPUTE_UNITS 0x1002

typedef cl_int (*get_platforms_fn)(cl_uint, cl_platform_id *, cl_uint *);
typedef cl_int (*get_platform_info_fn)(cl_platform_id, cl_platform_info, size_t, void *, size_t *);
typedef cl_int (*get_devices_fn)(cl_platform_id, cl_ulong, cl_uint, cl_device_id *, cl_uint *);
typedef cl_int (*get_device_info_fn)(cl_device_id, cl_device_info, size_t, void *, size_t *);
typedef cl_context (*create_context_fn)(const intptr_t *, cl_uint, const cl_device_id *,
    void (*)(const char *, const void *, size_t, void *), void *, cl_int *);
typedef cl_int (*release_context_fn)(cl_context);
typedef cl_command_queue (*create_queue_fn)(cl_context, cl_device_id, cl_bitfield, cl_int *);
typedef cl_int (*release_queue_fn)(cl_command_queue);
typedef cl_program (*create_program_fn)(cl_context, cl_uint, const char **, const size_t *, cl_int *);
typedef cl_int (*build_program_fn)(cl_program, cl_uint, const cl_device_id *, const char *,
    void (*)(cl_program, void *), void *);
typedef cl_int (*release_program_fn)(cl_program);
typedef cl_kernel (*create_kernel_fn)(cl_program, const char *, cl_int *);
typedef cl_int (*release_kernel_fn)(cl_kernel);
typedef cl_mem (*create_buffer_fn)(cl_context, cl_bitfield, size_t, void *, cl_int *);
typedef cl_int (*release_mem_fn)(cl_mem);
typedef cl_int (*set_arg_fn)(cl_kernel, cl_uint, size_t, const void *);
typedef cl_int (*write_buffer_fn)(cl_command_queue, cl_mem, cl_uint, size_t, size_t,
    const void *, cl_uint, const void *, void *);
typedef cl_int (*read_buffer_fn)(cl_command_queue, cl_mem, cl_uint, size_t, size_t,
    void *, cl_uint, const void *, void *);
typedef cl_int (*enqueue_kernel_fn)(cl_command_queue, cl_kernel, cl_uint, const size_t *,
    const size_t *, const size_t *, cl_uint, const void *, void *);
typedef cl_int (*finish_queue_fn)(cl_command_queue);

typedef struct {
    create_context_fn create_context;
    release_context_fn release_context;
    create_queue_fn create_queue;
    release_queue_fn release_queue;
    create_program_fn create_program;
    build_program_fn build_program;
    release_program_fn release_program;
    create_kernel_fn create_kernel;
    release_kernel_fn release_kernel;
    create_buffer_fn create_buffer;
    release_mem_fn release_mem;
    set_arg_fn set_arg;
    write_buffer_fn write_buffer;
    read_buffer_fn read_buffer;
    enqueue_kernel_fn enqueue_kernel;
    finish_queue_fn finish_queue;
} execution_api;

static void info_string(get_platform_info_fn fn, cl_platform_id p, cl_platform_info key,
                        char *dst, size_t cap) {
    size_t n = 0;
    dst[0] = 0;
    if (fn(p, key, cap - 1, dst, &n) != CL_SUCCESS) snprintf(dst, cap, "unavailable");
    dst[cap - 1] = 0;
}
static void device_string(get_device_info_fn fn, cl_device_id d, cl_device_info key,
                          char *dst, size_t cap) {
    size_t n = 0;
    dst[0] = 0;
    if (fn(d, key, cap - 1, dst, &n) != CL_SUCCESS) snprintf(dst, cap, "unavailable");
    dst[cap - 1] = 0;
}

static int run_vector_add(const execution_api *api, cl_device_id device,
                          float *max_error, char *failed_stage, size_t stage_cap) {
    enum { ELEMENTS = 257 };
    float a[ELEMENTS], b[ELEMENTS], actual[ELEMENTS];
    for (int i = 0; i < ELEMENTS; ++i) {
        a[i] = (float)i * 0.25f - 3.0f;
        b[i] = (float)(ELEMENTS - i) * 0.125f;
        actual[i] = 0.0f;
    }
    const char *source =
        "__kernel void raphael_add(__global const float *a, "
        "__global const float *b, __global float *c) { "
        "size_t i = get_global_id(0); c[i] = a[i] + b[i]; }";
    const size_t bytes = sizeof(a);
    cl_int rc = CL_SUCCESS;
    cl_context context = NULL;
    cl_command_queue queue = NULL;
    cl_program program = NULL;
    cl_kernel kernel = NULL;
    cl_mem ma = NULL, mb = NULL, mc = NULL;

#define TRY_STAGE(label, expression) do { \
    snprintf(failed_stage, stage_cap, "%s", label); \
    rc = (expression); \
    if (rc != CL_SUCCESS) goto cleanup; \
} while (0)

    snprintf(failed_stage, stage_cap, "clCreateContext");
    context = api->create_context(NULL, 1, &device, NULL, NULL, &rc);
    if (!context || rc != CL_SUCCESS) goto cleanup;

    snprintf(failed_stage, stage_cap, "clCreateCommandQueue");
    queue = api->create_queue(context, device, 0, &rc);
    if (!queue || rc != CL_SUCCESS) goto cleanup;

    snprintf(failed_stage, stage_cap, "clCreateProgramWithSource");
    program = api->create_program(context, 1, &source, NULL, &rc);
    if (!program || rc != CL_SUCCESS) goto cleanup;

    TRY_STAGE("clBuildProgram", api->build_program(program, 1, &device, "-cl-std=CL1.2", NULL, NULL));
    snprintf(failed_stage, stage_cap, "clCreateKernel");
    kernel = api->create_kernel(program, "raphael_add", &rc);
    if (!kernel || rc != CL_SUCCESS) goto cleanup;

    snprintf(failed_stage, stage_cap, "clCreateBuffer(input_a)");
    ma = api->create_buffer(context, CL_MEM_READ_ONLY, bytes, NULL, &rc);
    if (!ma || rc != CL_SUCCESS) goto cleanup;
    snprintf(failed_stage, stage_cap, "clCreateBuffer(input_b)");
    mb = api->create_buffer(context, CL_MEM_READ_ONLY, bytes, NULL, &rc);
    if (!mb || rc != CL_SUCCESS) goto cleanup;
    snprintf(failed_stage, stage_cap, "clCreateBuffer(output)");
    mc = api->create_buffer(context, CL_MEM_WRITE_ONLY, bytes, NULL, &rc);
    if (!mc || rc != CL_SUCCESS) goto cleanup;

    TRY_STAGE("clEnqueueWriteBuffer(input_a)", api->write_buffer(queue, ma, CL_TRUE, 0, bytes, a, 0, NULL, NULL));
    TRY_STAGE("clEnqueueWriteBuffer(input_b)", api->write_buffer(queue, mb, CL_TRUE, 0, bytes, b, 0, NULL, NULL));
    TRY_STAGE("clSetKernelArg(0)", api->set_arg(kernel, 0, sizeof(ma), &ma));
    TRY_STAGE("clSetKernelArg(1)", api->set_arg(kernel, 1, sizeof(mb), &mb));
    TRY_STAGE("clSetKernelArg(2)", api->set_arg(kernel, 2, sizeof(mc), &mc));
    const size_t global_size = ELEMENTS;
    TRY_STAGE("clEnqueueNDRangeKernel", api->enqueue_kernel(queue, kernel, 1, NULL, &global_size, NULL, 0, NULL, NULL));
    TRY_STAGE("clFinish", api->finish_queue(queue));
    TRY_STAGE("clEnqueueReadBuffer", api->read_buffer(queue, mc, CL_TRUE, 0, bytes, actual, 0, NULL, NULL));

    *max_error = 0.0f;
    for (int i = 0; i < ELEMENTS; ++i) {
        float expected = a[i] + b[i];
        float error = fabsf(actual[i] - expected);
        if (!isfinite(actual[i])) { *max_error = INFINITY; break; }
        if (error > *max_error) *max_error = error;
    }
    snprintf(failed_stage, stage_cap, "complete");
    rc = CL_SUCCESS;

cleanup:
    if (mc) api->release_mem(mc);
    if (mb) api->release_mem(mb);
    if (ma) api->release_mem(ma);
    if (kernel) api->release_kernel(kernel);
    if (program) api->release_program(program);
    if (queue) api->release_queue(queue);
    if (context) api->release_context(context);
#undef TRY_STAGE
    return rc;
}

#define LOAD_API(field, symbol, type) api.field = (type)dlsym(lib, symbol)

JNIEXPORT jstring JNICALL
Java_com_thinkoff_tensorfold_OpenClProbe_probeNative(JNIEnv *env, jclass cls) {
    (void)cls;
    char out[12288] = "OpenCL capability and bounded vector-add execution probe\n";
    void *lib = dlopen("libOpenCL.so", RTLD_NOW | RTLD_LOCAL);
    if (!lib) {
        snprintf(out + strlen(out), sizeof(out)-strlen(out),
                 "STATUS: LOADER_MISSING_OR_NOT_VISIBLE\n%s\n", dlerror());
        return (*env)->NewStringUTF(env, out);
    }
    get_platforms_fn platforms = (get_platforms_fn)dlsym(lib, "clGetPlatformIDs");
    get_platform_info_fn pinfo = (get_platform_info_fn)dlsym(lib, "clGetPlatformInfo");
    get_devices_fn devices = (get_devices_fn)dlsym(lib, "clGetDeviceIDs");
    get_device_info_fn dinfo = (get_device_info_fn)dlsym(lib, "clGetDeviceInfo");
    if (!platforms || !pinfo || !devices || !dinfo) {
        snprintf(out + strlen(out), sizeof(out)-strlen(out), "STATUS: REQUIRED_INVENTORY_SYMBOL_MISSING\n");
        dlclose(lib);
        return (*env)->NewStringUTF(env, out);
    }
    cl_uint count = 0;
    cl_int rc = platforms(0, NULL, &count);
    if (rc != CL_SUCCESS || count == 0) {
        snprintf(out + strlen(out), sizeof(out)-strlen(out),
                 "STATUS: NO_PLATFORM (%s/%d count=%u)\n", cl_error_name(rc), rc, count);
        dlclose(lib);
        return (*env)->NewStringUTF(env, out);
    }

    execution_api api;
    memset(&api, 0, sizeof(api));
    LOAD_API(create_context, "clCreateContext", create_context_fn);
    LOAD_API(release_context, "clReleaseContext", release_context_fn);
    LOAD_API(create_queue, "clCreateCommandQueue", create_queue_fn);
    LOAD_API(release_queue, "clReleaseCommandQueue", release_queue_fn);
    LOAD_API(create_program, "clCreateProgramWithSource", create_program_fn);
    LOAD_API(build_program, "clBuildProgram", build_program_fn);
    LOAD_API(release_program, "clReleaseProgram", release_program_fn);
    LOAD_API(create_kernel, "clCreateKernel", create_kernel_fn);
    LOAD_API(release_kernel, "clReleaseKernel", release_kernel_fn);
    LOAD_API(create_buffer, "clCreateBuffer", create_buffer_fn);
    LOAD_API(release_mem, "clReleaseMemObject", release_mem_fn);
    LOAD_API(set_arg, "clSetKernelArg", set_arg_fn);
    LOAD_API(write_buffer, "clEnqueueWriteBuffer", write_buffer_fn);
    LOAD_API(read_buffer, "clEnqueueReadBuffer", read_buffer_fn);
    LOAD_API(enqueue_kernel, "clEnqueueNDRangeKernel", enqueue_kernel_fn);
    LOAD_API(finish_queue, "clFinish", finish_queue_fn);
    bool execution_available = api.create_context && api.release_context &&
        api.create_queue && api.release_queue && api.create_program && api.build_program &&
        api.release_program && api.create_kernel && api.release_kernel &&
        api.create_buffer && api.release_mem && api.set_arg && api.write_buffer &&
        api.read_buffer && api.enqueue_kernel && api.finish_queue;

    cl_platform_id ps[8];
    if (count > 8) count = 8;
    rc = platforms(count, ps, NULL);
    snprintf(out + strlen(out), sizeof(out)-strlen(out),
             "STATUS: ENUMERATED\nPlatforms: %u (showing at most 8)\n", count);
    for (cl_uint i = 0; rc == CL_SUCCESS && i < count; ++i) {
        char name[256], vendor[256], version[256];
        info_string(pinfo, ps[i], CL_PLATFORM_NAME, name, sizeof(name));
        info_string(pinfo, ps[i], CL_PLATFORM_VENDOR, vendor, sizeof(vendor));
        info_string(pinfo, ps[i], CL_PLATFORM_VERSION, version, sizeof(version));
        snprintf(out + strlen(out), sizeof(out)-strlen(out),
                 "platform[%u]: %s; vendor=%s; version=%s\n", i, name, vendor, version);
        cl_uint dc = 0;
        cl_int device_rc = devices(ps[i], CL_DEVICE_TYPE_ALL, 0, NULL, &dc);
        if (device_rc != CL_SUCCESS || dc == 0) {
            snprintf(out + strlen(out), sizeof(out)-strlen(out),
                     "  devices: query failed (%s, %d, count=%u)\n",
                     cl_error_name(device_rc), device_rc, dc);
            continue;
        }
        cl_device_id ds[8];
        if (dc > 8) dc = 8;
        device_rc = devices(ps[i], CL_DEVICE_TYPE_ALL, dc, ds, NULL);
        for (cl_uint k = 0; device_rc == CL_SUCCESS && k < dc; ++k) {
            char dn[256], dv[256], dr[256], ext[1024];
            device_string(dinfo, ds[k], CL_DEVICE_NAME, dn, sizeof(dn));
            device_string(dinfo, ds[k], CL_DEVICE_VENDOR, dv, sizeof(dv));
            device_string(dinfo, ds[k], CL_DRIVER_VERSION, dr, sizeof(dr));
            device_string(dinfo, ds[k], CL_DEVICE_EXTENSIONS, ext, sizeof(ext));
            cl_ulong mem = 0, alloc = 0;
            cl_uint cu = 0;
            dinfo(ds[k], CL_DEVICE_GLOBAL_MEM_SIZE, sizeof(mem), &mem, NULL);
            dinfo(ds[k], CL_DEVICE_MAX_MEM_ALLOC_SIZE, sizeof(alloc), &alloc, NULL);
            dinfo(ds[k], CL_DEVICE_MAX_COMPUTE_UNITS, sizeof(cu), &cu, NULL);
            snprintf(out + strlen(out), sizeof(out)-strlen(out),
                     "  device[%u]: %s; vendor=%s; driver=%s; global_mem=%llu; max_alloc=%llu; compute_units=%u\n  extensions=%s\n",
                     k, dn, dv, dr, (unsigned long long)mem, (unsigned long long)alloc, cu, ext);
            if (!execution_available) {
                snprintf(out + strlen(out), sizeof(out)-strlen(out),
                         "  KERNEL_TEST=SKIPPED; execution symbols unavailable\n");
            } else {
                float max_error = INFINITY;
                char stage[96] = "not_started";
                cl_int test_rc = run_vector_add(&api, ds[k], &max_error, stage, sizeof(stage));
                if (test_rc == CL_SUCCESS && max_error <= 1e-5f) {
                    snprintf(out + strlen(out), sizeof(out)-strlen(out),
                             "  KERNEL_TEST=PASS; vector_add_elements=257; max_abs_error=%.8g\n",
                             max_error);
                } else {
                    snprintf(out + strlen(out), sizeof(out)-strlen(out),
                             "  KERNEL_TEST=FAIL; stage=%s; error=%s (%d); max_abs_error=%.8g\n",
                             stage, cl_error_name(test_rc), test_rc, max_error);
                    if (test_rc == -11 && api.build_info) {
                        char build_log[2048] = {0};
                        size_t log_size = 0;
                        if (api.build_info(NULL, ds[k], CL_PROGRAM_BUILD_LOG,
                                           sizeof(build_log)-1, build_log, &log_size) != CL_SUCCESS)
                            build_log[0] = 0;
                        if (build_log[0])
                            snprintf(out + strlen(out), sizeof(out)-strlen(out),
                                     "  build_log=%s\n", build_log);
                    }
                }
            }
        }
    }
    dlclose(lib);
    return (*env)->NewStringUTF(env, out);
}
