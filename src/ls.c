#define _POSIX_C_SOURCE 200809L

#include "ls.h"

#include <sys/stat.h>
#include <sys/types.h>

#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef struct {
  char *name;
  unsigned char dtype;
} entry_t;

static int cmp_entry(const void *a, const void *b) {
  const entry_t *ea = a;
  const entry_t *eb = b;
  return strcmp(ea->name, eb->name);
}

static char type_from_mode(mode_t m) {
  if (S_ISREG(m)) {
    return '-';
  }
  if (S_ISDIR(m)) {
    return 'd';
  }
  if (S_ISLNK(m)) {
    return 'l';
  }
  if (S_ISCHR(m)) {
    return 'c';
  }
  if (S_ISBLK(m)) {
    return 'b';
  }
  if (S_ISFIFO(m)) {
    return 'p';
  }
  if (S_ISSOCK(m)) {
    return 's';
  }
  return '?';
}

static char type_from_dirent(unsigned char d_type, mode_t st_mode, int have_stat) {
  if (!have_stat) {
    switch (d_type) {
      case DT_REG:
        return '-';
      case DT_DIR:
        return 'd';
      case DT_LNK:
        return 'l';
      case DT_CHR:
        return 'c';
      case DT_BLK:
        return 'b';
      case DT_FIFO:
        return 'p';
      case DT_SOCK:
        return 's';
      default:
        return '?';
    }
  }
  return type_from_mode(st_mode);
}

static void mode_string(mode_t mode, char out[11]) {
  out[0] = type_from_mode(mode);
  out[1] = (mode & S_IRUSR) ? 'r' : '-';
  out[2] = (mode & S_IWUSR) ? 'w' : '-';
  out[3] = (mode & S_IXUSR) ? 'x' : '-';
  out[4] = (mode & S_IRGRP) ? 'r' : '-';
  out[5] = (mode & S_IWGRP) ? 'w' : '-';
  out[6] = (mode & S_IXGRP) ? 'x' : '-';
  out[7] = (mode & S_IROTH) ? 'r' : '-';
  out[8] = (mode & S_IWOTH) ? 'w' : '-';
  out[9] = (mode & S_IXOTH) ? 'x' : '-';
  out[10] = '\0';
}

static void format_mtime(time_t t, char *buf, size_t buflen) {
  /* localtime is not thread-safe; fine for this single-threaded tool. */
  struct tm *tm = localtime(&t);
  if (tm == NULL) {
    snprintf(buf, buflen, "?");
    return;
  }
  if (strftime(buf, buflen, "%Y-%m-%d %H:%M", tm) == 0) {
    snprintf(buf, buflen, "?");
  }
}

static char *join_path(const char *dir, const char *name, FILE *err) {
  size_t dl = strlen(dir);
  size_t nl = strlen(name);
  size_t need = dl + 1U + nl + 1U;
  char *p = malloc(need);
  if (p == NULL) {
    fprintf(err, "ls: out of memory\n");
    return NULL;
  }
  memcpy(p, dir, dl);
  p[dl] = '/';
  memcpy(p + dl + 1U, name, nl + 1U);
  return p;
}

static int push_entry(entry_t **entries, size_t *n, size_t *cap, const char *name,
                      unsigned char dtype, FILE *err) {
  if (*n == *cap) {
    size_t ncap = *cap == 0 ? 16U : *cap * 2U;
    entry_t *ne = realloc(*entries, ncap * sizeof **entries);
    if (ne == NULL) {
      fprintf(err, "ls: out of memory\n");
      return -1;
    }
    *entries = ne;
    *cap = ncap;
  }
  (*entries)[*n].name = strdup(name);
  if ((*entries)[*n].name == NULL) {
    fprintf(err, "ls: out of memory\n");
    return -1;
  }
  (*entries)[*n].dtype = dtype;
  (*n)++;
  return 0;
}

