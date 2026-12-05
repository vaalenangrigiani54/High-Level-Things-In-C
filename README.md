# (WIP) High-Level-Things-In-C

What if you want to use C for almost everything? :)

## What includes?

- Dynamic collections (like Python):
  - List (array and double-linked).
  - Tuple.
  - Map (implemented with a hash table).
  - Set (implemented with a hash table).
- String as abstract type.
- More I/O features:
  - Setting up things before main and tearing down after main.
  - Custom colors and styles (ANSI characters).
  - Custom "game engine". In other words it is a function that is executed in a loop until a specific return.

## Tests

```bash
make test       # Builds the library (build/libcfeatures.a) and runs every test in tests/
make valgrind   # Same tests under valgrind (memory errors and leaks)
make sanitize   # Same tests with AddressSanitizer + UBSan
make check      # All of the above
make clean
```

Every module has its own `tests/<module>_test.c`. Use `CHECK(condition)` to report and keep going, or `REQUIRE(condition)` to stop the current test (see `tests/test.h`).
