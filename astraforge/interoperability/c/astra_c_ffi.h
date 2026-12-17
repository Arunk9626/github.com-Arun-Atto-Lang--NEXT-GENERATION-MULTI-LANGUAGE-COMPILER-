#ifndef ASTRA_C_FFI_H
#define ASTRA_C_FFI_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Standard C ABI descriptor passed between Astra modules and C libraries
typedef struct AstraFFISlice {
    const uint8_t* data;
    uint64_t len;
} AstraFFISlice;

int64_t astra_ffi_abi_version(void);

#ifdef __cplusplus
}
#endif

#endif  // ASTRA_C_FFI_H
