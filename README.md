# CDS - C data structures

A small library of generic containers for C.
Currently provides a **dynamic array** and a **hash map**. 
The containers are generated from macros, so they are type safe and have no overhead from `void *` or function pointers. 
Everything is explicit: nothing is hashed, compared, copied or freed unless you name the function that does it.

* Header only library
* Type safe
* No hidden behavior: every hook is a required macro parameter, a forgotten one is a compile error and not a runtime error
* A zero initialised container (`= {0}`) is a valid empty container
* One `foreach` and one `cds_drop` that work on every container
* Support for custom allocators

## Requirements

|                          | Needed for               | Version                                                                    |
|--------------------------|--------------------------|----------------------------------------------------------------------------|
| C99                      | the containers           | any compiler                                                               |
| `typeof` (C23 or GNU)    | `foreach` and `cds_drop` | GCC 13, Clang 18, MSVC 19.39 (Visual Studio 2022 17.9) with `/std:clatest` |

Apart from `foreach` everything works with C99. MSVC is supported with its newest C mode (`/std:clatest`, which the CMake
target sets), the MSVC build is checked by the CI.

## Usage

Like the generators in CHIP-8 there are three macros per container. 
The type and the prototypes go into a header, the functions are generated in exactly one `.c` file.

```c
/* address_table.h */
#include <cds/cds.h>

CDS_HASH_MAP_TYPE(address_table_t, char const *, uint16_t)
CDS_HASH_MAP_PROTOTYPES(address_table_t, char const *, uint16_t)
```

```c
/* address_table.c */
#include "address_table.h"

//                     name           key           value     hash          equal       key clone      key drop       value drop
CDS_HASH_MAP_FUNCTIONS(address_table_t, char const *, uint16_t, cds_cstr_hash, cds_cstr_eq, cds_cstr_clone, cds_cstr_drop, CDS_NO_DROP)
```

```c
address_table_t labels = {0};

address_table_t_insert(&labels, "start", 0x200);          /* the map keeps its own copy of the key */
uint16_t * address = address_table_t_find(&labels, "start");

foreach (entry, &labels) {
    printf("%s: %#x\n", entry->key, entry->value);
}

cds_drop(&labels);
```

The name that is passed in is used as it is: it is the name of the type and the prefix of the functions, nothing is
added to it (`address_table_t` gives `address_table_t_find`, a name without the suffix gives `address_table_find`). The
type of an entry is `NAME_entry`.

The dynamic array works the same way:

```c
CDS_DYNAMIC_ARRAY_TYPE(int_array_t, int)
CDS_DYNAMIC_ARRAY_PROTOTYPES(int_array_t, int)
CDS_DYNAMIC_ARRAY_FUNCTIONS(int_array_t, int, CDS_NO_DROP)   /* in one .c file */

int_array_t numbers = {0};
if (!int_array_t_add(&numbers, 42)) { /* out of memory */ }
foreach (number, &numbers) {
    printf("%d\n", *number);
}
cds_drop(&numbers);
```

### Containers that are private to one file

A container that is only used in one `.c` file needs no header: `CDS_DYNAMIC_ARRAY_STATIC(NAME, T, ELEM_DROP)` and
`CDS_HASH_MAP_STATIC(NAME, K, V, ...)` generate the type and `static` functions in one place. The cost is that every file
that does this gets its own copy of the code, and the types of two files are not compatible with each other.

### Nesting

The drop hook of the inner container is the drop hook of the outer one, nothing else is needed. New map values start
zero initialised, which is a valid empty container:

```c
CDS_DYNAMIC_ARRAY_STATIC(ints_t, int, CDS_NO_DROP)
CDS_HASH_MAP_STATIC(groups_t, char const *, ints_t, cds_cstr_hash, cds_cstr_eq, cds_cstr_clone, cds_cstr_drop, ints_t_drop)

groups_t groups = {0};
ints_t * list = groups_t_get_or_insert(&groups, "evens");
if (list) ints_t_add(list, 2);
cds_drop(&groups);                      /* drops the keys and every list */
```

## Hooks

Every hook is a parameter of `FUNCTIONS` / `STATIC`. The array has `ELEM_DROP`, the map has the other five.

| Hook                          | Signature                                  | Purpose                                                                      |
|-------------------------------|--------------------------------------------|------------------------------------------------------------------------------|
| `HASH`                        | `size_t HASH(K const * key)`               | hash of a key. The map mixes the bits of every hash                          |
| `EQ`                          | `bool EQ(K const * a, K const * b)`        | equality of two keys                                                         |
| `KEY_CLONE`                   | `bool KEY_CLONE(K const * src, K * dst)`   | stores a key in the map, `false` if that fails. `CDS_COPY` keeps it as it is |
| `KEY_DROP`                    | `void KEY_DROP(K * key)`                   | releases the key of a removed entry. `CDS_NO_DROP` does nothing              |
| `VAL_DROP` / `ELEM_DROP`      | `void DROP(T * value)`                     | releases what a value / element owns. `CDS_NO_DROP` does nothing             |

