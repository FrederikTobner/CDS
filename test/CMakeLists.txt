# The templates are C, the tests are C++ (google test). The instantiations are compiled as C (instances.c) and
# the tests call them through their declarations, which is also what a C++ consumer of the library would do.

include(FetchContent)
FetchContent_Declare(
  googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG v1.18.0
)
# For Windows: Prevent overriding the parent project's compiler/linker settings
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
# google test is a build dependency of the tests, it must not end up in the installation of the library
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_library(cds_test_instances STATIC instances.c fault_alloc.c)
target_link_libraries(cds_test_instances PUBLIC cds::cds)
target_include_directories(cds_test_instances PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
# The templates have to be strict C99
set_target_properties(cds_test_instances PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)

add_executable(cds_tests dynamic_array.cpp hash_map.cpp hash.cpp)
target_link_libraries(cds_tests PRIVATE cds_test_instances GTest::gtest_main)
target_compile_features(cds_tests PRIVATE cxx_std_17)

if (MSVC)
    target_compile_options(cds_test_instances PRIVATE /W4 /WX)
    target_compile_options(cds_tests PRIVATE /W4 /WX)
else ()
    target_compile_options(cds_test_instances PRIVATE -Wall -Wextra -Wpedantic -Werror -Wconversion -Wshadow)
    target_compile_options(cds_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif ()

if (CDS_ENABLE_SANITIZERS)
    if (CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        set(CDS_SANITIZER_FLAGS -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer)
        foreach (target cds_test_instances cds_tests)
            target_compile_options(${target} PRIVATE ${CDS_SANITIZER_FLAGS})
            target_link_options(${target} PRIVATE ${CDS_SANITIZER_FLAGS})
        endforeach ()
    else ()
        message(FATAL_ERROR "CDS_ENABLE_SANITIZERS needs GCC or Clang")
    endif ()
endif ()

if (CDS_ENABLE_COVERAGE)
    if (CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        # Optimizations would distort the line coverage of the templates
        target_compile_options(cds_test_instances PRIVATE --coverage -O0 -g)
        target_link_options(cds_test_instances PUBLIC --coverage)
    else ()
        message(FATAL_ERROR "CDS_ENABLE_COVERAGE needs GCC or Clang")
    endif ()
endif ()

include(GoogleTest)
gtest_discover_tests(cds_tests)

add_subdirectory(compile_fail)
