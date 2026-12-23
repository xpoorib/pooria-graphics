#ifndef PGX_NATIVE_H
#define PGX_NATIVE_H
#include "vm.h"
/* POORIA Graphics native registry. The patched runtime calls
 * pgx_native_find() first inside native_find(), so pgx_* natives join
 * the standard table without touching upstream sources. */
const NativeEntry *pgx_native_find(const char *name);
#endif
