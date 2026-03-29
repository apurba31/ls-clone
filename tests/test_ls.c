#define _POSIX_C_SOURCE 200809L

#include "ls.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static void unlink_if_present(const char *dir, const char *name) {
  char path[512];
  snprintf(path, sizeof path, "%s/%s", dir, name);
  unlink(path);
}

static void rmdir_simple(const char *dir) {
  assert(rmdir(dir) == 0);
}

static void touch_in_dir(const char *dir, const char *name) {
  char path[512];
  int n = snprintf(path, sizeof path, "%s/%s", dir, name);
  assert(n > 0 && (size_t)n < sizeof path);
  FILE *f = fopen(path, "w");
  assert(f != NULL);
  assert(fclose(f) == 0);
}

static int run_capture(int argc, char **argv, char *out_buf, size_t out_cap, char *err_buf,
                       size_t err_cap) {
  FILE *out = tmpfile();
  FILE *err = tmpfile();
  assert(out != NULL && err != NULL);

  int rc = ls_run(argc, argv, out, err);

  rewind(out);
  size_t on = fread(out_buf, 1, out_cap - 1U, out);
  out_buf[on] = '\0';
  fclose(out);

  rewind(err);
  size_t en = fread(err_buf, 1, err_cap - 1U, err);
  err_buf[en] = '\0';
  fclose(err);

  return rc;
}

static void test_default_dot_lists_cwd(void) {
  char tpl[] = "ls_c_t1_XXXXXX";
  char *dir = mkdtemp(tpl);
  assert(dir != NULL);

  char cwd[1024];
  assert(getcwd(cwd, sizeof cwd) != NULL);
  assert(chdir(dir) == 0);

  touch_in_dir(".", "zebra.txt");
  touch_in_dir(".", "alpha.txt");

  char *argv[] = {"ls", NULL};
  char ob[4096];
  char eb[1024];
  int rc = run_capture(1, argv, ob, sizeof ob, eb, sizeof eb);
  assert(rc == 0);

  assert(strstr(ob, "alpha.txt") != NULL);
  assert(strstr(ob, "zebra.txt") != NULL);
  char *pa = strstr(ob, "alpha.txt");
  char *pz = strstr(ob, "zebra.txt");
  assert(pa != NULL && pz != NULL && pa < pz);

  assert(chdir(cwd) == 0);
  unlink_if_present(dir, "zebra.txt");
  unlink_if_present(dir, "alpha.txt");
  rmdir_simple(dir);
}

static void test_explicit_path_sorted(void) {
  char tpl[] = "ls_c_t2_XXXXXX";
  char *dir = mkdtemp(tpl);
  assert(dir != NULL);

  touch_in_dir(dir, "b");
  touch_in_dir(dir, "a");
  touch_in_dir(dir, "c");

  char *argv[] = {"ls", dir, NULL};
  char ob[4096];
  char eb[1024];
  int rc = run_capture(2, argv, ob, sizeof ob, eb, sizeof eb);
  assert(rc == 0);

  char *pa = strstr(ob, "a");
  char *pb = strstr(ob, "b");
  char *pc = strstr(ob, "c");
  assert(pa && pb && pc);
  assert(pa < pb && pb < pc);

  unlink_if_present(dir, "a");
  unlink_if_present(dir, "b");
  unlink_if_present(dir, "c");
  rmdir_simple(dir);
}

static void test_long_flag_contains_size(void) {
  char tpl[] = "ls_c_t3_XXXXXX";
  char *dir = mkdtemp(tpl);
  assert(dir != NULL);

  char path[512];
  snprintf(path, sizeof path, "%s/chunky.txt", dir);
  FILE *f = fopen(path, "w");
  assert(f);
  const char *payload = "1234567890";
  assert(fwrite(payload, 1, strlen(payload), f) == strlen(payload));
  assert(fclose(f) == 0);

  char *argv[] = {"ls", "-l", dir, NULL};
  char ob[8192];
  char eb[1024];
  int rc = run_capture(3, argv, ob, sizeof ob, eb, sizeof eb);
  assert(rc == 0);

  assert(strstr(ob, "chunky.txt") != NULL);
  assert(strstr(ob, "10") != NULL);

  unlink_if_present(dir, "chunky.txt");
  rmdir_simple(dir);
}

static void test_missing_dir_fails(void) {
  char *argv[] = {"ls", "/nonexistent/path/ls_clone_zzzz", NULL};
  char ob[256];
  char eb[1024];
  int rc = run_capture(2, argv, ob, sizeof ob, eb, sizeof eb);
  assert(rc != 0);
  assert(strstr(eb, "cannot access") != NULL || strstr(eb, "ls:") != NULL);
}

static void test_invalid_option(void) {
  char *argv[] = {"ls", "-Zbad", NULL};
  char ob[256];
  char eb[1024];
  int rc = run_capture(2, argv, ob, sizeof ob, eb, sizeof eb);
  assert(rc == 2);
}

int main(void) {
  test_default_dot_lists_cwd();
  test_explicit_path_sorted();
  test_long_flag_contains_size();
  test_missing_dir_fails();
  test_invalid_option();
  printf("tests/test_ls: all passed\n");
  return 0;
}
