#include <jni.h>
#include <dlfcn.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <android/NeuralNetworks.h>

typedef int32_t (*model_create_fn)(ANeuralNetworksModel **);
typedef void (*model_free_fn)(ANeuralNetworksModel *);
typedef int32_t (*add_operand_fn)(ANeuralNetworksModel *, const ANeuralNetworksOperandType *);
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
typedef int32_t (*exec_input_fn)(ANeuralNetworksExecution *, int32_t, const ANeuralNetworksOperandType *, const void *, size_t);
typedef int32_t (*exec_output_fn)(ANeuralNetworksExecution *, int32_t, const ANeuralNetworksOperandType *, void *, size_t);
typedef int32_t (*compute_fn)(ANeuralNetworksExecution *);

#define NN_TENSOR_FLOAT32 ANEURALNETWORKS_TENSOR_FLOAT32
#define NN_INT32 ANEURALNETWORKS_INT32
#define NN_ADD ANEURALNETWORKS_ADD
#define NN_BATCH_MATMUL ANEURALNETWORKS_BATCH_MATMUL
#define NN_BOOL ANEURALNETWORKS_BOOL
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
    const ANeuralNetworksOperandType tensor = {NN_TENSOR_FLOAT32, 1, dims, 0.0f, 0};
    const ANeuralNetworksOperandType activation = {NN_INT32, 0, NULL, 0.0f, 0};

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

    const int32_t no_fuse = ANEURALNETWORKS_FUSED_NONE;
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


