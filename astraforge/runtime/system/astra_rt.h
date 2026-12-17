#ifndef ASTRA_RT_H
#define ASTRA_RT_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct AstraString {
    const char* ptr;
    size_t len;
} AstraString;

void astra_rt_print_i64(int64_t value);
void astra_rt_print_f64(double value);
void astra_rt_print_bool(uint8_t value);
void astra_rt_print_cstr(const char* value);
void astra_rt_panic(const char* message, const char* file, int line);

#ifdef __cplusplus
}
#endif

#endif  // ASTRA_RT_H
