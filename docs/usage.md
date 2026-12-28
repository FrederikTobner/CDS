# Usage

- [Header and source file](#header-and-source-file)
- [Naming](#naming)
- [Containers that are private to one file](#containers-that-are-private-to-one-file)
- [Nesting](#nesting)
- [Iterating and dropping](#iterating-and-dropping)

## Header and source file

There are three macros per container:

| Macro                                                           | Goes into          | Generates                                |
|-----------------------------------------------------------------|--------------------|------------------------------------------|
| `CDS_DYNAMIC_ARRAY_TYPE` / `CDS_HASH_MAP_TYPE`                  | a header           | the types                                |
| `CDS_DYNAMIC_ARRAY_PROTOTYPES` / `CDS_HASH_MAP_PROTOTYPES`      | the same header    | the declarations of the functions        |
| `CDS_DYNAMIC_ARRAY_FUNCTIONS` / `CDS_HASH_MAP_FUNCTIONS`        | exactly one `.c`   | the functions, and with them all hooks   |

```c
/* address_table.h */
#include <cds/cds.h>

CDS_HASH_MAP_TYPE(address_table_t, char const *, uint16_t)
CDS_HASH_MAP_PROTOTYPES(address_table_t, char const *, uint16_t)
```

```c
/* address_table.c */
#include "address_table.h"

//                     name             key           value     hash          equal       key clone      key drop       value drop
CDS_HASH_MAP_FUNCTIONS(address_table_t, char const *, uint16_t, cds_cstr_hash, cds_cstr_eq, cds_cstr_clone, cds_cstr_drop, CDS_NO_DROP)
```

Every file that includes the header can use the container. The functions are only generated once, so the hooks are
compiled once as well.

## Naming

The name that is passed to the macros is used as it is, nothing is added to it:

* it is the name of the type: `address_table_t`
* it is the prefix of the functions: `address_table_t_find`, `address_table_t_insert`, ...
* the type of an entry of a hash map is `NAME_entry`: `address_table_t_entry`

A name without the suffix (`address_table`) gives `address_table_find`.

## Containers that are private to one file

A container that is only used in one `.c` file needs no header. `CDS_DYNAMIC_ARRAY_STATIC` and `CDS_HASH_MAP_STATIC`
generate the type and `static` functions in one place:

```c
CDS_DYNAMIC_ARRAY_STATIC(word_array_t, char const *, cds_cstr_drop)
CDS_HASH_MAP_STATIC(word_count_t, char const *, int, cds_cstr_hash, cds_cstr_eq, cds_cstr_clone, cds_cstr_drop, CDS_NO_DROP)
```

Functions that are not used don't cause a warning. The cost is that every file that does this gets its own copy of the
code, and the types of two files are not compatible with each other.

## Nesting

The drop function of the inner container is the drop hook of the outer one, nothing else is needed. The values of a hash
map start zero initialised, which is a valid empty container:

```c
CDS_DYNAMIC_ARRAY_STATIC(ints_t, int, CDS_NO_DROP)
CDS_HASH_MAP_STATIC(groups_t, char const *, ints_t,
                    cds_cstr_hash, cds_cstr_eq, cds_cstr_clone, cds_cstr_drop, ints_t_drop)

groups_t groups = {0};
ints_t * list = groups_t_get_or_insert(&groups, "evens");
if (list) ints_t_add(list, 2);
CDS_DROP(&groups);                      /* drops the keys and every list */
```

A hash map can also be used as a set: use `cds_unit_t` as the value type.

## Iterating and dropping

* `CDS_FOREACH(it, container)`: `it` is a pointer to the element of an array, or to the entry (with `key` and `value`) of a
  hash map. `break` works.
* `CDS_DROP(container)`: releases everything a container owns. The container is empty afterwards and can be used again.

Both work with every container, because every container starts with the same small header, which the generated functions
fill in. A container that never allocated is empty, iterating it does nothing and dropping it is fine.

Both are macros that evaluate `container` more than once, so pass a plain pointer (`&labels`, `map`) and no expression
with side effects (`next_map()`, `maps++`).

Adding or inserting elements while iterating is not allowed, it can move the elements. `CDS_FOREACH` needs `typeof`, see the
[requirements](../README.md#requirements).
