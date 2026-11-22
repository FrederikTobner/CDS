# CDS - C data structures

Generic, type safe data structures for C99: a **dynamic array** and a **hash map**. CDS is header only. Every data
structure is a *template*: you define a few macros, include the header, and it generates the type and its functions for
exactly your types. There is no `void *`, no runtime type information and no code you don't use.

```c
#define CDS_DYNAMIC_ARRAY_NAME address_list
#define CDS_DYNAMIC_ARRAY_ELEM uint16_t
#include <cds/dynamic_array.h>

address_list_t list;
address_list_init(&list);
address_list_add(&list, 0x200);
address_list_add(&list, 0x202);
for (address_list_iter_t it = address_list_iter(&list); address_list_next(&it);) {
    printf("%x\n", *it.ref);
}
address_list_drop(&list);
```

- **Type safe**: the functions take and return your types, the compiler checks every call
- **Ownership is explicit**: containers own their elements, keys and values and release them with hooks you provide, so
  containers can be nested (an array of arrays, a map of arrays, a map of maps) without leaks
- **Failure is part of the API**: running out of memory never corrupts a container, the operation reports it and leaves
  everything as it was
- **Flexible**: custom key types, hash functions, destructors, update operations and allocators
- **Well tested**: every operation is tested with every allocation failing once, under the address, leak and undefined
  behavior sanitizers, and the line coverage of the templates is above 98 %

## Contents

