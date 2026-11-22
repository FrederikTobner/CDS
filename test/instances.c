#include "fault_alloc.h"

/* All containers of the tests use the allocator that counts and can fail */
#define CDS_MALLOC(size)           cds_test_malloc(size)
#define CDS_CALLOC(count, size)    cds_test_calloc(count, size)
#define CDS_REALLOC(pointer, size) cds_test_realloc(pointer, size)
#define CDS_FREE(pointer)          cds_test_free(pointer)

#define CDS_DYNAMIC_ARRAY_IMPLEMENTATION
#define CDS_HASH_MAP_IMPLEMENTATION

#include <stdbool.h>

#include "instances.h"

int cds_test_drop_count = 0;

void string_drop(char ** string) {
    cds_test_free(*string);
    *string = NULL;
}

void count_drop(int * element) {
    (void)element;
    cds_test_drop_count++;
}

bool point_equal(point_t a, point_t b) {
    return a.x == b.x && a.y == b.y;
}

size_t point_hash(point_t point) {
    return (size_t)point.x * 31u + (size_t)point.y;
}

bool checked_update(int * value, int arg) {
    if (arg < 0) {
        return false;
    }
    *value = arg;
    return true;
}

bool replace_owned(char ** value, char * arg) {
    cds_test_free(*value);
    *value = arg;
    return true;
}

bool nested_put(u32_map_t * map, pair_t pair) {
    return u32_map_update(map, pair.key, pair.val) != CDS_STATUS_ERROR;
}
