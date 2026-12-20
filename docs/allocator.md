# Custom allocator

By default `malloc`, `calloc`, `realloc` and `free` are used. To replace them define the macros before the first CDS
header in the file that expands `FUNCTIONS` (the only place that allocates):

```c
#define CDS_MALLOC(size)  my_malloc(size)    /* required, together with CDS_FREE */
#define CDS_FREE(pointer) my_free(pointer)   /* required, CDS never passes NULL */
#define CDS_CALLOC(count, size) ...          /* optional, malloc + memset otherwise */
#define CDS_REALLOC(pointer, size) ...       /* optional, malloc + memcpy + free otherwise */
#include <cds/cds.h>
```

* Only `CDS_MALLOC` and `CDS_FREE` are required. `CDS_CALLOC` and `CDS_REALLOC` are optional, they only make things faster
* Defining only one of `CDS_MALLOC` / `CDS_FREE`, or `CDS_CALLOC` / `CDS_REALLOC` without both, is a compile error
* Defining none of them means libc
* `CDS_COPY` hands the key or value to the container as it is, so it must have been allocated with the same allocator
* The hooks in `cds/hooks.h` (`cds_cstr_clone`, `cds_cstr_drop`) use the same allocator
