#include <jni.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <vulkan/vulkan.h>

#define APPEND(...) do { \
    size_t used = strlen(out); \
    if (used < sizeof(out) - 1) snprintf(out + used, sizeof(out) - used, __VA_ARGS__); \
} while (0)

JNIEXPORT jstring JNICALL
Java_com_thinkoff_tensorfold_VulkanProbe_probeNative(JNIEnv *env, jclass cls) {
    (void) cls;
    char out[8192] = "Vulkan capability probe (read-only)\n";
    uint32_t loader_version = VK_API_VERSION_1_0;
    PFN_vkEnumerateInstanceVersion enumerate_version =
        (PFN_vkEnumerateInstanceVersion) vkGetInstanceProcAddr(VK_NULL_HANDLE, "vkEnumerateInstanceVersion");
    if (enumerate_version) enumerate_version(&loader_version);
    APPEND("Loader API: %u.%u.%u\n", VK_VERSION_MAJOR(loader_version),
           VK_VERSION_MINOR(loader_version), VK_VERSION_PATCH(loader_version));

    VkApplicationInfo app = {0};
    app.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    app.pApplicationName = "TensorFold capability probe";
    app.applicationVersion = 1;
    app.pEngineName = "TensorFold";
    app.engineVersion = 1;
    app.apiVersion = loader_version < VK_API_VERSION_1_1 ? VK_API_VERSION_1_0 : VK_API_VERSION_1_1;
    VkInstanceCreateInfo ci = {0};
    ci.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    ci.pApplicationInfo = &app;
    VkInstance instance = VK_NULL_HANDLE;
    VkResult result = vkCreateInstance(&ci, NULL, &instance);
    if (result != VK_SUCCESS) {
        APPEND("vkCreateInstance failed: %d\n", (int) result);
        return (*env)->NewStringUTF(env, out);
    }

    uint32_t count = 0;
    result = vkEnumeratePhysicalDevices(instance, &count, NULL);
    if (result != VK_SUCCESS || count == 0) {
        APPEND("No Vulkan physical device (result=%d, count=%u)\n", (int) result, count);
        vkDestroyInstance(instance, NULL);
        return (*env)->NewStringUTF(env, out);
    }
    VkPhysicalDevice devices[8];
    if (count > 8) count = 8;
    result = vkEnumeratePhysicalDevices(instance, &count, devices);
    if (result != VK_SUCCESS) {
        APPEND("vkEnumeratePhysicalDevices failed: %d\n", (int) result);
        vkDestroyInstance(instance, NULL);
        return (*env)->NewStringUTF(env, out);
    }

    PFN_vkGetPhysicalDeviceFeatures2 get_features2 =
        (PFN_vkGetPhysicalDeviceFeatures2) vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceFeatures2");
    for (uint32_t i = 0; i < count; ++i) {
        VkPhysicalDeviceProperties props;
        VkPhysicalDeviceMemoryProperties memory;
        vkGetPhysicalDeviceProperties(devices[i], &props);
        vkGetPhysicalDeviceMemoryProperties(devices[i], &memory);
        APPEND("\nDevice %u: %s\n", i, props.deviceName);
        APPEND("  API: %u.%u.%u; driverVersion: %u; vendorId: 0x%04x; deviceId: 0x%04x\n",
               VK_VERSION_MAJOR(props.apiVersion), VK_VERSION_MINOR(props.apiVersion),
               VK_VERSION_PATCH(props.apiVersion), props.driverVersion, props.vendorID, props.deviceID);
        APPEND("  maxStorageBufferRange: %llu\n", (unsigned long long) props.limits.maxStorageBufferRange);
        APPEND("  maxPerStageDescriptorStorageBuffers: %u\n", props.limits.maxPerStageDescriptorStorageBuffers);
        APPEND("  maxDescriptorSetStorageBuffers: %u\n", props.limits.maxDescriptorSetStorageBuffers);
        APPEND("  maxMemoryAllocationCount: %u\n", props.limits.maxMemoryAllocationCount);
        APPEND("  maxPushConstantsSize: %u\n", props.limits.maxPushConstantsSize);
        APPEND("  minStorageBufferOffsetAlignment: %llu\n",
               (unsigned long long) props.limits.minStorageBufferOffsetAlignment);

        VkPhysicalDeviceFeatures core_features;
        vkGetPhysicalDeviceFeatures(devices[i], &core_features);
        APPEND("  shaderStorageBufferArrayDynamicIndexing: %s\n",
               core_features.shaderStorageBufferArrayDynamicIndexing ? "true" : "false");

        VkPhysicalDevice16BitStorageFeatures storage16 = {0};
        storage16.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_16BIT_STORAGE_FEATURES;
        if (props.apiVersion >= VK_API_VERSION_1_1 && get_features2) {
            VkPhysicalDeviceFeatures2 features = {0};
            features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
            features.pNext = &storage16;
            get_features2(devices[i], &features);
            APPEND("  storageBuffer16BitAccess: %s\n", storage16.storageBuffer16BitAccess ? "true" : "false");
        } else {
            APPEND("  storageBuffer16BitAccess: not queryable (device API < 1.1 or properties2 unavailable)\n");
        }

        for (uint32_t h = 0; h < memory.memoryHeapCount; ++h) {
            APPEND("  heap[%u]: size=%llu MiB; flags=0x%x%s\n", h,
                   (unsigned long long) (memory.memoryHeaps[h].size / (1024 * 1024)),
                   memory.memoryHeaps[h].flags,
                   (memory.memoryHeaps[h].flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT) ? " device-local" : "");
        }
    }
    vkDestroyInstance(instance, NULL);
    return (*env)->NewStringUTF(env, out);
}
