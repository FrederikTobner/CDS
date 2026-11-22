#define CDS_HASH_MAP_NAME          numbers
#define CDS_HASH_MAP_KEY           int
#define CDS_HASH_MAP_KEY_HASH(key) ((size_t)(key))
#define CDS_HASH_MAP_VAL           int
#include <cds/hash_map.h>
