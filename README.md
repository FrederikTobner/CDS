# CDS - C data structures

A small library of generic containers for C.
Currently provides a **dynamic array** and a **hash map**.
The containers are generated from macros, so they are type safe and have no overhead from `void *` or function pointers.
Everything is explicit: nothing is hashed, compared, copied or freed unless you name the function that does it.

* Header only library
* Type safe
* No hidden behavior: every hook is a required macro parameter, a forgotten one is a compile error and not a runtime error
* A zero initialised container (`= {0}`) is a valid empty container
* One `CDS_FOREACH` and one `CDS_DROP` that work on every container
* Support for custom allocators

## Table of contents

- [Requirements](#requirements)
- [Installation](#installation)
- [Quick start](#quick-start)
- [Documentation](#documentation)
- [Building and testing](#building-and-testing)
- [Changelog](#changelog)
- [License](#license)

## Requirements

The containers work with every C99 compiler. `CDS_FOREACH` needs `typeof`, which is part of C23 and available as extension
in older modes of the compilers:

| Compiler | Version                                                  |
|----------|----------------------------------------------------------|
| GCC      | 13 or newer                                              |
| Clang    | 18 or newer                                              |
| MSVC     | 19.39 (Visual Studio 2022 17.9) with `/std:clatest`      |

## Installation

CDS is header only. The easiest way to use it is CMake, which also generates `cds/cds.h` with the version:

```cmake
include(FetchContent)
FetchContent_Declare(cds GIT_REPOSITORY https://github.com/FrederikTobner/CDS.git GIT_TAG v0.1.0)
FetchContent_MakeAvailable(cds)

target_link_libraries(my_target PRIVATE cds::cds)
```

## Quick start

There are three macros per container.
The type and the prototypes go into a header, the functions are generated in exactly one `.c` file:

```c
/* address_table.h */
#include <cds/cds.h>

CDS_HASH_MAP_TYPE(address_table_t, char const *, uint16_t)
CDS_HASH_MAP_PROTOTYPES(address_table_t, char const *, uint16_t)
```

```c
/* address_table.c */
#include "address_table.h"

CDS_HASH_MAP_FUNCTIONS(address_table_t, char const *, uint16_t,
                       cds_cstr_hash, cds_cstr_eq, cds_cstr_clone, cds_cstr_drop, CDS_NO_DROP)
```

The hooks (hash, equality, how a key is stored and how keys and values are released) are part of the macro, so nothing can
be forgotten. [Ready-made hooks](docs/hooks.md#ready-made-hooks) exist for numbers, strings and plain structs.

```c
address_table_t labels = {0};                      /* no init function needed */

address_table_t_insert(&labels, "start", 0x200);   /* the map keeps its own copy of the key */
uint16_t * address = address_table_t_find(&labels, "start");

CDS_FOREACH(entry, &labels) {
    printf("%s: %#x\n", entry->key, entry->value);
}

CDS_DROP(&labels);                                 /* works with every container */
```

The dynamic array works the same way:

```c
CDS_DYNAMIC_ARRAY_STATIC(int_array_t, int, CDS_NO_DROP)  /* type and functions in one .c file, see the usage guide */

int_array_t numbers = {0};
if (!int_array_t_add(&numbers, 42)) { /* out of memory */ }
CDS_FOREACH(number, &numbers) {
    printf("%d\n", *number);
}
CDS_DROP(&numbers);
```

The name that is passed to the macros is used as it is: it is the name of the type and the prefix of the functions.

## Documentation

| Guide                                                | Content                                                                         |
|------------------------------------------------------|---------------------------------------------------------------------------------|
| [Usage](docs/usage.md)                               | Header and source files, containers that are private to a file, nesting, `CDS_FOREACH` |
| [Hooks](docs/hooks.md)                               | What every hook does, the ready-made hooks, writing your own                    |
| [API reference](docs/api.md)                         | Every function of the dynamic array and the hash map                            |
| [Custom allocator](docs/allocator.md)                | Replacing `malloc` and `free`                                                   |
| [Building and testing](docs/building-and-testing.md) | Presets, sanitizers, what the tests cover, compiler notes                       |

## Building and testing

```sh
cmake --preset debug          # or release, asan-debug, asan-release
cmake --build --preset debug
ctest --preset debug
```

More about the presets and the tests is in [Building and testing](docs/building-and-testing.md).

## Changelog

The changes of every version are listed in the [changelog](CHANGELOG.md).

## License

GPL-3.0, see [LICENSE](LICENSE).
