cmake_minimum_required(VERSION 3.16)

project(CDS
    VERSION 0.1.0
    DESCRIPTION "Generic data structures for C99: dynamic array and hash map, generated from header templates"
    LANGUAGES C)

# The tests are only built if CDS is the top level project, not if it is included with FetchContent or add_subdirectory
if (CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(CDS_IS_TOP_LEVEL ON)
else ()
    set(CDS_IS_TOP_LEVEL OFF)
endif ()

option(CDS_BUILD_TESTS "Build the tests" ${CDS_IS_TOP_LEVEL})
option(CDS_ENABLE_SANITIZERS "Build the tests with the address (and leak) sanitizer and the undefined behavior sanitizer" OFF)
option(CDS_ENABLE_COVERAGE "Build the tests with coverage instrumentation (GCC and Clang)" OFF)
option(CDS_INSTALL "Generate the install rules" ${CDS_IS_TOP_LEVEL})

include(GNUInstallDirs)

# The library is header only: all it provides are the include directory and the language standard
add_library(cds INTERFACE)
add_library(cds::cds ALIAS cds)
target_include_directories(cds INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
target_compile_features(cds INTERFACE c_std_99)

if (CDS_BUILD_TESTS)
    # The tests are written in C++ (google test), the templates they test are compiled as C
    enable_language(CXX)
    enable_testing()
    add_subdirectory(test)
endif ()

if (CDS_INSTALL)
    include(CMakePackageConfigHelpers)

    install(DIRECTORY include/cds DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
    install(TARGETS cds EXPORT cdsTargets)
    install(EXPORT cdsTargets
        FILE cdsTargets.cmake
        NAMESPACE cds::
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/cds)

    configure_package_config_file(cmake/cdsConfig.cmake.in ${CMAKE_CURRENT_BINARY_DIR}/cdsConfig.cmake
        INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/cds)
    write_basic_package_version_file(${CMAKE_CURRENT_BINARY_DIR}/cdsConfigVersion.cmake
        VERSION ${PROJECT_VERSION}
        COMPATIBILITY SameMajorVersion
        ARCH_INDEPENDENT)
    install(FILES ${CMAKE_CURRENT_BINARY_DIR}/cdsConfig.cmake ${CMAKE_CURRENT_BINARY_DIR}/cdsConfigVersion.cmake
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/cds)
endif ()
