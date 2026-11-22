/**
 * @file dynamic_array.h
 * @brief Dynamic array template
 *
 * This header has no include guard on purpose: it is a template that is included once per instantiation. Define the
 * parameters, include the header, and it generates a type and its functions. All parameters are undefined again at the
 * end of the header, so the next instantiation can start from scratch.
 *
 * Parameters:
 * - `CDS_DYNAMIC_ARRAY_NAME`            (required) Prefix of everything that is generated
 * - `CDS_DYNAMIC_ARRAY_ELEM`            (required) Type of the elements
 * - `CDS_DYNAMIC_ARRAY_ELEM_DROP(ptr)`  (optional) Releases what an element owns. Called for every element that is
 *                                       removed, cleared or dropped. Not called for elements that are moved out by pop
 * - `CDS_DYNAMIC_ARRAY_ELEM_EQ(a, b)`   (optional) Compares two elements (by value), enables `index_of` and `contains`
 * - `CDS_DYNAMIC_ARRAY_ELEM_CMP(a, b)`  (optional) Orders two elements (by value, negative, zero or positive like
 *                                       strcmp), enables `sort`
 * - `CDS_DYNAMIC_ARRAY_IMPLEMENTATION`  Define it before the include in exactly one .c file to emit the functions
 *                                       (without it only the type and the declarations are generated)
 *
 * @code
 * #define CDS_DYNAMIC_ARRAY_NAME address_list
 * #define CDS_DYNAMIC_ARRAY_ELEM uint16_t
 * #include <cds/dynamic_array.h>
 *
 * address_list_t list;
 * address_list_init(&list);
 * address_list_add(&list, 0x200);
 * for (address_list_iter_t it = address_list_iter(&list); address_list_next(&it);) {
 *     printf("%x\n", *it.ref);
 * }
 * address_list_drop(&list);
 * @endcode
 *
 * Conventions:
 * - A zero initialized array is a valid empty array, `init` does the same.
 * - An operation that runs out of memory (or overflows size_t) returns false and leaves the array unchanged.
 * - Invalid indices are not undefined behavior: `get` returns NULL, the other functions return false.
 * - Pointers into the array (`data`, `get`, iterators) are invalidated by every operation that adds or removes
 * elements.
 * - `NAME_init(t)` and `NAME_drop(t)` (+ `NAME_add`) are the container contract that other CDS templates rely on
 *   (e.g. to store an array as the value of a hash map). The struct itself belongs to the caller, `drop` releases what
 * it points to and leaves it empty.
 */

#include <cds/common.h>

#ifndef CDS_DYNAMIC_ARRAY_NAME
#error "CDS_DYNAMIC_ARRAY_NAME is not defined"
#endif
#ifndef CDS_DYNAMIC_ARRAY_ELEM
#error "CDS_DYNAMIC_ARRAY_ELEM is not defined"
#endif
#ifndef CDS_DYNAMIC_ARRAY_ELEM_DROP
#define CDS_DYNAMIC_ARRAY_ELEM_DROP(element) ((void)(element))
#endif
#ifndef CDS_DYNAMIC_ARRAY_INITIAL_CAPACITY
#define CDS_DYNAMIC_ARRAY_INITIAL_CAPACITY 4
#endif

#define CDS_DA_(suffix) CDS_CAT(CDS_DYNAMIC_ARRAY_NAME, suffix)

typedef struct {
    CDS_DYNAMIC_ARRAY_ELEM * data; ///< The elements, NULL as long as nothing was allocated
    size_t size;                   ///< Number of elements
    size_t capacity;               ///< Number of elements that fit into data
} CDS_DA_(_t);

/// Iterator, see CDS_DA_(_iter)
typedef struct {
    CDS_DYNAMIC_ARRAY_ELEM * cur;
    CDS_DYNAMIC_ARRAY_ELEM * end;
    CDS_DYNAMIC_ARRAY_ELEM * ref; ///< The current element, valid after next returned true. May be modified
} CDS_DA_(_iter_t);

