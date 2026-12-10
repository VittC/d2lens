#pragma once
#include <stddef.h>

inline int mbedtls_sha256(const unsigned char*, size_t, unsigned char*, int) { return -1; }