Ready-made hooks are in `cds/hooks.h`, and they are used by naming them:

| Hook                               | For                                                                     |
|------------------------------------|-------------------------------------------------------------------------|
| `CDS_HASH_VALUE`, `CDS_EQ_VALUE`   | keys that are one number or pointer, compared by value                  |
| `CDS_HASH_BYTES`, `CDS_EQ_BYTES`   | structs without padding, floats or pointers that point to the content   |
| `cds_cstr_hash/eq/clone/drop`      | `char const *` keys, the map owns a copy of the string                  |
| `cds_fnv1a(data, size)`            | 32 bit FNV-1a, to write your own hash                                   |
| `cds_unit`                         | the value of a set (`CDS_HASH_MAP_*(set, K, cds_unit, ...)`)            |

`CDS_NO_DROP` on a type that owns memory compiles and leaks. Run the tests of your project with the sanitizers.

## API

### Dynamic array `NAME { data, size, capacity }`

| Function                              | Description                                                         |
|---------------------------------------|---------------------------------------------------------------------|
| `bool NAME_add(a, value)`             | appends, `false` if out of memory                                   |
| `bool NAME_insert(a, index, value)`   | inserts, moves the following elements                               |
| `void NAME_remove(a, index)`          | removes and keeps the order                                         |
| `void NAME_swap_remove(a, index)`     | removes by moving the last element into the gap, O(1)               |
| `void NAME_pop(a, T * out)`           | removes the last element, `out` may be `NULL`                       |
| `bool NAME_reserve(a, capacity)`      | makes room for `capacity` elements                                  |
| `bool NAME_shrink_to_fit(a)`          | frees unused capacity                                               |
| `void NAME_clear(a)`                  | drops the elements, keeps the memory                                |
| `void NAME_drop(a)`                   | drops the elements and frees the memory                             |

### Hash map `NAME { data, size, capacity, ... }`, entries `NAME_entry { key, value }`

| Function                                   | Description                                                                                |
|--------------------------------------------|--------------------------------------------------------------------------------------------|
| `V * NAME_find(m, key)`                    | the value or `NULL`                                                                        |
| `V * NAME_get_or_insert(m, key)`           | the value, a new one is zero initialised. `NULL` if out of memory                          |
| `cds_status_t NAME_insert(m, key, value)`  | `CDS_INSERTED`, `CDS_EXISTING` (nothing changed, the value is not consumed) or `CDS_ERROR` |
| `bool NAME_remove(m, key)`                 | `true` if the key was found                                                                |
| `bool NAME_reserve(m, entries)`            | makes room for the entries without rehashing                                               |
| `void NAME_clear(m)`                       | drops the entries, keeps the memory                                                        |
| `void NAME_drop(m)`                        | drops the entries and frees the memory                                                     |

The map uses open addressing with linear probing, a power of two capacity and tombstones. Inserting into a map or an array
while iterating it with `foreach` is not allowed, it can move the elements.

### Generic

* `foreach (it, container)`: `it` is a pointer to the element (array) or the entry (map, with `key` and `value`)
* `cds_drop(container)`: drops any container

Both work because every container starts with the same small header, which the generated functions fill in.

## Allocator

By default `malloc`, `calloc`, `realloc` and `free` are used. To replace them define the macros before the first CDS
header in the file that expands `FUNCTIONS` (the only place that allocates):

```c
#define CDS_MALLOC(size)  my_malloc(size)    /* required, together with CDS_FREE */
#define CDS_FREE(pointer) my_free(pointer)   /* required, CDS never passes NULL */
#define CDS_CALLOC(count, size) ...          /* optional, malloc + memset otherwise */
#define CDS_REALLOC(pointer, size) ...       /* optional, malloc + memcpy + free otherwise */
#include <cds/cds.h>
```

* Defining only one of `CDS_MALLOC` / `CDS_FREE`, or `CDS_CALLOC` / `CDS_REALLOC` without both, is a compile error
* Defining none of them means libc
* `CDS_COPY` hands the key or value to the container as it is, so it must have been allocated with the same allocator

## Building and testing

```
cmake --preset debug          # or release, asan-debug, asan-release
cmake --build --preset debug
ctest --preset debug
```

As a dependency:

```cmake
include(FetchContent)
FetchContent_Declare(cds GIT_REPOSITORY https://github.com/FrederikTobner/CDS.git GIT_TAG v0.1.0)
FetchContent_MakeAvailable(cds)
target_link_libraries(my_target PRIVATE cds::cds)
```

For GCC older than 14 add `-Werror=incompatible-pointer-types` to your target, otherwise a hook with the wrong type is
only a warning.

The tests are written with google test. They cover every function, all allocator configurations, every allocation failing
in turn (with a counting allocator that checks for leaks), nesting, the static variant, randomized comparisons with
`std::map` and `std::vector`, and the cases that must not compile. Code coverage is not measured: the code lives in macros,
so line coverage does not say anything useful.

## License

GPL-3.0, see [LICENSE](LICENSE).
