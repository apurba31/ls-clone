#include "ls.h"

#include <stdio.h>

int main(int argc, char **argv) {
  int rc = ls_run(argc, argv, stdout, stderr);
  return rc;
}
