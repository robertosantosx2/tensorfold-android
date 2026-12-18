#include <jni.h>
#include <dlfcn.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

typedef struct ANeuralNetworksModel ANeuralNetworksModel;
typedef struct ANeuralNetworksCompilation ANeuralNetworksCompilation;
typedef struct ANeuralNetworksExecution ANeuralNetworksExecution;
typedef struct ANeuralNetworksDevice ANeuralNetworksDevice;
typedef struct {
    int32_t type;
    uint32_t dimensionCount;
    const uint32_t *dimensions;
    float scale;
    int32_t zeroPoint;
} OperandType;

typedef int32_t (*model_create_fn)(ANeuralNetworksModel **);
typedef void (*model_free_fn)(ANeuralNetworksModel *);
typedef int32_t (*add_operand_fn)(ANeuralNetworksModel *, const OperandType *);
typedef int32_t (*set_value_fn)(ANeuralNetworksModel *, int32_t, const void *, size_t);
typedef int32_t (*add_operation_fn)(ANeuralNetworksModel *, int32_t, uint32_t, const uint32_t *, uint32_t, const uint32_t *);
typedef int32_t (*identify_io_fn)(ANeuralNetworksModel *, uint32_t, const uint32_t *, uint32_t, const uint32_t *);
typedef int32_t (*finish_model_fn)(ANeuralNetworksModel *);
typedef int32_t (*supported_fn)(const ANeuralNetworksModel *, const ANeuralNetworksDevice *const *, uint32_t, bool *);
typedef int32_t (*comp_create_fn)(ANeuralNetworksModel *, const ANeuralNetworksDevice *const *, uint32_t, ANeuralNetworksCompilation **);
typedef void (*comp_free_fn)(ANeuralNetworksCompilation *);
typedef int32_t (*comp_finish_fn)(ANeuralNetworksCompilation *);
typedef int32_t (*exec_create_fn)(ANeuralNetworksCompilation *, ANeuralNetworksExecution **);
typedef void (*exec_free_fn)(ANeuralNetworksExecution *);
typedef int32_t (*exec_input_fn)(ANeuralNetworksExecution *, int32_t, const OperandType *, const void *, size_t);
typedef int32_t (*exec_output_fn)(ANeuralNetworksExecution *, int32_t, const OperandType *, void *, size_t);
typedef int32_t (*compute_fn)(ANeuralNetworksExecution *);

#define NN_TENSOR_FLOAT32 3
#define NN_INT32 1
#define NN_ADD 0
#define LOAD(name, type) type name = (type)dlsym(lib, "ANeuralNetworks" #name)

static const char *nnapi_error_name(int32_t rc) {
    switch (rc) {
        case 0: return "NO_ERROR";
        case 1: return "OUT_OF_MEMORY";
        case 2: return "INCOMPLETE";
        case 3: return "UNEXPECTED_NULL";
        case 4: return "BAD_DATA";
        case 5: return "OP_FAILED";
        case 6: return "BAD_STATE";
        case 7: return "UNMAPPABLE";
        case 8: return "OUTPUT_INSUFFICIENT_SIZE";
        case 9: return "UNAVAILABLE_DEVICE";
        case 10: return "MISSED_DEADLINE_TRANSIENT";
        case 11: return "MISSED_DEADLINE_PERSISTENT";
        case 12: return "RESOURCE_EXHAUSTED_TRANSIENT";
        case 13: return "RESOURCE_EXHAUSTED_PERSISTENT";
        case 14: return "DEAD_OBJECT";
        default: return "UNKNOWN_ERROR";
    }
}

/* Return the exact API stage as well as its status. This makes device reports
 * actionable instead of collapsing every model-construction failure into code 4. */