/// Initializes an empty array, never allocates
void CDS_DA_(_init)(CDS_DA_(_t) * array);
/// Drops all elements, frees the storage and leaves the array empty (it can be used again)
void CDS_DA_(_drop)(CDS_DA_(_t) * array);
/// Drops all elements but keeps the storage
void CDS_DA_(_clear)(CDS_DA_(_t) * array);
/// Makes room for at least `capacity` elements, so that adding up to that many cannot fail (never shrinks)
bool CDS_DA_(_reserve)(CDS_DA_(_t) * array, size_t capacity);
/// Releases the unused storage. Returns false if that failed, the array is valid and unchanged then
bool CDS_DA_(_shrink_to_fit)(CDS_DA_(_t) * array);
/// Appends an element. Amortized constant time, the capacity doubles when it is exhausted
bool CDS_DA_(_add)(CDS_DA_(_t) * array, CDS_DYNAMIC_ARRAY_ELEM element);
/// Appends `count` elements that are copied from `elements`
bool CDS_DA_(_add_all)(CDS_DA_(_t) * array, CDS_DYNAMIC_ARRAY_ELEM const * elements, size_t count);
/// Inserts an element in front of `index` (index == size appends). Moves the elements behind it, so it is linear
bool CDS_DA_(_insert)(CDS_DA_(_t) * array, size_t index, CDS_DYNAMIC_ARRAY_ELEM element);
/// Removes the element at `index` (dropping it) and keeps the order of the others. Linear. False if index is invalid
bool CDS_DA_(_remove)(CDS_DA_(_t) * array, size_t index);
/// Removes the element at `index` (dropping it) by moving the last element into its place. Constant time, the order
/// is not kept. False if index is invalid
bool CDS_DA_(_swap_remove)(CDS_DA_(_t) * array, size_t index);
/// Removes the last element. It is moved into `out`, which then owns it. If out is NULL the element is dropped.
/// False if the array is empty
bool CDS_DA_(_pop)(CDS_DA_(_t) * array, CDS_DYNAMIC_ARRAY_ELEM * out);
#ifdef CDS_DYNAMIC_ARRAY_ELEM_EQ
/// Index of the first element that is equal to `element`, CDS_NOT_FOUND if there is none
size_t CDS_DA_(_index_of)(CDS_DA_(_t) const * array, CDS_DYNAMIC_ARRAY_ELEM element);
bool CDS_DA_(_contains)(CDS_DA_(_t) const * array, CDS_DYNAMIC_ARRAY_ELEM element);
#endif
#ifdef CDS_DYNAMIC_ARRAY_ELEM_CMP
/// Sorts the elements (qsort, not stable)
void CDS_DA_(_sort)(CDS_DA_(_t) * array);
#endif

static inline size_t CDS_DA_(_size)(CDS_DA_(_t) const * array) {
    return array->size;
}
static inline size_t CDS_DA_(_capacity)(CDS_DA_(_t) const * array) {
    return array->capacity;
}
static inline bool CDS_DA_(_empty)(CDS_DA_(_t) const * array) {
    return array->size == 0;
}
/// The element at `index`, NULL if there is none
static inline CDS_DYNAMIC_ARRAY_ELEM * CDS_DA_(_get)(CDS_DA_(_t) const * array, size_t index) {
    return index < array->size ? &array->data[index] : NULL;
}
/// The first element, NULL if the array is empty
static inline CDS_DYNAMIC_ARRAY_ELEM * CDS_DA_(_first)(CDS_DA_(_t) const * array) {
    return array->size ? &array->data[0] : NULL;
}
/// The last element, NULL if the array is empty
static inline CDS_DYNAMIC_ARRAY_ELEM * CDS_DA_(_last)(CDS_DA_(_t) const * array) {
    return array->size ? &array->data[array->size - 1] : NULL;
}
/// Starts an iteration in order:  for (T_iter_t it = T_iter(&a); T_next(&it);) { use it.ref }
static inline CDS_DA_(_iter_t) CDS_DA_(_iter)(CDS_DA_(_t) const * array) {
    CDS_DA_(_iter_t)
    it = {array->data, array->data ? array->data + array->size : NULL, NULL}; /* no arithmetic on NULL */
    return it;
}
static inline bool CDS_DA_(_next)(CDS_DA_(_iter_t) * it) {
    if (it->cur == it->end) {
        return false;
    }
    it->ref = it->cur++;
    return true;
}

#ifdef CDS_DYNAMIC_ARRAY_IMPLEMENTATION

void CDS_DA_(_init)(CDS_DA_(_t) * array) {
    array->data = NULL;
    array->size = 0;
    array->capacity = 0;
}

void CDS_DA_(_clear)(CDS_DA_(_t) * array) {
    for (size_t i = 0; i < array->size; i++) {
        CDS_DYNAMIC_ARRAY_ELEM_DROP(&array->data[i]);
    }
    array->size = 0;
}

void CDS_DA_(_drop)(CDS_DA_(_t) * array) {
    CDS_DA_(_clear)(array);
    CDS_FREE(array->data);
    CDS_DA_(_init)(array);
}

bool CDS_DA_(_reserve)(CDS_DA_(_t) * array, size_t capacity) {
    if (capacity <= array->capacity) {
        return true;
    }
    if (capacity > SIZE_MAX / sizeof(CDS_DYNAMIC_ARRAY_ELEM)) {
        return false;
    }
    CDS_DYNAMIC_ARRAY_ELEM * data =
        (CDS_DYNAMIC_ARRAY_ELEM *)CDS_REALLOC(array->data, capacity * sizeof(CDS_DYNAMIC_ARRAY_ELEM));
    if (!data) {
        return false;
    }
    array->data = data;
    array->capacity = capacity;
    return true;
}

/* Makes room for `additional` more elements, growing geometrically */
static bool CDS_DA_(_grow)(CDS_DA_(_t) * array, size_t additional) {
    if (additional > SIZE_MAX - array->size) {
        return false;
    }
    size_t needed = array->size + additional;
    if (needed <= array->capacity) {
        return true;
    }
    size_t capacity = array->capacity ? array->capacity : CDS_DYNAMIC_ARRAY_INITIAL_CAPACITY;
    while (capacity < needed) {
        if (capacity > SIZE_MAX / 2) {
            capacity = needed;
            break;
        }
        capacity *= 2;
    }
    return CDS_DA_(_reserve)(array, capacity);
}

