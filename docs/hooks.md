# Hooks

Hooks tell a container what it can't know about your types. Every hook is a required parameter of `FUNCTIONS` and
`STATIC`, so a hook that is forgotten is a compile error ("macro requires 8 arguments, but only 7 given"), not a bug that
shows up at runtime. Nothing is applied implicitly: a hook is used by naming it.

- [The hooks](#the-hooks)
- [Ready-made hooks](#ready-made-hooks)
- [Writing your own](#writing-your-own)
- [Pitfalls](#pitfalls)

## The hooks

The array has `ELEM_DROP`, the hash map has the other five.

| Hook                     | Signature                                | Purpose                                                                      |
|--------------------------|------------------------------------------|------------------------------------------------------------------------------|
| `HASH`                   | `size_t HASH(K const * key)`             | hash of a key. The map mixes the bits of every hash                          |
| `EQ`                     | `bool EQ(K const * a, K const * b)`      | equality of two keys                                                         |
| `KEY_CLONE`              | `bool KEY_CLONE(K const * src, K * dst)` | stores a key in the map, `false` if that fails. `CDS_COPY` keeps it as it is |
| `KEY_DROP`               | `void KEY_DROP(K * key)`                 | releases the key of a removed entry. `CDS_NO_DROP` does nothing              |
| `VAL_DROP` / `ELEM_DROP` | `void DROP(T * value)`                   | releases what a value / element owns. `CDS_NO_DROP` does nothing             |

## Ready-made hooks

They are in `cds/hooks.h`:

| Hook                             | For                                                                    |
|----------------------------------|------------------------------------------------------------------------|
| `CDS_HASH_VALUE`, `CDS_EQ_VALUE` | keys that are one number or pointer, compared by value                 |
| `CDS_HASH_BYTES`, `CDS_EQ_BYTES` | structs without padding, floats or pointers that point to the content  |
| `cds_cstr_hash/eq/clone/drop`    | `char const *` keys, the map owns a copy of the string                 |
| `cds_fnv1a(data, size)`          | 32 bit FNV-1a, to write your own hash                                  |
| `cds_unit_t`                       | the value of a set                                                     |
| `CDS_NO_DROP`                    | nothing to release                                                     |
| `CDS_COPY`                       | the key is stored as it is (a shallow copy)                            |

```c
/* numbers as keys */
CDS_HASH_MAP_STATIC(counter_t, uint32_t, int, CDS_HASH_VALUE, CDS_EQ_VALUE, CDS_COPY, CDS_NO_DROP, CDS_NO_DROP)

/* a struct as key: every byte of it is part of the key, so it must not have padding */
typedef struct { uint8_t x, y; } point_t;
CDS_HASH_MAP_STATIC(point_set_t, point_t, cds_unit_t, CDS_HASH_BYTES, CDS_EQ_BYTES, CDS_COPY, CDS_NO_DROP, CDS_NO_DROP)
```

## Writing your own

A hook that owns memory is a function with the signature from the table. This is a case insensitive string key:

```c
static size_t nocase_hash(char const * const * key) {
    size_t hash = 0;
    for (char const * c = *key; *c; c++) {
        hash = hash * 31 + (size_t)tolower((unsigned char)*c);
    }
    return hash;
}

static bool nocase_eq(char const * const * a, char const * const * b) {
    char const * x = *a;
    char const * y = *b;
    while (*x && tolower((unsigned char)*x) == tolower((unsigned char)*y)) {
        x++;
        y++;
    }
    return tolower((unsigned char)*x) == tolower((unsigned char)*y);
}

CDS_HASH_MAP_STATIC(nocase_t, char const *, int, nocase_hash, nocase_eq, cds_cstr_clone, cds_cstr_drop, CDS_NO_DROP)
```

`KEY_CLONE` and the drop hooks must match: whatever `KEY_CLONE` allocates, `KEY_DROP` releases.

## Pitfalls

* `CDS_NO_DROP` on a type that owns memory compiles and leaks. Run the tests of your project with the sanitizers, the
  leak sanitizer finds it.
* With GCC older than 14 a hook with the wrong type is only a warning. Add `-Werror=incompatible-pointer-types` to your
  target to make it an error.
* `CDS_COPY` hands the key to the container as it is, so what it owns must have been allocated with the allocator of CDS,
  see [Custom allocator](allocator.md).