static void free_entries(entry_t *entries, size_t n) {
  for (size_t i = 0; i < n; i++) {
    free(entries[i].name);
  }
  free(entries);
}

static int list_one_dir(const char *path, int long_fmt, FILE *out, FILE *err) {
  DIR *dirp = opendir(path);
  if (dirp == NULL) {
    fprintf(err, "ls: cannot access '%s': %s\n", path, strerror(errno));
    return 1;
  }

  entry_t *entries = NULL;
  size_t n = 0;
  size_t cap = 0;
  struct dirent *dp;
  while ((dp = readdir(dirp)) != NULL) {
    if (push_entry(&entries, &n, &cap, dp->d_name, (unsigned char)dp->d_type, err) != 0) {
      closedir(dirp);
      free_entries(entries, n);
      return 1;
    }
  }
  if (closedir(dirp) != 0) {
    fprintf(err, "ls: closedir '%s': %s\n", path, strerror(errno));
    free_entries(entries, n);
    return 1;
  }

  qsort(entries, n, sizeof *entries, cmp_entry);

  for (size_t i = 0; i < n; i++) {
    char *full = join_path(path, entries[i].name, err);
    if (full == NULL) {
      free_entries(entries, n);
      return 1;
    }

    struct stat st;
    int st_ok = (lstat(full, &st) == 0);
    if (!st_ok && (long_fmt || entries[i].dtype == DT_UNKNOWN)) {
      fprintf(err, "ls: cannot stat '%s': %s\n", full, strerror(errno));
    }

    char tc = type_from_dirent(entries[i].dtype, st.st_mode, st_ok);
    if (entries[i].dtype == DT_UNKNOWN || long_fmt) {
      tc = st_ok ? type_from_mode(st.st_mode) : '?';
    }

    if (long_fmt) {
      if (st_ok) {
        char perm[11];
        mode_string(st.st_mode, perm);
        char tbuf[64];
        format_mtime(st.st_mtime, tbuf, sizeof tbuf);
        fprintf(out, "%s %2lu %8lld %s %s\n", perm, (unsigned long)st.st_nlink,
                (long long)st.st_size, tbuf, entries[i].name);
      } else {
        fprintf(out, "?????????? ?        ? ? %s\n", entries[i].name);
      }
    } else {
      fprintf(out, "%c %s\n", tc, entries[i].name);
    }
    free(full);
  }

  free_entries(entries, n);
  return 0;
}

static int parse_args(int argc, char **argv, FILE *err, int *long_fmt, int *first_operand) {
  *long_fmt = 0;
  int i = 1;
  while (i < argc && argv[i][0] == '-' && argv[i][1] != '\0') {
    if (strcmp(argv[i], "-l") == 0) {
      *long_fmt = 1;
      i++;
      continue;
    }
    if (strcmp(argv[i], "--") == 0) {
      i++;
      break;
    }
    fprintf(err, "%s: invalid option -- '%s'\n", argv[0], argv[i] + 1);
    return -1;
  }
  *first_operand = i;
  return 0;
}

int ls_run(int argc, char **argv, FILE *out, FILE *err) {
  int long_fmt;
  int i0;
  if (parse_args(argc, argv, err, &long_fmt, &i0) != 0) {
    return 2;
  }

  int npaths = argc - i0;
  int any_fail = 0;

  if (npaths == 0) {
    if (list_one_dir(".", long_fmt, out, err) != 0) {
      any_fail = 1;
    }
    return any_fail ? 1 : 0;
  }

  for (int p = 0; p < npaths; p++) {
    const char *path = argv[i0 + p];
    if (npaths > 1) {
      fprintf(out, "%s:\n", path);
    }
    if (list_one_dir(path, long_fmt, out, err) != 0) {
      any_fail = 1;
    }
    if (npaths > 1 && p + 1 < npaths) {
      fprintf(out, "\n");
    }
  }

  return any_fail ? 1 : 0;
}
