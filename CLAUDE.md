# CLAUDE.md

Guidance for working in this repository: a port of GNU patch to OpenVMS (IA64, x86-64 and Alpha)
that stores only our deltas over the upstream release tarball. It is built with exactly the
methods of its sibling `~/projects/vms-grep` (github.com/issinoho/vms-grep), and the tools
are copies of vms-m4's (vms-wget's, grep's, extended). Read README.md first; it describes the workflow and design. This
file covers the rules and the pitfalls.

## Ground rules

- **Never edit `staging/`, `cache/` or `out/`.** They are regenerated. Every VMS change is
  either a patch (`patches/NNNN-*.patch`, listed in `patches/series`) or a new file in
  `overlay/`. `tools/prepare.sh` refuses overlay files that would replace upstream files.
- **Change an upstream file with a patch.** Make a pristine copy under `a/` and an edited
  copy under `b/`, run `diff -u a/<path> b/<path>`, and put a `Subject:` line and a short
  explanation above the diff. Guard VMS-only code with `#ifdef __VMS` so the patch could go
  upstream. Patches to the same file stack, so diff against the tree as it stands after the
  earlier patches.
- **Configuration answers** go in `overlay/vms/config/vms-manual.site`, each with a comment
  explaining why. Plain `var=value` lines there override the generated
  `configure-<node>.cache`. Overriding a gnulib result often needs its `gl_cv_*` variable
  too, not just `ac_cv_*` (`mempcpy` needed `gl_cv_onwards_func_mempcpy`).
- **Test exceptions** go in `overlay/vms/tests.skip` (not run) or `overlay/vms/tests.xfail`
  (expected to fail), always with a reason. Before calling a failure "environmental",
  verify patch's behaviour natively; `docs/TESTING.md` records how. Upstream's own
  `XFAIL_TESTS` are picked up automatically.
- **Committed files must not contain real node details.** Use `<ia64-host>`, `<x86-host>`
  and `DISK$USER:[USERNAME.VMS_GREP]`. The real values live only in the git-ignored
  `tools/nodes.conf`.
- Keep `docs/TESTING.md` and the README status table in step with test results.

## patch specifics

- **`config.h` is at the top** (`AC_CONFIG_HEADERS([config.h:config.hin])`); `prepare.sh`
  copies it to `lib/config.h`. gnulib's `parse-datetime.y` is built from its shipped `.c`.
  `descrip.mms` defines `ENABLE_MERGE` (automake adds it with merge.c).
- **`readonly` is a VSI C keyword** (patch 0007); `__align` too (patch 0003).
- **Names in a diff** (patch 0011, `overlay/vms/vms_name.c`): `name_is_valid()` also refuses
  names that escape on VMS (VMS syntax or a logical name as the first component; the CRTL takes
  the rest literally). Smoke cases 9-14. After a change to name handling, check that an ordinary
  create still works before trusting "refused" results.
- **`DECC$RENAME_NO_INHERIT`** is set in `vms_crtl_init.c`: without it `rename()` to a name with
  no type takes the temporary's (`Makefile` became `Makefile.oXXXXXX`, with success status).
- **Configure answers** are x86's since 2.8.1 (`PRIMARY_NODE`, prepare.sh); `configure-ia64.cache`
  is 2.8's, so run `vms_configure.sh ia64` before building there.
- **Plain file names on VMS** (patch 0009, `unsafe = true`): safe.c's `openat()` walk over
  gnulib's emulation failed (ENOENT setting the output file's mode). `name_is_valid()` still
  refuses absolute names and `..`.
- **Exit status:** failed hunks (1) and trouble (2) are errors under DCL (`vms_exit()`).
- **Not supported:** ed-style diffs (need `ed`), RCS/SCCS checkouts.

## Alpha

- `build.sh`/`test.sh`/`kit.sh`/`installcheck.sh` use `vms.sh batch` there (interactive ssh
  output is unreliable; a batch job starts in the login directory, so each job sets default
  to the work directory). `vms.sh` is vms-grep's (it retries a command that never started).
- DCL: compare architecture names with `.EQS.`, never `.EQ.` (integer compare: every name
  equals every other). `build.com` upper-cases `F$GETSYI("ARCH_NAME")` and accepts ALPHA.
- The AXPVMS kit has its own README (`README_AXPVMS.VMS`). One patch level for all
  architectures since 2.8.1 (2.8-vms1 was x86-64 and IA64, 2.8-vms2 Alpha).
