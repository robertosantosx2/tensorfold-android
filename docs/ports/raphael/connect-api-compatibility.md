# Raphael Android TensorFold Connect compatibility

Status: **APP-SIDE PROTOCOL SUPPORT IMPLEMENTED AND CI-TESTED; ON-DEVICE INFERENCE NOT VERIFIED ON RAPHAEL.**

Target: Xiaomi Mi 9T Pro, Android 10 / API 29, ARM64.

## Implemented in the fork

App PR #4 ports client-side function calling and matching tool-result messages to the Android 0.6 Connect server. It includes:

- Function definitions and supported tool-choice handling.
- Assistant tool-call responses with IDs and JSON arguments.
- Matching `role: "tool"` result messages in subsequent requests.
- Context fitting that preserves the call/result relationship.
- Streaming and non-streaming response handling.
- Regression tests for HTTP behavior and tool-call protocol.

The existing authorization boundary remains: loopback callers require an app grant; LAN server mode is opt-in and uses its separate key. The port does not expose LocalFrontier's private on-device tools to remote clients.

## Validation boundary

The protocol and HTTP regression suites have passed in GitHub Actions. This is app-side software validation. It does not prove that a model can load or generate on Raphael. The measured Adreno 640 fails the pinned engine's Vulkan 1.2 / 16-bit storage-buffer requirements, and the app correctly refuses inference before native startup.

## Remaining gates

1. Run the Connect protocol against a real model once a viable Raphael inference backend exists.
2. Verify loopback grants, LAN opt-in, key rejection, client isolation, disconnect/cancellation and service lifecycle on Android 10.
3. Record the supported OpenAI-compatible subset; do not claim complete API compatibility.
4. Keep secrets and prompt bodies out of diagnostics.

No successful Connect inference on Raphael is claimed. No device-system modification is in scope.
