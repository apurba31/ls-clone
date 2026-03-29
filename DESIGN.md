# ls clone — architecture (ARCHITECT)

## 1. Directory traversal flow

1. **Parse argv** — options (`-l`) then operands (paths). If no operands, default to `"."`.
2. **Per path** — `opendir(path)`; on failure, log to stderr and continue (aggregate exit status ≠ 0).
3. **Read loop** — `readdir(dirp)` until `NULL`. Each entry yields a `struct dirent *`; copy `d_name` before the next `readdir` if we need to retain it (we sort, so we copy into an array).
4. **Optional metadata** — For `-l`, or when `d_type == DT_UNKNOWN`, `stat(2)` or `lstat(2)` on `path/name` (joined with `/`). Use `lstat` for the line we print so symlinks show as links, not targets.
5. **Sort** — Sort entry names with `strcmp` (deterministic; production `ls` often uses `strcoll`).
6. **Print** — One line per entry; `closedir(dirp)`; free copied names and any per-entry buffers.

**Invariants:** Never use `dirent->d_name` after the next `readdir` on the same `DIR *` without having copied it. Join paths without overflowing (dynamic allocation or bounded checks).

## 2. `struct dirent` usage

| Field        | Use |
|-------------|-----|
| `d_name`    | File name only; not a full path. |
| `d_type`    | Fast type hint (`DT_REG`, `DT_DIR`, `DT_LNK`, …). If `DT_UNKNOWN`, fall back to `lstat`. On glibc, expose these with `_DEFAULT_SOURCE` (see `Makefile` `CPPFLAGS`). |
| `d_ino`     | Optional for future `-i`; not required for MVP. |

**Edge case:** Some filesystems/network mounts omit type in `d_type`; **always** `lstat` when `DT_UNKNOWN` before trusting type for display.

## 3. Syscall / libc flow

User code calls **POSIX directory API** (libc), which on Linux typically wraps **`getdents` / `getdents64`** kernel interface:

- `opendir` → `open(2)` the directory (implementation-defined flags) → allocate `DIR`, associate fd.
- `readdir` → fills or returns a `dirent` backed by libc buffer; may call `getdents*` until a record is available.
- `closedir` → `close(2)` underlying fd, free `DIR`.

For long listing:

- `lstat(path, &st)` per entry (or `fstatat(AT_FDCWD, relpath, …, AT_SYMLINK_NOFOLLOW)` where available).

**Constraint alignment:** Prefer direct `open`/`getdents` only if we drop `opendir`/`readdir`; this project uses **`opendir` / `readdir` / `closedir`** per task, and **`lstat`** for `-l` and unknown types.

## 4. Error handling

| Failure            | Behavior |
|--------------------|----------|
| `opendir`          | `perror`/`strerror` with path; exit code 1; try remaining operands. |
| `lstat` on entry   | Print warning to stderr, still list name with `?` or minimal info. |
| `malloc`           | Print fatal message to stderr; exit 1. |

**Aggregate exit code:** 0 if all operands succeeded; non-zero if any operand failed (common `ls` behavior).

## 5. Memory usage

- **O(n)** in number of entries per directory: array of pointers to **heap-copied** names (from `strdup`) plus optional parallel arrays for cached `stat` or type.
- **No** retention of `readdir` pointers after copy.
- **Path buffer:** allocate `strlen(dir) + 1 + strlen(name) + 1` per `lstat` (reuse one buffer in a tight loop to reduce allocations).
- **Peak:** one directory at a time in this MVP (no recursive `-R`).

---

## REVIEWER (quick pass)

- Path join: reject `name` containing `/` (should not happen from `readdir`); still use safe concatenation.
- Avoid TOCTOU for correctness demos; full hardening would use `openat` + `fstatat` (future work).

## TESTER

- Temp dir with known files; capture `stdout` via `tmpfile()`; assert ordering and `-l` fields.
- Missing directory → stderr + non-zero exit.

## PERFORMANCE ENGINEER

- Hot path: `readdir` + sort (`O(n log n)`) + `lstat` per file for `-l` (`O(n)` syscalls). Bottleneck on large dirs is **`lstat` storm**; `d_type` avoids some stats for short mode-only display when not `-l`.

## TEACHER (why this shape)

- **`readdir` copies** teach the POSIX lifetime rule.
- **`d_type` + `lstat`** shows the fast-path vs correct-path tradeoff.
- **Separate `ls.c` from `main.c`** keeps the core testable without spawning a process.
