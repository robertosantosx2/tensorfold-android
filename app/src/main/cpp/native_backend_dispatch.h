#ifndef TF_NATIVE_BACKEND_DISPATCH_H
#define TF_NATIVE_BACKEND_DISPATCH_H

#include <stddef.h>
#include <stdint.h>

typedef void (*TfTokenCallback)(void *, const uint8_t *, size_t);
typedef int (*TfVulkanGenerateMessages)(const char *, const uint8_t *, size_t,
                                        TfTokenCallback, void *);

/* This Android artifact contains the Vulkan engine only. Preserve its result; never
 * retry the same Vulkan implementation through the legacy tf_chat_* alias. */
static inline int tf_generate_vulkan_only(TfVulkanGenerateMessages generate,
                                          const char *model,
                                          const uint8_t *messages,
                                          size_t length,
                                          TfTokenCallback callback,
                                          void *context) {
    if (generate == NULL) return -2;
    return generate(model, messages, length, callback, context);
}

#endif