static int32_t make_matmul_graph(ANeuralNetworksModel **model_out,
                                 model_create_fn create, add_operand_fn add_operand,
                                 set_value_fn set_value, add_operation_fn add_operation,
                                 identify_io_fn identify, finish_model_fn finish,
                                 char *failed_stage, size_t failed_stage_cap) {
    int32_t rc;
    const uint32_t a_dims[2] = {2, 3};
    const uint32_t b_dims[2] = {3, 2};
    const uint32_t out_dims[2] = {2, 2};
    const ANeuralNetworksOperandType a_type = {NN_TENSOR_FLOAT32, 2, a_dims, 0.0f, 0};
    const ANeuralNetworksOperandType b_type = {NN_TENSOR_FLOAT32, 2, b_dims, 0.0f, 0};
    const ANeuralNetworksOperandType out_type = {NN_TENSOR_FLOAT32, 2, out_dims, 0.0f, 0};
    const ANeuralNetworksOperandType bool_scalar = {NN_BOOL, 0, NULL, 0.0f, 0};
    snprintf(failed_stage, failed_stage_cap, "MatMul_Model_create");
    rc = create(model_out);
    if (rc) return rc;
    const ANeuralNetworksOperandType *types[5] = {
        &a_type, &b_type, &bool_scalar, &bool_scalar, &out_type
    };
    for (uint32_t i = 0; i < 5; ++i) {
        snprintf(failed_stage, failed_stage_cap, "MatMul_Model_addOperand[%u]", i);
        rc = add_operand(*model_out, types[i]);
        if (rc) return rc;
    }
    const bool adj_x = false, adj_y = false;
    snprintf(failed_stage, failed_stage_cap, "MatMul_setOperandValue[adj_x]");
    rc = set_value(*model_out, 2, &adj_x, sizeof(adj_x));
    if (rc) return rc;
    snprintf(failed_stage, failed_stage_cap, "MatMul_setOperandValue[adj_y]");
    rc = set_value(*model_out, 3, &adj_y, sizeof(adj_y));
    if (rc) return rc;
    const uint32_t op_inputs[4] = {0, 1, 2, 3};
    const uint32_t graph_inputs[2] = {0, 1};
    const uint32_t outputs[1] = {4};
    snprintf(failed_stage, failed_stage_cap, "Model_addOperation(BATCH_MATMUL)");
    rc = add_operation(*model_out, NN_BATCH_MATMUL, 4, op_inputs, 1, outputs);
    if (rc) return rc;
    snprintf(failed_stage, failed_stage_cap, "MatMul_Model_identifyInputsAndOutputs");
    rc = identify(*model_out, 2, graph_inputs, 1, outputs);
    if (rc) return rc;
    snprintf(failed_stage, failed_stage_cap, "MatMul_Model_finish");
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

    ANeuralNetworksModel *matmul_model = NULL;
    char matmul_stage[96] = "unknown";
    rc = make_matmul_graph(&matmul_model, Model_create, Model_addOperand,
                           Model_setOperandValue, Model_addOperation,
                           Model_identifyInputsAndOutputs, Model_finish,
                           matmul_stage, sizeof(matmul_stage));
    if (rc) {
        snprintf(out + strlen(out), sizeof(out)-strlen(out),
                 "BATCH_MATMUL_MODEL_BUILD_ERROR: stage=%s code=%d (%s)\\n",
                 matmul_stage, rc, nnapi_error_name(rc));
        if (matmul_model) Model_free(matmul_model);
    } else {
        const float mat_a[6] = {1, 2, 3, 4, 5, 6};
        const float mat_b[6] = {7, 8, 9, 10, 11, 12};
        const float mat_expected[4] = {58, 64, 139, 154};
        for (uint32_t i = 0; i < count && i < 16; ++i) {
            ANeuralNetworksDevice *device = NULL;
            rc = get_device(i, &device);
            if (rc || !device) {
                snprintf(out + strlen(out), sizeof(out)-strlen(out),
                         "BATCH_MATMUL device[%u]: DEVICE_QUERY_ERROR %d (%s)\\n",
                         i, rc, nnapi_error_name(rc));
                continue;
            }
            const ANeuralNetworksDevice *devices[1] = {device};
            bool mat_supported[1] = {false};
            rc = Model_getSupportedOperationsForDevices(matmul_model, devices, 1, mat_supported);
            if (rc || !mat_supported[0]) {
                snprintf(out + strlen(out), sizeof(out)-strlen(out),
                         "BATCH_MATMUL device[%u]: %s\\n", i,
                         rc ? "SUPPORT_QUERY_ERROR" : "UNSUPPORTED");
                continue;
            }
            ANeuralNetworksCompilation *mat_comp = NULL;
            rc = Compilation_createForDevices(matmul_model, devices, 1, &mat_comp);
            if (!rc && mat_comp) rc = Compilation_finish(mat_comp);
            if (rc || !mat_comp) {
                snprintf(out + strlen(out), sizeof(out)-strlen(out),
                         "BATCH_MATMUL device[%u]: COMPILE_ERROR %d (%s)\\n",
                         i, rc, nnapi_error_name(rc));
                if (mat_comp) Compilation_free(mat_comp);
                continue;
            }
            ANeuralNetworksExecution *mat_exec = NULL;
            rc = Execution_create(mat_comp, &mat_exec);
            float mat_actual[4] = {0, 0, 0, 0};
            if (!rc) rc = Execution_setInput(mat_exec, 0, NULL, mat_a, sizeof(mat_a));
            if (!rc) rc = Execution_setInput(mat_exec, 1, NULL, mat_b, sizeof(mat_b));
            if (!rc) rc = Execution_setOutput(mat_exec, 0, NULL, mat_actual, sizeof(mat_actual));
            if (!rc) rc = Execution_compute(mat_exec);
            if (rc) {
                snprintf(out + strlen(out), sizeof(out)-strlen(out),
                         "BATCH_MATMUL device[%u]: EXECUTION_ERROR %d (%s)\\n",
                         i, rc, nnapi_error_name(rc));
            } else {
                float max_error = 0.0f;
                for (int j = 0; j < 4; ++j) {
                    if (!isfinite(mat_actual[j])) { max_error = INFINITY; break; }
                    const float error = fabsf(mat_actual[j] - mat_expected[j]);
                    if (error > max_error) max_error = error;
                }
                snprintf(out + strlen(out), sizeof(out)-strlen(out),
                         "BATCH_MATMUL device[%u]: %s; shape=2x3*3x2; max_abs_error=%.8g\\n",
                         i, max_error <= 1e-5f ? "EXECUTION_PASS" : "PARITY_FAIL", max_error);
            }
            if (mat_exec) Execution_free(mat_exec);
            Compilation_free(mat_comp);
        }
        Model_free(matmul_model);
    }
    Model_free(model);
    dlclose(lib);
    return (*env)->NewStringUTF(env, out);
}
