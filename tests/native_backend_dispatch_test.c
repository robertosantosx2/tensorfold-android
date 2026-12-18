#include "native_backend_dispatch.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static int calls;
static int expected_result;
static const char *seen_model;
static const uint8_t *seen_messages;
static size_t seen_length;
static void *seen_context;

static int mock_generate(const char *model, const uint8_t *messages, size_t length,
                         TfTokenCallback callback, void *context) {
    (void)callback;
    calls++;
    seen_model = model;
    seen_messages = messages;
    seen_length = length;
    seen_context = context;
    return expected_result;
}

int main(void) {
    const char *model = "/models/lfm3";
    const uint8_t messages[] = "{\"role\":\"user\"}";
    int context = 7;

    expected_result = 0;
    assert(tf_generate_vulkan_only(mock_generate, model, messages, sizeof(messages) - 1,
                                   NULL, &context) == 0);
    assert(calls == 1);
    assert(seen_model == model);
    assert(seen_messages == messages);
    assert(seen_length == sizeof(messages) - 1);
    assert(seen_context == &context);

    expected_result = -2; /* Vulkan cannot open: propagate, do not retry another alias. */
    assert(tf_generate_vulkan_only(mock_generate, model, messages, sizeof(messages) - 1,
                                   NULL, &context) == -2);
    assert(calls == 2);

    expected_result = 1; /* A model/runtime error is also propagated unchanged. */
    assert(tf_generate_vulkan_only(mock_generate, model, messages, sizeof(messages) - 1,
                                   NULL, &context) == 1);
    assert(calls == 3);

    assert(tf_generate_vulkan_only(NULL, model, messages, sizeof(messages) - 1,
                                   NULL, &context) == -2);
    assert(calls == 3);
    puts("native backend dispatch: PASS");
    return 0;
}
