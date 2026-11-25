# Copyright (C) 2026 by Frederik Tobner
#
# This file is part of CDS.
#
# Permission to use, copy, modify, and distribute this software and its
# documentation under the terms of the GNU General Public License is
# hereby granted.
# No representations are made about the suitability of this software for
# any purpose.
# It is provided "as is" without express or implied warranty.
# See the <https://www.gnu.org/licenses/gpl-3.0.html/>GNU General Public
# License for more details.

# Containers that are used wrongly have to fail to compile, with a message that says what is wrong. Each case is a source
# file that must not compile, the test passes if the build fails with the expected message.
function(cds_compile_fail name message)
    add_library(compile_fail_${name} OBJECT EXCLUDE_FROM_ALL ${name}.c)
    target_link_libraries(compile_fail_${name} PRIVATE cds::cds)
    if (MSVC)
        target_compile_options(compile_fail_${name} PRIVATE /W4 /WX)
    else ()
        # Passing a pointer of the wrong type is an error with every compiler, not only with the newest ones
        target_compile_options(compile_fail_${name} PRIVATE -Wall -Wextra -Werror=incompatible-pointer-types)
    endif ()
    add_test(NAME compile_fail.${name}
        COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target compile_fail_${name} --config $<CONFIG>)
    # The builds of the cases must not run at the same time, they share the build directory
    set_tests_properties(compile_fail.${name} PROPERTIES PASS_REGULAR_EXPRESSION "${message}" RUN_SERIAL TRUE)
endfunction()

# Our own messages, the same with every compiler
cds_compile_fail(allocator_malloc_without_free "CDS_MALLOC and CDS_FREE have to be defined together")
cds_compile_fail(allocator_free_without_malloc "CDS_MALLOC and CDS_FREE have to be defined together")
cds_compile_fail(allocator_calloc_without_malloc "can only be defined together with CDS_MALLOC and CDS_FREE")
cds_compile_fail(allocator_realloc_without_malloc "can only be defined together with CDS_MALLOC and CDS_FREE")

# A hook that is left out: the macro gets too few arguments
set(cds_too_few_arguments "requires [0-9]+ arguments|too few arguments|not enough arguments")
cds_compile_fail(dynamic_array_missing_drop_hook "${cds_too_few_arguments}")
cds_compile_fail(hash_map_missing_value_drop "${cds_too_few_arguments}")
cds_compile_fail(hash_map_missing_equality "${cds_too_few_arguments}")

# The wording of the type errors depends on the compiler
if (NOT MSVC)
    cds_compile_fail(hash_map_hash_of_wrong_type "incompatible pointer type|incompatible pointer types")
    cds_compile_fail(hash_map_value_hooks_on_struct_key "aggregate|scalar|arithmetic or pointer")
    cds_compile_fail(dynamic_array_add_wrong_type "incompatible")
endif ()
