#ifndef LS_H
#define LS_H

#include <stdio.h>

/**
 * Run ls-like listing. Writes to `out`, errors to `err`.
 * Returns 0 if every operand succeeded, non-zero if any failed.
 */
int ls_run(int argc, char **argv, FILE *out, FILE *err);

#endif
