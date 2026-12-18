# Raphael Android model catalog and download integrity

Status: PLAN / NOT YET IMPLEMENTED.

Target: Xiaomi Mi 9T Pro (raphael), Snapdragon 855 / SM8150, Adreno 640, ARM64, Android, 6 GB RAM.

App base: current fork main, initially inherited from upstream app 0.6. Engine pin: `a9e3f7a7b8357f000118165fce48bf8b7e7d6bed`.

## Goals

- Keep model metadata explicit, versioned, and auditable.
- Prevent a partial, corrupted, incompatible, or untrusted model download from becoming selectable.
- Avoid downloads that cannot reasonably fit the user's storage/memory constraints.
- Preserve upstream model-list customization where possible without weakening integrity.

## Current source audit and implementation

The app already has a pinned manifest format, relative-path validation, resumable `.part` files, per-artifact SHA-256 verification, disk-space preflight, and atomic promotion by rename. The new implementation hardens two gaps in the resume path:

- A HTTP 206 response is accepted only when its `Content-Range` starts at the exact requested offset and declares the manifest's expected total size. Invalid range metadata deletes the partial file before retrying, preventing a bad append and avoiding repeated multi-GB checksum failures.
- Every initial and redirected download URL must remain HTTPS and contain no URL user-info. HTTPS CDN and relative redirects remain supported.

Pure-Java tests cover valid and invalid ranges, HTTPS redirects, downgrade rejection, and URL user-info rejection.

## Work items

1. Trace built-in model metadata, remote model-list parsing, download/resume, storage paths, and model activation.
2. Record for each model: architecture/family, exact revision, file manifest, byte sizes, hashes, tokenizer/config metadata, quantization, engine compatibility, and backend requirements.
3. Validate HTTPS policy, redirect handling, path traversal, duplicate filenames, content length, resumable range semantics, and atomic promotion from staging to ready.
4. Verify SHA-256 per artifact before model activation; reject mismatched or missing manifest entries.
5. Handle disk-space preflight and cleanup of stale/partial downloads safely.
6. Separate model compatibility from mere download completion; only expose models with a supported engine/backend/device profile.
7. Test interruption, retry, corrupted chunks, changed remote manifests, and insufficient storage.

The standalone policy suite passes all 16 range/redirect checks in GitHub Actions. The shared Android Java compile gate is now on `main`; the next PR update will compile this downloader change in the full app source set.

The shared Android compile workflow now bootstraps SDK 36 directly through the runner's `sdkmanager`; this branch is being rechecked against that corrected gate.

## Acceptance

- No model is marked ready until every required artifact passes integrity checks.
- No remote catalog can cause arbitrary file writes or silently downgrade integrity requirements.
- Download resume is validated against server range behavior and final full-file hash.
- UI communicates storage needs and incompatibility clearly.
- No model-size or performance claims without source data and measured results.

## Safety boundary

No ADB, installation, flashing, bootloader unlock, firmware, kernel, partition, or phone-system operations are authorized.
