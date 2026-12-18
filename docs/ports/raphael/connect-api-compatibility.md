# Raphael Android TensorFold Connect compatibility

Status: PLAN / PARTIALLY COVERED BY UPSTREAM WORK.

Target: Xiaomi Mi 9T Pro, Android ARM64. App base: current fork main, initially inherited from upstream app 0.6.

## Existing API surface

Upstream README describes an OpenAI-compatible local API at `/v1`, including `/v1/models` and chat completions, per-client authorization, localhost access, and optional Wi-Fi server mode.

Upstream [Android PR #8](https://github.com/ThinkOffApp/tensorfold-android/pull/8) is open as a draft and addresses function calling/tool-role results. It must be reviewed and reconciled before changing this area; do not duplicate or claim its work.

## Current source audit and implementation

The 0.6 app already has per-app grants for local callers, a separate user-enabled Server mode key, loopback-only binding by default, same-local-network checks for remote callers, and a hot-device 503 gate. The tool-call port preserves these controls.

The upstream [PR #8](https://github.com/ThinkOffApp/tensorfold-android/pull/8) is based on the older `f60599d` app commit. This fork's Android 0.6 base is two commits ahead of that common ancestor and changes `ConnectServer.java` for Server mode. The port therefore applies the protocol changes to the current 0.6 file rather than replacing it with the older PR version.

The fork now contains the upstream `ConnectTools` implementation and tests, adapted `ConnectServer` request/response handling, an expanded client README, and a pure-Java workflow. That workflow has passed its parser/history and HTTP tests. A separate Android Java compile workflow has been added; its result is still pending.

## Work items

1. Inspect Connect server, request parsing, streaming response framing, auth/key lifecycle, localhost binding, and Wi-Fi server exposure.
2. Compare request/response behavior with the OpenAI Chat Completions compatibility contract used by representative clients.
3. Review upstream PR #8 diff and tests; port/adapt only missing behavior after confirming the fork's base commit and upstream state.
4. Validate tool_calls, tool role results, assistant continuation, parallel calls if supported, malformed arguments, and streaming deltas.
5. Enforce authentication consistently and avoid logging API keys or prompt content.
6. Test client isolation, disconnect/cancellation, server lifecycle, and Android background restrictions.
7. Document exact supported API subset and limitations.

The Connect protocol tests pass in GitHub Actions. The shared Android Java compile gate is now on `main`; the next PR update will compile the ConnectServer integration against the full app source set.

The shared Android compile workflow now bootstraps SDK 36 directly through the runner's `sdkmanager`; this branch is being rechecked against that corrected gate.

## Acceptance

- No claim of full OpenAI compatibility; document tested subset.
- Correct tool-call round trip and streaming behavior with regression tests.
- Auth required for non-loopback server access; no accidental open LAN listener.
- Secrets and prompt bodies excluded from diagnostics.
- PR #8 changes reconciled rather than duplicated.

## Safety boundary

No ADB, installation, flashing, bootloader unlock, firmware, kernel, partition, or phone-system operations are authorized.
