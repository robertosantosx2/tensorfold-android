# Raphael Android model catalog and download integrity

Status: **CORE DOWNLOAD-INTEGRITY SAFEGUARDS IMPLEMENTED AND CI-TESTED; MODEL RUNTIME COMPATIBILITY REMAINS SEPARATE.**

Target: Xiaomi Mi 9T Pro (`raphael`), Snapdragon 855 / SM8150, Adreno 640, Android 10 / API 29, 6 GB marketed RAM.

## Implemented safeguards

The Android app already used pinned model metadata, relative-path validation, resumable partial files, per-artifact SHA-256 verification, disk-space preflight and atomic promotion. The Raphael port hardens the resume and redirect boundaries:

- A HTTP 206 response is accepted only when `Content-Range` starts at the exact requested offset and declares the manifest's expected total size.
- Invalid range metadata invalidates the partial file before retry, preventing corrupt append behavior.
- Initial and redirected download URLs must remain HTTPS and cannot contain URL user-info.
- HTTPS CDN and relative redirects remain supported.
- Regression tests cover valid/invalid ranges, redirect behavior, downgrade rejection and URL user-info rejection.

App PRs #2 and #10 are merged. The pure-Java download-policy workflow passes in GitHub Actions.

## Important separation

A file passing integrity checks is not proof that its model architecture, quantization or backend is supported on the device. Download completion must not be presented as inference readiness.

For Raphael, the pinned engine requires Vulkan 1.2 and 16-bit storage-buffer access, but the Adreno 640 probe reports Vulkan 1.1.87 and no 16-bit storage-buffer access. The app's preflight now refuses model inference on this hardware. No successful model load or generation on Raphael is claimed.

## Remaining gates

1. Keep each model's exact revision, file sizes, hashes, tokenizer/config metadata, quantization and engine/backend requirements auditable.
2. Validate interruption/retry and final full-file hash on representative Android devices.
3. Preserve the distinction between downloaded, integrity-verified, backend-compatible and successfully loaded states.
4. Reassess storage and memory admission only against the actual candidate backend and device measurements.

No model-size or performance claims are made without source data and measured results. No device-system modification is in scope.
