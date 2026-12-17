#include "astra_rt.h"
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>

void astra_rt_print_i64(int64_t value) {
    printf("%" PRId64 "\n", value);
}

void astra_rt_print_f64(double value) {
    printf("%g\n", value);
}

void astra_rt_print_bool(uint8_t value) {
    printf("%s\n", value ? "true" : "false");
}

void astra_rt_print_cstr(const char* value) {
    printf("%s\n", value ? value : "(null)");
}

void astra_rt_panic(const char* message, const char* file, int line) {
    fprintf(stderr, "astra panic at %s:%d: %s\n", file, line, message);
    abort();
}
