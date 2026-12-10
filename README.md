# (WIP) High-Level-Things-In-C

What if you want to use C for almost everything? :)

## What includes?

- Dynamic collections (like Python):
  - List (array and double-linked).
  - Bit array (1 bit per element instead of 8).
  - Tuple.
  - HashMap.
  - HashSet.
- String as abstract type.
- More I/O features:
  - Setting up things before main and tearing down after main.
  - Custom colors and styles (ANSI characters).
  - Custom "game engine". In other words it is a function that is executed in a loop until a specific return.

## Docker workspace

```bash
./dock build    # Builds the image (Ubuntu 24.04 + gcc, gdb, valgrind)
./dock start    # Opens a shell in /home/<host user> (the user/ folder)
./dock rebuild  # Recreates the container after changing docker/
./dock remove   # Removes the container (user/ is kept)
./dock test     # Runs 'make check' inside a temporary container
```

`include/` and `src/` are mounted read-only in `/usr/local/include` and `/usr/local/src`, so `#include <collections/hashSet.h>` works everywhere. Inside the container:

```bash
gcc2 main.c -o main             # Compiles main.c with the whole library and the strict flags (debug)
gcc2 --release main.c -o main   # Optimized: LTO + unused functions removed + stripped
valgrind2 ./main                # Runs it under valgrind
```

## Tests

```bash
make test       # Builds the library (build/libcfeatures.a) and runs every test in tests/
make valgrind   # Same tests under valgrind (memory errors and leaks)
make sanitize   # Same tests with AddressSanitizer + UBSan
make check      # All of the above
make clean
```

Every module has its own `tests/<module>_test.c`. Use `CHECK(condition)` to report and keep going, or `REQUIRE(condition)` to stop the current test (see `tests/test.h`).
