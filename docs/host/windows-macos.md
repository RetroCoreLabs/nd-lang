# Building the host tools and runtime on Windows and macOS

Written 2026-10-12. What was run is said for each line; what was not run is said as that.

## Windows: MinGW GCC (w64devkit), CMake, Ninja

w64devkit was found on this machine (GCC 16.2.0, CMake and Ninja in the same `bin` folder). The
tool chain of the project is that and nothing else (`CMakeLists.txt`, `build.bat`).

Commands, by hand, from a shell where w64devkit's `bin` is first on `PATH`:

```
cmake -S . -B build\win -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=gcc
ninja -C build\win plancc planc ndlibxmsg ndlibscreen ndxmsgd chat_host_server chat_host_client
ninja -C build\win host_unit_tests host_mon_tests host_monlib_tests host_monx_tests ^
                   host_xmsg_tests host_screen_tests
```

Or `build.bat` (release into `build\win\`; `build.bat test` runs ctest) with the environment
variable `W64DEVKIT` naming the folder w64devkit was unpacked to. The submodule must be there:
`git submodule update --init external/ndmonlib`.

What was run (Debug build, no sanitizers, in a build folder of its own):

| Step | Result |
|---|---|
| configure | works |
| the targets above | build; no `-Werror` stop in the debug build (the stop of the release build is below) |
| the six host unit programs, started with standard input from `NUL` | all pass: `host_unit` 160 checks, `host_unit_mon` 72, `host_unit_monlib` 37, `host_unit_monx` 32, `host_unit_xmsg` 195, `host_unit_screen` 76 |
| the chat server and client, built by `plancc` and linked | build and link |
| the pair by hand | joins `LOBBY` as `SYSTEM@D100`, `hello world`, `/who`, topic, `bye`, exit 0 (not the real script, not compared with the real stream) |
| `build.bat`, `build.bat debug` | both stop, in code that is not the host track's: see the section below |
| `e2e_chat_host`, `e2e_host` | `e2e_chat_host` says NOT RUN (77): it forks. `e2e_host` was not run on Windows |

What the Windows build needed that POSIX did not (found by building, not by reading):
`winsock2.h` before `windows.h` (`runtime/planc_term.c`, GCC warns and `-Werror` stops);
`libplanc` links `ws2_32` (`runtime/CMakeLists.txt`) because `planc_term.c` asks a socket with
`select`; and `xn_recv_some` must ask for the socket error before it changes the socket mode
(`runtime/ndlibxmsg/xmsg_net.c`: 48 of 191 checks of `host_unit_xmsg` failed until then).

## `build.bat`, the whole tree: stops, in two places that are not the host track's

Run 2026-10-12 with `W64DEVKIT` set. Both stops are in code of other workers, left as they are
and written into BUGS.md (H10, H11):

- `build.bat` (release, `-O2`): `src/be-nd500/emit.c` function `nd500_emit` - `error: argument
  'unit' might be clobbered by 'longjmp' or 'vfork' [-Werror=clobbered]`, and the same for `len`
  (line 1734). It shows only with optimisation; the debug build and the host targets do not meet it.
  This is the stop PLAN.md phase 5 todo 8 spoke of (`-Wformat-truncation` was the guess; it is
  `-Wclobbered`).
- `build.bat debug`: `src/ndlink/tests/e2e_nd500.c:66` - `format '%lu' expects argument of type
  'long unsigned int', but argument 4 has type 'long long unsigned int'`. On Windows `long` is 32
  bits, so a 64-bit value needs `%llu` or a cast.

The host targets of this document build and run without either (list above).

What is NOT written for Windows, and says so:

- The terminal: a pipe is asked with `PeekNamedPipe`, a file with its position, a console with
  `_kbhit` (`runtime/planc_term.c`); there is no raw mode for a console and no VT processing is
  switched on, so a real Windows console shows the escape sequences of the screen library as
  text unless it is Windows Terminal. Not tried on a console, only on pipes and files.
- `e2e_chat_host` (process control with `fork`): no Windows form.
- The sleep of `267B TimeOut` on Windows is a loop of 5 ms sleeps that watches the message
  socket and the keyboard; run on a pipe only.

## macOS

**Not built and not run: there is no macOS machine here.** What is known by reading:

- The code is C99 with the POSIX calls of `poll`, `termios`, `select`, `fork` (the test only).
  `runtime/ndlibxmsg/xmsg_net.c` uses `signal(SIGPIPE, SIG_IGN)` and `fcntl`; nothing Linux
  specific was knowingly used (no `epoll`, no `MSG_NOSIGNAL`).
- `external/ndmonlib` needs POSIX names with compiler extensions on (N6 of
  `docs/host/ndmonlib-review.md`); `runtime/CMakeLists.txt` switches them on.
- `__attribute__((unused))` and `__attribute__((constructor))` (`runtime/planc_monx.c`) are GCC
  and Clang; Apple's compiler is Clang.
- Endianness and `uint32_t` arithmetic: the runtime does not depend on the host order, and
  Apple Silicon is little endian; the big endian host of PLAN.md phase 5 todo 8 is still not
  tried.

The commands would be `cmake -S . -B build/mac -G Ninja && ninja -C build/mac && ctest
--test-dir build/mac`, with the Xcode command line tools, CMake and Ninja installed. Unverified.
