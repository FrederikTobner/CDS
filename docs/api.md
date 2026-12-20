# API reference

The functions are named `NAME_function`, where `NAME` is the name that was passed to the macros.

- [Dynamic array](#dynamic-array)
- [Hash map](#hash-map)
- [Generic](#generic)

## Dynamic array

The type has the members `data`, `size` and `capacity`. Every function that can run out of memory reports that and leaves
the array unchanged. The functions that take an index assert that it is valid.

| Function                              | Description                                                   |
|---------------------------------------|---------------------------------------------------------------|
| `bool NAME_add(a, value)`             | appends, `false` if out of memory                             |
| `bool NAME_insert(a, index, value)`   | inserts, moves the following elements                         |
| `void NAME_remove(a, index)`          | removes and keeps the order                                   |
| `void NAME_swap_remove(a, index)`     | removes by moving the last element into the gap, O(1)         |
| `void NAME_pop(a, T * out)`           | removes the last element, `out` may be `NULL`                 |
| `bool NAME_reserve(a, capacity)`      | makes room for `capacity` elements                            |
| `bool NAME_shrink_to_fit(a)`          | frees unused capacity                                         |
| `void NAME_clear(a)`                  | drops the elements, keeps the memory                          |
| `void NAME_drop(a)`                   | drops the elements and frees the memory                       |

## Hash map

The type has the members `data`, `size`, `capacity` and some more that are used internally. The entries have the type
`NAME_entry` with the members `key` and `value`. Every function that can run out of memory reports that and leaves the
map unchanged.

| Function                             | Description                                                                                       |
|--------------------------------------|---------------------------------------------------------------------------------------------------|
| `V * NAME_find(m, key)`              | the value or `NULL`                                                                               |
| `V * NAME_get_or_insert(m, key)`     | the value, a new one is zero initialised. `NULL` if out of memory                                 |
| `cds_status_t NAME_insert(m, key, value)` | `CDS_STATUS_INSERTED`, `CDS_STATUS_EXISTING` (nothing changed, the value is not consumed) or `CDS_STATUS_ERROR` (negative) |
| `bool NAME_remove(m, key)`           | `true` if the key was found                                                                       |
| `bool NAME_reserve(m, entries)`      | makes room for the entries without rehashing                                                      |
| `void NAME_clear(m)`                 | drops the entries, keeps the memory                                                               |
| `void NAME_drop(m)`                  | drops the entries and frees the memory                                                            |

`CDS_STATUS_ERROR` is the only negative status, so `if (NAME_insert(m, key, value) < 0)` checks for an error. Don't
test the status like a bool: `CDS_STATUS_EXISTING` is 0 and `CDS_STATUS_ERROR` is non-zero.

The map uses open addressing with linear probing, a power of two capacity (at least 8), a load factor of at most 3/4 and
tombstones for removed entries. The hash of every key is mixed (the finalizer of MurmurHash3), so even a weak hash
function spreads well. The memory is allocated when the first entry is added.

## Generic

* `CDS_FOREACH(it, container)`: iterates over any container
* `CDS_DROP(container)`: drops any container

See [Usage](usage.md#iterating-and-dropping).
