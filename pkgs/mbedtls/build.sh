#!/bin/sh
. "$(dirname "$0")/../common.sh"; src mbedtls-3.6.8
sed -i 's|^#define MBEDTLS_NET_C|//&|; s|^#define MBEDTLS_TIMING_C|//&|; s|^#define MBEDTLS_SELF_TEST|//&|; s|^//#define MBEDTLS_NO_PLATFORM_ENTROPY|#define MBEDTLS_NO_PLATFORM_ENTROPY|; s|^//#define MBEDTLS_ENTROPY_HARDWARE_ALT|#define MBEDTLS_ENTROPY_HARDWARE_ALT|; s|^//#define MBEDTLS_PLATFORM_MS_TIME_ALT|#define MBEDTLS_PLATFORM_MS_TIME_ALT|; s|^#define MBEDTLS_PSA_CRYPTO_STORAGE_C|//&|; s|^#define MBEDTLS_PSA_ITS_FILE_C|//&|' include/mbedtls/mbedtls_config.h
cat > library/machten.c <<'E'
/* entropy from the seed file, time from gettimeofday */
#include "common.h"
#include "mbedtls/platform_time.h"
#include <stdlib.h>
#include <sys/time.h>
int mbedtls_hardware_poll(void *d, unsigned char *o, size_t n, size_t *got) { (void)d; arc4random_buf(o, n); *got = n; return 0; }
mbedtls_ms_time_t mbedtls_ms_time(void) { struct timeval t; gettimeofday(&t, 0); return t.tv_sec * 1000LL + t.tv_usec / 1000; }
E
sed -i 's/^\(OBJS_CRYPTO *= *\\\)/\1\n\t     machten.o \\/' library/Makefile
make -C library $J static CC="$CC" AR="$AR" RL="$RANLIB" ARFLAGS=crs CFLAGS="-O3 -w" > make.log 2>&1 || { grep -E 'rror' make.log | head -20; exit 1; }
mkdir -p $DEP/lib $DEP/include; cp library/*.a $DEP/lib/; cp -r include/mbedtls include/psa $DEP/include/; ls -la library/*.a