- Alpha has no GNV and no Perl: smoke test only (patch's upstream suite needs GNV). The
  smoke test needs no other tool (its diffs are written out in the procedure).
- Configuration: the Alpha uses the shared IA64-derived `config.h`, justified by replaying
  configure's test programs on the node; see the Alpha note in
  `overlay/vms/config/vms-manual.site`.
- The Alpha compiler gives `%CC-W-UNSUPCONVSPEC` (8) for `%td` (hunk-header line numbers in
  `pch.c`, written into a reject file; `ptrdiff_t` is 32 bits there). Harmless: a probe printed
  `%td` correctly over the whole 32-bit range (INT_MIN, INT_MAX, a field width), and a normal
  diff with a failing hunk at line 1234 gave the right `.rej` header and a correct
  "'---' expected at line 3 of patch" message, as the host's patch 2.8 does (2026-11-15).
- The Alpha also gives one `%CC-W-INTOVERFL` in `parse-datetime.y` (`INT_MAX + TM_YEAR_BASE`
  inside gnulib's `ckd_sub` fallback). Harmless: a probe of the same macros reported the
  overflow at exactly the limits (year +/-2147485547 fine, 2147485548 overflows) and normal
  values correctly. Messages `QUESTCOMPARE` (86) and `QUESTCOMPARE1` (2) are informational.

## Commands

```sh
tools/prepare.sh                        # always first after changing patches/overlay
tools/build.sh <ia64|x86|alpha> [ALL|CLEAN] [KEEP_GOING]
tools/test.sh <node>                    # smoke test
tools/gnvtest.sh x86 [tests...]         # upstream suite (x86 only; ~90 min for all)
tools/vms.sh <node> dcl '<cmd>' ...     # run DCL; also run/batch/put/get
tools/kit.sh <node>                     # PCSI kit -> out/kits/ (producer ISSINOHO)
tools/installcheck.sh <node>            # install kit, verify, smoke-test, remove (changes system; ask first)
tools/vms_configure.sh <node>           # once per upstream release, 45-65 min
```

Run long operations (full builds take ~30 min on IA64 and longer on the x86 VM; the test
suite ~90 min; configure up to 70 min) with `run_in_background` and poll for completion.
MMS does not track compiler flags: after changing `ccflags.txt` or `CFLAGS` in
`descrip.mms`, run `tools/build.sh <node> CLEAN` first.

## VMS and tooling pitfalls (learned the hard way)

- **Use `tools/vms.sh`, never raw `ssh host cmd`.** Raw ssh output is often lost, and
  sessions sometimes never close. vms.sh logs to a file and waits for a completion marker.
- **Never use `WAIT` in DCL run over ssh**; it hangs (batch jobs are fine).
- **Never edit a bash script that is running.** bash reads scripts incrementally. Replace
  long-running tools atomically (write a copy, then `mv`).
- **Don't use `pkill -f` / `pgrep -f`** with a pattern that also matches your own shell's
  command line. Kill by explicit PID. On VMS, stop only processes this session started
  (they are network/batch processes of the work account); leave interactive sessions alone.
- **DCL details:**
  - `F$SEARCH` with a wildcard needs a stream id when other `F$SEARCH` calls happen in the
    same loop.
  - Batch jobs default to `/LIST` and `/MAP`.
  - DCL command lines are limited to about 4096 bytes (hence the wildcard librarian step).
  - `CALL` arguments are upper-cased unless quoted.
  - `SYS$LOGIN:[.X]` is not valid on these nodes.
- **`sftp put -r` into an existing directory nests a copy**; push.sh uploads file by file.
- **Run `tools/prepare.sh` after every change to `patches/` or `overlay/`.** build.sh and
  kit.sh push whatever is in `staging/`; forgetting this once shipped a stale kit.
- **stdout on VMS is often record-oriented** (terminal, `/OUTPUT` log, mailbox). The CRTL
  turns each `fwrite` item into a record (the sed and grep ports write with `putc`), and a host-side
  `grep` treats output containing a NUL as binary (use `grep -a`).
- **GNV quirks:**
  - Shell functions inside pipelines get the wrong arguments.
  - Empty arguments are dropped when bash runs a VMS image.
  - VMS pipes have no SIGPIPE.
  - A `timeout` that fires in a batch job kills the whole process tree.
  - IA64's GNV is bash 1.14 and cannot run the upstream suite; use the regex tables there.
  - `printf` to a VMS file ends every write with a newline (each write is a record), so
    tests that build exact bytes with printf fail; verify them natively with VSI Perl.
  - An assignment prefix on a function call (`LC_ALL=x func`) stays set afterwards.
- **CRTL quirks** that matter (shared with grep and sed) are documented in
  vms-grep's `docs/vms-environment.md`:
  - no `#include_next`; text-library includes instead;
  - `open()` of a directory fails;
  - `setlocale("")` ignores environment variables;
  - UTF-8 decoding bugs;
  - `mempcpy` is a macro;
  - argument case under traditional parse style.

## Commits

Commit in logical steps with messages that explain the VMS reason for each change. Don't
push without the user asking. The GitHub remote is `origin`
(github.com/issinoho/vms-patch), branch `main`.
