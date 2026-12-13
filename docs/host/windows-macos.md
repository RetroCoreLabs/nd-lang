# Building the host tools and runtime on Windows and macOS

Written 2026-10-12. What was run is said for each line; what was not run is said as that.

## Windows: MinGW GCC (w64devkit), CMake, Ninja

w64devkit was found on this machine (GCC 16.2.0, CMake and Ninja in the same `bin` folder). The
tool chain of the project is that and nothing else (`CMakeLists.txt`, `build.bat`).

Commands, by hand, from a shell where w64devkit's `bin` is first on `PATH`:

```
cmake -S . -B build\win -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=gcc
ninja -C build\win planc planc ndlibxmsg ndlibscreen ndxmsgd chat_host_server chat_host_client
ninja -C build\win host_unit_tests host_mon_tests host_monlib_tests host_monx_tests ^
                   host_xmsg_tests host_screen_tests
```

Or `build.bat` (release into `build\win\`; `build.bat test` runs ctest) with the environment
variable `W64DEVKIT` naming the folder w64devkit was unpacked to. The submodule must be there:
`git submodule update --init --recursive external/ndmonlib`.

What was run (Debug build, no sanitizers, in a build folder of its own):

| Step | Result |
|---|---|
| configure | works |
| the targets above | build; no `-Werror` stop in the debug build (the stop of the release build is below) |
| the six host unit programs, started with standard input from `NUL` | all pass: `host_unit` 160 checks, `host_unit_mon` 72, `host_unit_monlib` 37, `host_unit_monx` 32, `host_unit_xmsg` 195, `host_unit_screen` 76 |
| the chat server and client, built by `planc` and linked | build and link |
| the pair by hand | joins `LOBBY` as `SYSTEM@D100`, `hello world`, `/who`, topic, `bye`, exit 0 (not the real script, not compared with the real stream) |
| `build.bat`, `build.bat debug` | both stop, in code that is not the host track's: see the section below |
| `e2e_chat_host`, `e2e_host` | `e2e_chat_host` says NOT RUN (77): it forks. `e2e_host` was not run on Windows |

What the Windows build needed that POSIX did not (found by building, not by reading):
`winsock2.h` before `windows.h` (`src/planc/runtime/planc_term.c`, GCC warns and `-Werror` stops);
`libplanc` links `ws2_32` (`src/planc/runtime/CMakeLists.txt`) because `planc_term.c` asks a socket with
`select`; and `xn_recv_some` must ask for the socket error before it changes the socket mode
(`src/planc/runtime/ndlibxmsg/xmsg_net.c`: 48 of 191 checks of `host_unit_xmsg` failed until then).

## `build.bat`, the whole tree (2026-10-12, GCC 16.2.0)

Both stops that were here are fixed (BUGS.md H10, H11): `nd500_emit` keeps its arguments in
static variables over `setjmp`; `e2e_nd500.c` uses `%llu`. Behind them the release build also
stopped on `-Wformat-truncation` in the ND-500 back end and three tests; fixed in the same pass
(H10 says how). `build.bat` (release) and `build.bat debug` both finish. Measured, release
build, `ctest` with standard input from `NUL`: 20 tests; `unit`, `ndlink_unit`, `brf_unit`, the
six `host_unit*`, and `e2e_host` (it needed two fixes in `tests/host/e2e_host.c`: one more pair
of quotes round the command for `cmd /c`, and `-lws2_32`) pass; `tools_unit` fails 1 of 49
cases (BUGS.md H13). The Debug build's tests were not run on Windows.

Not run on Windows (skipped by their own check): `ndlink_oracle`, `e2e_nd500`, `ndlink_chat`,
`bytes_nd500`, `bytes_nd500_lengths`, `domains_nd500`, `e2e_nd100` (they call the WSL-side
tools nd500-as and the oracle scripts; the reason each one prints is in the ctest log, not
re-read for this note), `e2e_chat_host` and `host_unit_term` (process control and a terminal).

What is NOT written for Windows, and says so:

- The terminal: a pipe is asked with `PeekNamedPipe`, a file with its position, a console with
  `_kbhit` (`src/planc/runtime/planc_term.c`); there is no raw mode for a console and no VT processing is
  switched on, so a real Windows console shows the escape sequences of the screen library as
  text unless it is Windows Terminal. Not tried on a console, only on pipes and files.
- `e2e_chat_host` (process control with `fork`): no Windows form.
- The sleep of `267B TimeOut` on Windows is a loop of 5 ms sleeps that watches the message
  socket and the keyboard; run on a pipe only.

## macOS

**Not built and not run: there is no macOS machine here.** What is known by reading:

- The code is C99 with the POSIX calls of `poll`, `termios`, `select`, `fork` (the test only).
  `src/planc/runtime/ndlibxmsg/xmsg_net.c` uses `signal(SIGPIPE, SIG_IGN)` and `fcntl`; nothing Linux
  specific was knowingly used (no `epoll`, no `MSG_NOSIGNAL`).
- `external/ndmonlib` needs POSIX names with compiler extensions on (N6 of
  `docs/host/ndmonlib-review.md`); `src/planc/runtime/CMakeLists.txt` switches them on.
- `__attribute__((unused))` and `__attribute__((constructor))` (`src/planc/runtime/planc_monx.c`) are GCC
  and Clang; Apple's compiler is Clang.
- Endianness and `uint32_t` arithmetic: the runtime does not depend on the host order, and
  Apple Silicon is little endian; the big endian host of PLAN.md phase 5 todo 8 is still not
  tried.

The commands would be `cmake -S . -B build/mac -G Ninja && ninja -C build/mac && ctest
--test-dir build/mac`, with the Xcode command line tools, CMake and Ninja installed. Unverified.