static int32_t make_graph(ANeuralNetworksModel **model_out,
                          model_create_fn create, add_operand_fn add_operand,
                          set_value_fn set_value, add_operation_fn add_operation,
                          identify_io_fn identify, finish_model_fn finish,
                          char *failed_stage, size_t failed_stage_cap) {
    int32_t rc;
    const uint32_t dims[1] = {4};
    const OperandType tensor = {NN_TENSOR_FLOAT32, 1, dims, 0.0f, 0};
    const OperandType activation = {NN_INT32, 0, NULL, 0.0f, 0};

    snprintf(failed_stage, failed_stage_cap, "Model_create");
    rc = create(model_out);
    if (rc) return rc;

    for (int i = 0; i < 4; ++i) {
        char stage[48];
        snprintf(stage, sizeof(stage), "Model_addOperand[%d]", i);
        snprintf(failed_stage, failed_stage_cap, "%s", stage);
        rc = add_operand(*model_out, i == 2 ? &activation : &tensor);
        if (rc) return rc;
    }

    const int32_t no_fuse = 0; /* ANEURALNETWORKS_FUSED_NONE */
    snprintf(failed_stage, failed_stage_cap, "Model_setOperandValue[2]");
    rc = set_value(*model_out, 2, &no_fuse, sizeof(no_fuse));
    if (rc) return rc;

    const uint32_t op_inputs[3] = {0, 1, 2};
    const uint32_t graph_inputs[2] = {0, 1};
    const uint32_t outputs[1] = {3};

    snprintf(failed_stage, failed_stage_cap, "Model_addOperation(ADD)");
    rc = add_operation(*model_out, NN_ADD, 3, op_inputs, 1, outputs);
    if (rc) return rc;

    snprintf(failed_stage, failed_stage_cap, "Model_identifyInputsAndOutputs");
    rc = identify(*model_out, 2, graph_inputs, 1, outputs);
    if (rc) return rc;

    snprintf(failed_stage, failed_stage_cap, "Model_finish");
    return finish(*model_out);
}