bool CDS_DA_(_shrink_to_fit)(CDS_DA_(_t) * array) {
    if (array->size == array->capacity) {
        return true;
    }
    if (array->size == 0) {
        CDS_FREE(array->data);
        array->data = NULL;
        array->capacity = 0;
        return true;
    }
    CDS_DYNAMIC_ARRAY_ELEM * data =
        (CDS_DYNAMIC_ARRAY_ELEM *)CDS_REALLOC(array->data, array->size * sizeof(CDS_DYNAMIC_ARRAY_ELEM));
    if (!data) {
        return false;
    }
    array->data = data;
    array->capacity = array->size;
    return true;
}

bool CDS_DA_(_add)(CDS_DA_(_t) * array, CDS_DYNAMIC_ARRAY_ELEM element) {
    if (!CDS_DA_(_grow)(array, 1)) {
        return false;
    }
    array->data[array->size++] = element;
    return true;
}

bool CDS_DA_(_add_all)(CDS_DA_(_t) * array, CDS_DYNAMIC_ARRAY_ELEM const * elements, size_t count) {
    if (count == 0) {
        return true;
    }
    if (!CDS_DA_(_grow)(array, count)) {
        return false;
    }
    memcpy(array->data + array->size, elements, count * sizeof(CDS_DYNAMIC_ARRAY_ELEM));
    array->size += count;
    return true;
}

bool CDS_DA_(_insert)(CDS_DA_(_t) * array, size_t index, CDS_DYNAMIC_ARRAY_ELEM element) {
    if (index > array->size || !CDS_DA_(_grow)(array, 1)) {
        return false;
    }
    memmove(array->data + index + 1, array->data + index, (array->size - index) * sizeof(CDS_DYNAMIC_ARRAY_ELEM));
    array->data[index] = element;
    array->size++;
    return true;
}

bool CDS_DA_(_remove)(CDS_DA_(_t) * array, size_t index) {
    if (index >= array->size) {
        return false;
    }
    CDS_DYNAMIC_ARRAY_ELEM_DROP(&array->data[index]);
    memmove(array->data + index, array->data + index + 1, (array->size - index - 1) * sizeof(CDS_DYNAMIC_ARRAY_ELEM));
    array->size--;
    return true;
}

bool CDS_DA_(_swap_remove)(CDS_DA_(_t) * array, size_t index) {
    if (index >= array->size) {
        return false;
    }
    CDS_DYNAMIC_ARRAY_ELEM_DROP(&array->data[index]);
    array->size--;
    if (index != array->size) {
        array->data[index] = array->data[array->size];
    }
    return true;
}

bool CDS_DA_(_pop)(CDS_DA_(_t) * array, CDS_DYNAMIC_ARRAY_ELEM * out) {
    if (array->size == 0) {
        return false;
    }
    array->size--;
    if (out) {
        *out = array->data[array->size];
    } else {
        CDS_DYNAMIC_ARRAY_ELEM_DROP(&array->data[array->size]);
    }
    return true;
}

#ifdef CDS_DYNAMIC_ARRAY_ELEM_EQ
size_t CDS_DA_(_index_of)(CDS_DA_(_t) const * array, CDS_DYNAMIC_ARRAY_ELEM element) {
    for (size_t i = 0; i < array->size; i++) {
        if (CDS_DYNAMIC_ARRAY_ELEM_EQ(array->data[i], element)) {
            return i;
        }
    }
    return CDS_NOT_FOUND;
}

bool CDS_DA_(_contains)(CDS_DA_(_t) const * array, CDS_DYNAMIC_ARRAY_ELEM element) {
    return CDS_DA_(_index_of)(array, element) != CDS_NOT_FOUND;
}
#endif

#ifdef CDS_DYNAMIC_ARRAY_ELEM_CMP
static int CDS_DA_(_compare)(void const * a, void const * b) {
    return CDS_DYNAMIC_ARRAY_ELEM_CMP(*(CDS_DYNAMIC_ARRAY_ELEM const *)a, *(CDS_DYNAMIC_ARRAY_ELEM const *)b);
}

void CDS_DA_(_sort)(CDS_DA_(_t) * array) {
    if (array->size > 1) {
        qsort(array->data, array->size, sizeof(CDS_DYNAMIC_ARRAY_ELEM), CDS_DA_(_compare));
    }
}
#endif

#endif /* CDS_DYNAMIC_ARRAY_IMPLEMENTATION */

#undef CDS_DA_
#undef CDS_DYNAMIC_ARRAY_NAME
#undef CDS_DYNAMIC_ARRAY_ELEM
#undef CDS_DYNAMIC_ARRAY_ELEM_DROP
#undef CDS_DYNAMIC_ARRAY_ELEM_EQ
#undef CDS_DYNAMIC_ARRAY_ELEM_CMP
#undef CDS_DYNAMIC_ARRAY_INITIAL_CAPACITY
