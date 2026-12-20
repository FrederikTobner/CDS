# Building and testing

- [Presets](#presets)
- [What is tested](#what-is-tested)
- [Compiler notes](#compiler-notes)

## Presets

CMake 3.21 or newer is needed for the presets.

```sh
cmake --preset debug          # or release, asan-debug, asan-release
cmake --build --preset debug
ctest --preset debug
```

| Preset                       | Description                                                                                               |
|------------------------------|-----------------------------------------------------------------------------------------------------------|
| `debug`, `release`           | Plain builds                                                                                              |
| `asan-debug`, `asan-release` | With the address sanitizer (which includes the leak sanitizer on Linux) and the undefined behavior sanitizer. GCC and Clang only. `ctest` runs every test on its own, so a leak is attributed to the test that causes it |

The tests are only built if CDS is the top level project, so using it with `FetchContent` doesn't pull in google test.

## What is tested

The tests are written with google test. They cover:

* every function, for several containers (integers, strings, structs, owning elements, containers as elements and values,
  a hash function that collides for every key)
* every function that can fail, with **every one of its allocations failing once**: the container must be unchanged and
  nothing may leak. The allocator of the tests counts the live allocations, so every test checks that as well
* all allocator configurations (everything defined, only `CDS_MALLOC` and `CDS_FREE`, libc)
* nesting and the containers that are private to one file
* randomized comparisons with `std::map` and `std::vector`
* misuse that has to fail to compile with the right message (`test/compile_fail`)
* the headers as strict C99 (`-std=c99 -Wpedantic -Werror`)

Code coverage is not measured: the code lives in macros, so line coverage does not say anything useful.

## Compiler notes

* `CDS_FOREACH` needs `typeof`: GCC 13, Clang 18, or MSVC 19.39 (Visual Studio 2022 17.9) with `/std:clatest`, which the CMake
  target sets. Everything else works with C99.
* With GCC older than 14 a hook with the wrong type is only a warning. Add `-Werror=incompatible-pointer-types` to your
  target to make it an error.
* The CI builds with GCC (with and without the sanitizers) and Clang on Linux, Clang on macOS and MSVC on Windows.