- [Using the templates](#using-the-templates)
- [Dynamic array](#dynamic-array)
- [Hash map](#hash-map)
- [Conventions](#conventions)
- [Custom allocator](#custom-allocator)
- [Adding CDS to your project](#adding-cds-to-your-project)
- [Building and testing](#building-and-testing)
- [License](#license)

## Using the templates

A template header has no include guard on purpose. You include it once per instantiation, and every parameter is
undefined again at the end of the header, so the next instantiation starts from scratch:

```c
#define CDS_DYNAMIC_ARRAY_NAME int_array   // the prefix of everything that is generated
#define CDS_DYNAMIC_ARRAY_ELEM int         // the element type
#include <cds/dynamic_array.h>             // generates int_array_t, int_array_add(), int_array_drop(), ...

#define CDS_DYNAMIC_ARRAY_NAME point_array
#define CDS_DYNAMIC_ARRAY_ELEM point_t
#include <cds/dynamic_array.h>
```

The include generates the type and the **declarations**. The function bodies are generated only in the translation
unit that defines `CDS_DYNAMIC_ARRAY_IMPLEMENTATION` (or `CDS_HASH_MAP_IMPLEMENTATION`) before the include. This is
the usual layout: a header that instantiates the templates, and one .c file that includes the same header with the
implementation macro defined.

```c
// containers.h
#define CDS_DYNAMIC_ARRAY_NAME address_list
#define CDS_DYNAMIC_ARRAY_ELEM uint16_t
#include <cds/dynamic_array.h>

// containers.c
#define CDS_DYNAMIC_ARRAY_IMPLEMENTATION
#include "containers.h"
```

Because the generated names are plain C functions, the declarations can be included from C++ (inside `extern "C"`),
which is how the tests of this library work.

## Dynamic array

```c
#include <cds/dynamic_array.h>
```

| Parameter | |
|---|---|
| `CDS_DYNAMIC_ARRAY_NAME` | **Required.** Prefix of everything generated: the type is `NAME_t`, the functions are `NAME_*` |
| `CDS_DYNAMIC_ARRAY_ELEM` | **Required.** The element type |
| `CDS_DYNAMIC_ARRAY_ELEM_DROP(ptr)` | Releases what an element owns. Called for every element that is removed, cleared or dropped, never for an element that is moved out with `pop` |
| `CDS_DYNAMIC_ARRAY_ELEM_EQ(a, b)` | Compares two elements (by value). Enables `index_of` and `contains` |
| `CDS_DYNAMIC_ARRAY_ELEM_CMP(a, b)` | Orders two elements (by value, negative / zero / positive like `strcmp`). Enables `sort` |
| `CDS_DYNAMIC_ARRAY_INITIAL_CAPACITY` | Capacity of the first allocation, default 4 |
| `CDS_DYNAMIC_ARRAY_IMPLEMENTATION` | Emits the function bodies (in exactly one .c file) |

The type is a plain struct with public fields: `data` (the elements), `size` and `capacity`.

| Function | |
|---|---|
| `init(a)` | Initializes an empty array, never allocates. A zero initialized array is valid too |
| `drop(a)` | Drops all elements, frees the storage, leaves the array empty and reusable |
| `clear(a)` | Drops all elements, keeps the storage |
| `reserve(a, capacity)` | Makes room for at least `capacity` elements, so that adding that many can't fail |
| `shrink_to_fit(a)` | Releases unused storage |
| `add(a, element)` | Appends. Amortized constant time |
| `add_all(a, elements, count)` | Appends `count` elements that are copied from `elements` |
| `insert(a, index, element)` | Inserts in front of `index` (`index == size` appends) |
| `remove(a, index)` | Removes (and drops) the element, keeps the order |
| `swap_remove(a, index)` | Removes (and drops) the element by moving the last one into its place. Constant time |
| `pop(a, out)` | Removes the last element and moves it into `out`. With `out == NULL` it is dropped |
| `get(a, index)`, `first(a)`, `last(a)` | Pointer to an element, `NULL` if there is none |
| `size(a)`, `capacity(a)`, `empty(a)` | |
| `index_of(a, element)`, `contains(a, element)` | Need `ELEM_EQ`. `index_of` returns `CDS_NOT_FOUND` if there is none |
| `sort(a)` | Needs `ELEM_CMP`. Uses `qsort`, so it is not stable |
| `iter(a)`, `next(&it)` | Iteration in order, the current element is `*it.ref` and may be modified |

Everything that can run out of memory returns `bool` (`false` = failed, the array is unchanged). Invalid indices are
not undefined behavior: `get` returns `NULL`, the other functions return `false`.

An array of strings that owns them:

```c
static void string_free(char ** string) { free(*string); }

#define CDS_DYNAMIC_ARRAY_NAME string_array
#define CDS_DYNAMIC_ARRAY_ELEM char *
#define CDS_DYNAMIC_ARRAY_ELEM_DROP(element) string_free(element)
#include <cds/dynamic_array.h>
```

## Hash map

```c
#include <cds/hash_map.h>
```

Open addressing with linear probing and tombstones, a power of two capacity and a maximum load factor of 3/4. The
map mixes the bits of every hash, so a simple hash function is fine. The map **owns** its keys and values.

| Parameter | |
|---|---|
| `CDS_HASH_MAP_NAME` | **Required.** Prefix of everything generated: the type is `NAME_t`, the functions are `NAME_*` |
| `CDS_HASH_MAP_VAL` | **Required.** The value type |
| `CDS_HASH_MAP_KEY_CSTR` | Key shorthand: NUL terminated strings (`char const *`). The map keeps its own copy of the string |
| `CDS_HASH_MAP_KEY_U32`, `CDS_HASH_MAP_KEY_U64` | Key shorthands: `uint32_t` and `uint64_t` |
| `CDS_HASH_MAP_KEY` | Type of the keys, if there is no shorthand for them. Needs `CDS_HASH_MAP_KEY_HASH(key)` (a `size_t`) and `CDS_HASH_MAP_KEY_EQ(a, b)` |
| `CDS_HASH_MAP_KEY_CLONE(src, dst_ptr)` | Copies a key into the map, returns `false` if that failed. Default: copy the value |
| `CDS_HASH_MAP_KEY_DROP(key_ptr)` | Releases a key of the map. Default: nothing |
| `CDS_HASH_MAP_VAL_INIT(val_ptr)` | Initializes the value of a new entry that is created by `update`. Default: all bytes zero |
| `CDS_HASH_MAP_VAL_DROP(val_ptr)` | Releases a value that is removed, cleared or dropped. Default: nothing |
| `CDS_HASH_MAP_ARG` | Type of the argument of `update`. Default: the value type |
| `CDS_HASH_MAP_UPDATE(val_ptr, arg)` | Changes a value, returns `false` if that failed. Default: assignment. Has to be defined if `VAL_DROP` is, because assigning would leak the old value |
| `CDS_HASH_MAP_INITIAL_CAPACITY` | Slots of the first allocation (power of two, at least 4), default 8 |
| `CDS_HASH_MAP_IMPLEMENTATION` | Emits the function bodies (in exactly one .c file) |

| Function | |
|---|---|
| `init(m)` | Initializes an empty map, never allocates. A zero initialized map is valid too |
| `drop(m)` | Drops all entries, frees the storage, leaves the map empty and reusable |
| `clear(m)` | Drops all entries, keeps the storage |
| `reserve(m, count)` | Makes room for `count` entries: inserting them can't fail and doesn't move the values |
| `insert(m, key, value)` | Adds an entry if the key is new, the value is moved into the map |
| `update(m, key, arg)` | Applies `CDS_HASH_MAP_UPDATE` to the value of the key (creating the entry first if needed) |
| `get(m, key)` | Pointer to the value, `NULL` if there is none |
| `contains(m, key)` | |
| `remove(m, key)` | Removes the entry and drops its key and value, `false` if there was none |
| `size(m)`, `capacity(m)`, `empty(m)` | |
| `iter(m)`, `next(&it)` | Iteration in unspecified order, the current entry is `*it.key` and `*it.val` (the value may be modified) |

`insert` and `update` return a `cds_status_t`:

| | |
|---|---|
| `CDS_STATUS_INSERTED` | A new entry was created (for `insert` the value now belongs to the map) |
| `CDS_STATUS_EXISTING` | The key was already there. `insert` changed nothing (the caller still owns the value), `update` applied the update |
| `CDS_STATUS_ERROR` | Out of memory or the update failed. The map is unchanged: a new entry is rolled back |

### Examples

Label addresses of an assembler, with string keys:

```c
#define CDS_HASH_MAP_NAME label_map
#define CDS_HASH_MAP_KEY_CSTR
#define CDS_HASH_MAP_VAL uint16_t
#include <cds/hash_map.h>

label_map_t labels;
label_map_init(&labels);
if (label_map_insert(&labels, "loop", 0x204) == CDS_STATUS_EXISTING) {
    /* defined twice */
}
uint16_t * address = label_map_get(&labels, "loop");
label_map_drop(&labels);
```

A map of arrays. The update operation of the map is the `add` of the array, so adding a value to the array of a key is
one call, and the entry is created on demand:

```c
#define CDS_HASH_MAP_NAME reference_map
#define CDS_HASH_MAP_KEY_CSTR
#define CDS_HASH_MAP_VAL address_list_t
#define CDS_HASH_MAP_VAL_INIT address_list_init
#define CDS_HASH_MAP_VAL_DROP address_list_drop
#define CDS_HASH_MAP_ARG uint16_t
#define CDS_HASH_MAP_UPDATE address_list_add
#include <cds/hash_map.h>

reference_map_t references;
reference_map_init(&references);
reference_map_update(&references, "end", 0x202); // creates the array of "end"
reference_map_update(&references, "end", 0x210); // appends to it
reference_map_drop(&references);                 // drops the arrays too
```

The same recipe stores a map in a map, or any other container that has `init` and `drop` functions and an operation
that adds something to it.

A custom key type:

```c
typedef struct { int x, y; } point_t;
static size_t point_hash(point_t p) { return (size_t)p.x * 31u + (size_t)p.y; }

#define CDS_HASH_MAP_NAME point_map
#define CDS_HASH_MAP_KEY point_t
#define CDS_HASH_MAP_KEY_HASH(key) point_hash(key)
#define CDS_HASH_MAP_KEY_EQ(a, b) ((a).x == (b).x && (a).y == (b).y)
#define CDS_HASH_MAP_VAL int
#include <cds/hash_map.h>
```

`<cds/hash.h>` has the building blocks for hash functions: `cds_hash_bytes`, `cds_hash_cstr`, `cds_hash_u32`,
`cds_hash_u64` and `cds_hash_mix`.

## Conventions

- **Container contract.** Every container `NAME` has `NAME_init(&c)` and `NAME_drop(&c)`. The struct belongs to the
  caller, `drop` releases what it points to and leaves it empty (and valid, so dropping twice is fine). A zero
  initialized struct is a valid empty container. This is what lets containers be elements or values of each other.
- **Ownership.** A container owns what it stores. Elements that are removed, cleared or dropped are released with the
  drop hook of the template. What is moved out of a container (`pop`) belongs to the caller.
- **Failure.** Operations that allocate report failure (`false` or `CDS_STATUS_ERROR`) and leave the container as it
  was. Size computations are checked for overflow.
- **Invalidation.** Pointers into a container (`data`, `get`, iterators) are invalidated by every operation that adds
  or removes elements. A container must not be modified while it is iterated.
- **Preconditions.** Passing `NULL` as the container is not supported. Everything else that is invalid (an index out of
  range, a missing key) is reported by the return value.
- **Misuse of a template** (a missing parameter, a key without hash function, `VAL_DROP` without `UPDATE`) is a
  compile error with a message that says what is missing.

## Custom allocator

All templates allocate through four macros. To use your own allocator define all of them, before the first CDS header
is included (so every template of the translation unit uses the same allocator):

```c
#define CDS_MALLOC(size) my_malloc(size)
#define CDS_CALLOC(count, size) my_calloc(count, size)
#define CDS_REALLOC(pointer, size) my_realloc(pointer, size)
#define CDS_FREE(pointer) my_free(pointer)
#define CDS_DYNAMIC_ARRAY_IMPLEMENTATION
#include "containers.h"
```

The default is `malloc`, `calloc`, `realloc` and `free`. The tests use this to count allocations and to make
allocations fail.

## Adding CDS to your project

CDS needs a C99 compiler (the CI builds and tests it with GCC, Clang and MSVC) and CMake 3.16 or newer if you want to use the CMake target.

With `FetchContent` (pin a release tag):

```cmake
include(FetchContent)
FetchContent_Declare(cds
    GIT_REPOSITORY https://github.com/FrederikTobner/CDS.git
    GIT_TAG v0.1.0)
FetchContent_MakeAvailable(cds)

target_link_libraries(my_target PRIVATE cds::cds)
```

While you work on CDS and a project at the same time, point FetchContent to a checkout of CDS instead of downloading
it: `cmake -DFETCHCONTENT_SOURCE_DIR_CDS=/path/to/CDS ...`. The tests of CDS are only built if CDS is the top level
project, so using it as a dependency doesn't pull in google test.

With an installation (`cmake --install build --prefix <prefix>`):

```cmake
find_package(cds 0.1 REQUIRED)
target_link_libraries(my_target PRIVATE cds::cds)
```

Or copy `include/cds` into your project, there is nothing to compile.

## Building and testing

The tests are written with google test (fetched during configuration), the templates themselves are compiled as strict
C99 (`-std=c99 -Wall -Wextra -Wpedantic -Werror`). CMake 3.21 or newer is needed for the presets.

```sh
cmake --preset release      # or: debug, asan-debug, asan-release, coverage
cmake --build --preset release
ctest --preset release
```

| Preset | |
|---|---|
| `debug`, `release` | Plain builds |
| `asan-debug`, `asan-release` | With the address sanitizer (which includes the leak sanitizer on Linux) and the undefined behavior sanitizer. GCC and Clang only. `ctest` runs every test on its own, so a leak is attributed to the test that causes it |
| `coverage` | With coverage instrumentation (GCC and Clang) |

What is tested:

- every function with typical, boundary and invalid arguments, for several instantiations (integers, strings, structs,
  owning elements, containers as elements and values, a hash function that collides for every key, a weak hash function)
- every function that can fail, with **every one of its allocations failing once** (`ForEveryAllocationFailure` in
  `test/fixture.h`), checking that the container is unchanged and nothing leaks. The allocator of the tests counts the
  live allocations, so every test also checks that it doesn't leak
- a randomized comparison of the hash map with `std::map`
- templates that are used wrongly have to fail to compile with the right message (`test/compile_fail`)

To see the coverage locally configure with the `coverage` preset, run the tests, and use
[gcovr](https://gcovr.com): `gcovr --root . --filter include/cds/ --html-details coverage.html`. The templates are
instantiated several times, gcovr merges the instantiations, so a line counts as covered if any of them executed it.

## License

CDS is licensed under the [GNU General Public License v3.0](LICENSE).
