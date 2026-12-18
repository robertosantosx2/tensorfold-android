# OpenCL device enumeration correction

The Raphael inventory previously passed `~0ULL` to `clGetDeviceIDs`. That is not the OpenCL-defined `CL_DEVICE_TYPE_ALL` mask (`0xFFFFFFFF`) and Qualcomm's ICD correctly returned `CL_INVALID_DEVICE_TYPE` (-31).

The probe now uses the specified mask and decodes common OpenCL errors. This corrects the diagnostic; it does not claim that a device or kernel execution has been validated. The next on-device report is required to establish whether Adreno is enumerated.