JNIEXPORT jstring JNICALL
Java_com_thinkoff_tensorfold_NnapiProbe_probeGraphNative(JNIEnv *env, jclass cls) {
    (void)cls;
    char out[8192] = "NNAPI graph probe (single FP32 ADD op; not an LLM workload)\n";
    void *lib = dlopen("libneuralnetworks.so", RTLD_NOW | RTLD_LOCAL);
    if (!lib) {
        snprintf(out + strlen(out), sizeof(out)-strlen(out), "STATUS: LIBRARY_UNAVAILABLE\n");
        return (*env)->NewStringUTF(env, out);
    }
    LOAD(Model_create, model_create_fn);
    LOAD(Model_free, model_free_fn);
    LOAD(Model_addOperand, add_operand_fn);
    LOAD(Model_setOperandValue, set_value_fn);
    LOAD(Model_addOperation, add_operation_fn);
    LOAD(Model_identifyInputsAndOutputs, identify_io_fn);
    LOAD(Model_finish, finish_model_fn);
    LOAD(Model_getSupportedOperationsForDevices, supported_fn);
    LOAD(Compilation_createForDevices, comp_create_fn);
    LOAD(Compilation_free, comp_free_fn);
    LOAD(Compilation_finish, comp_finish_fn);
    LOAD(Execution_create, exec_create_fn);
    LOAD(Execution_free, exec_free_fn);
    LOAD(Execution_setInput, exec_input_fn);
    LOAD(Execution_setOutput, exec_output_fn);
    LOAD(Execution_compute, compute_fn);
    if (!Model_create || !Model_free || !Model_addOperand || !Model_setOperandValue ||
        !Model_addOperation || !Model_identifyInputsAndOutputs || !Model_finish ||
        !Model_getSupportedOperationsForDevices || !Compilation_createForDevices ||
        !Compilation_free || !Compilation_finish || !Execution_create || !Execution_free ||
        !Execution_setInput || !Execution_setOutput || !Execution_compute) {
        snprintf(out + strlen(out), sizeof(out)-strlen(out),
                 "STATUS: REQUIRED_NNAPI_SYMBOL_MISSING (Android 10 graph API unavailable)\n");
        dlclose(lib);
        return (*env)->NewStringUTF(env, out);
    }

    ANeuralNetworksModel *model = NULL;
    char failed_stage[96] = "unknown";
    int32_t rc = make_graph(&model, Model_create, Model_addOperand,
                            Model_setOperandValue, Model_addOperation,
                            Model_identifyInputsAndOutputs, Model_finish,
                            failed_stage, sizeof(failed_stage));
    if (rc) {
        snprintf(out + strlen(out), sizeof(out)-strlen(out),
                 "MODEL_BUILD_ERROR: stage=%s code=%d (%s)\n",
                 failed_stage, rc, nnapi_error_name(rc));
        if (model) Model_free(model);
        dlclose(lib);
        return (*env)->NewStringUTF(env, out);
    }

    uint32_t count = 0;
    typedef int32_t (*count_fn)(uint32_t *);
    typedef int32_t (*get_fn)(uint32_t, ANeuralNetworksDevice **);
    count_fn get_count = (count_fn)dlsym(lib, "ANeuralNetworks_getDeviceCount");
    get_fn get_device = (get_fn)dlsym(lib, "ANeuralNetworks_getDevice");
    if (!get_count || !get_device || get_count(&count) != 0) {
        snprintf(out + strlen(out), sizeof(out)-strlen(out), "STATUS: DEVICE_ENUMERATION_UNAVAILABLE\n");
        Model_free(model);
        dlclose(lib);
        return (*env)->NewStringUTF(env, out);
    }

    const float a[4] = {1, 2, 3, 4}, b[4] = {2, 3, 4, 5};
    const float expected[4] = {3, 5, 7, 9};
    for (uint32_t i = 0; i < count && i < 16; ++i) {
        ANeuralNetworksDevice *device = NULL;
        rc = get_device(i, &device);
        if (rc || !device) {
            snprintf(out + strlen(out), sizeof(out)-strlen(out),
                     "device[%u]: DEVICE_QUERY_ERROR %d (%s)\n", i, rc, nnapi_error_name(rc));
            continue;
        }
        bool supported[1] = {false};
        const ANeuralNetworksDevice *devices[1] = {device};
        rc = Model_getSupportedOperationsForDevices(model, devices, 1, supported);
        if (rc) {
            snprintf(out + strlen(out), sizeof(out)-strlen(out),
                     "device[%u]: SUPPORT_QUERY_ERROR %d (%s)\n", i, rc, nnapi_error_name(rc));
            continue;
        }
        if (!supported[0]) {
            snprintf(out + strlen(out), sizeof(out)-strlen(out),
                     "device[%u]: ADD_SUPPORTED=no; execution=SKIPPED\n", i);
            continue;
        }
        ANeuralNetworksCompilation *comp = NULL;
        rc = Compilation_createForDevices(model, devices, 1, &comp);
        if (!rc && comp) rc = Compilation_finish(comp);
        if (rc || !comp) {
            snprintf(out + strlen(out), sizeof(out)-strlen(out),
                     "device[%u]: COMPILE_ERROR %d (%s)\n", i, rc, nnapi_error_name(rc));
            if (comp) Compilation_free(comp);
            continue;
        }
        ANeuralNetworksExecution *exec = NULL;
        rc = Execution_create(comp, &exec);
        float actual[4] = {0, 0, 0, 0};
        if (!rc) rc = Execution_setInput(exec, 0, NULL, a, sizeof(a));
        if (!rc) rc = Execution_setInput(exec, 1, NULL, b, sizeof(b));
        if (!rc) rc = Execution_setOutput(exec, 0, NULL, actual, sizeof(actual));
        if (!rc) rc = Execution_compute(exec);
        if (rc) {
            snprintf(out + strlen(out), sizeof(out)-strlen(out),
                     "device[%u]: EXECUTION_ERROR %d (%s)\n", i, rc, nnapi_error_name(rc));
        } else {
            float max_error = 0.0f;
            for (int j = 0; j < 4; ++j) {
                if (!isfinite(actual[j])) { max_error = INFINITY; break; }
                float e = fabsf(actual[j] - expected[j]);
                if (e > max_error) max_error = e;
            }
            if (max_error <= 1e-5f) {
                snprintf(out + strlen(out), sizeof(out)-strlen(out),
                         "device[%u]: ADD_SUPPORTED=yes; EXECUTION=PASS; max_abs_error=%.8g\n",
                         i, max_error);
            } else {
                snprintf(out + strlen(out), sizeof(out)-strlen(out),
                         "device[%u]: ADD_SUPPORTED=yes; PARITY=FAIL; max_abs_error=%.8g\n",
                         i, max_error);
            }
        }
        if (exec) Execution_free(exec);
        Compilation_free(comp);
    }
    Model_free(model);
    dlclose(lib);
    return (*env)->NewStringUTF(env, out);
}
