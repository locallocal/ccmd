# The policy range enables C++20 module scanning (CMP0155) on CMake >= 3.28.
cmake_minimum_required(VERSION 3.16...3.28)

project(
    ccmd
    VERSION 0.0.1
    DESCRIPTION "A header-only command-line parser for C++11 and later"
    LANGUAGES CXX
)

include(CMakePackageConfigHelpers)
include(GNUInstallDirs)

if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    set(CCMD_TOP_LEVEL ON)
else()
    set(CCMD_TOP_LEVEL OFF)
endif()

option(CCMD_BUILD_EXAMPLES "Build the ccmd example application" ${CCMD_TOP_LEVEL})
option(CCMD_BUILD_TESTS "Build the ccmd test suite" OFF)
option(CCMD_FETCH_TEST_DEPS "Download GoogleTest when it is not installed" ON)
option(CCMD_BUILD_MODULE "Build the C++20 module ccmd::module (CMake >= 3.28, Ninja or Visual Studio)" OFF)
option(CCMD_ENABLE_COVERAGE "Enable GCC/Clang coverage instrumentation" OFF)

# cflag (>= v0.0.2) is header-only and ships its own CMake project, which
# defines the cflag::cflag interface target. Its example and tests are
# disabled automatically because it is not the top-level project here.
add_subdirectory(third/cflag)

add_library(ccmd INTERFACE)
add_library(ccmd::ccmd ALIAS ccmd)
target_compile_features(ccmd INTERFACE cxx_std_11)
target_include_directories(
    ccmd
    INTERFACE
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)
target_link_libraries(ccmd INTERFACE cflag::cflag)

if(CCMD_BUILD_MODULE)
    if(CMAKE_VERSION VERSION_LESS 3.28)
        message(FATAL_ERROR "CCMD_BUILD_MODULE requires CMake 3.28 or newer (found ${CMAKE_VERSION})")
    endif()
    if(NOT CMAKE_GENERATOR MATCHES "Ninja|Visual Studio")
        message(FATAL_ERROR
            "CCMD_BUILD_MODULE requires the Ninja or Visual Studio generator (found ${CMAKE_GENERATOR})")
    endif()

    # `import ccmd;` is compiled from modules/ccmd.cppm, which wraps the header.
    # Consumers need C++20; the plain ccmd::ccmd target keeps its C++11 floor.
    add_library(ccmd_module STATIC)
    add_library(ccmd::module ALIAS ccmd_module)
    set_target_properties(ccmd_module PROPERTIES EXPORT_NAME module OUTPUT_NAME ccmd_module)
    target_sources(
        ccmd_module
        PUBLIC
            FILE_SET CXX_MODULES
            BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}/modules
            FILES modules/ccmd.cppm
    )
    target_compile_features(ccmd_module PUBLIC cxx_std_20)
    target_link_libraries(ccmd_module PUBLIC ccmd)
endif()

if(CCMD_ENABLE_COVERAGE)
    if(NOT CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        message(FATAL_ERROR "CCMD_ENABLE_COVERAGE requires GCC or Clang")
    endif()
    target_compile_options(ccmd INTERFACE $<BUILD_INTERFACE:--coverage> $<BUILD_INTERFACE:-O0>
        $<BUILD_INTERFACE:-g>)
    target_link_options(ccmd INTERFACE $<BUILD_INTERFACE:--coverage>)
endif()

if(CCMD_BUILD_EXAMPLES)
    add_executable(ccmd-example example/example.cc)
    target_link_libraries(ccmd-example PRIVATE ccmd::ccmd)
    if(CCMD_BUILD_MODULE)
        add_executable(ccmd-module-example example/example_module.cc)
        target_link_libraries(ccmd-module-example PRIVATE ccmd::module)
    endif()
endif()

if(CCMD_BUILD_TESTS)
    enable_testing()
    find_package(GTest QUIET)
    if(NOT GTest_FOUND)
        if(NOT CCMD_FETCH_TEST_DEPS)
            message(FATAL_ERROR
                "GoogleTest was not found. Install it or configure with CCMD_FETCH_TEST_DEPS=ON.")
        endif()
        include(FetchContent)
        FetchContent_Declare(
            googletest
            URL https://github.com/google/googletest/archive/refs/tags/release-1.12.1.tar.gz
            URL_HASH SHA256=81964fe578e9bd7c94dfdb09c8e4d6e6759e19967e397dbea48d1c10e45d0df2
            DOWNLOAD_EXTRACT_TIMESTAMP TRUE
        )
        set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
        set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
        set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
        FetchContent_MakeAvailable(googletest)
    endif()
    add_subdirectory(tests)
endif()

# Both targets are header-only, so the export only carries include paths and
# the C++11 requirement. cflag is exported as ccmd::cflag alongside ccmd::ccmd.
# With CCMD_BUILD_MODULE, ccmd::module is exported too: its interface unit is
# installed and recompiled by the consumer, which must use CMake >= 3.28.
install(
    TARGETS ccmd cflag
    EXPORT ccmdTargets
    INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)
if(CCMD_BUILD_MODULE)
    install(
        TARGETS ccmd_module
        EXPORT ccmdTargets
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
        FILE_SET CXX_MODULES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/ccmd/modules
    )
    set(CCMD_EXPORT_MODULE_ARGS CXX_MODULES_DIRECTORY cxx-modules)
endif()
install(
    FILES
        include/ccmd.h
        third/cflag/include/cflag.h
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)
install(
    EXPORT ccmdTargets
    FILE ccmdTargets.cmake
    NAMESPACE ccmd::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/ccmd
    ${CCMD_EXPORT_MODULE_ARGS}
)

configure_package_config_file(
    cmake/ccmdConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/ccmdConfig.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/ccmd
)
write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/ccmdConfigVersion.cmake
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)
install(
    FILES
        ${CMAKE_CURRENT_BINARY_DIR}/ccmdConfig.cmake
        ${CMAKE_CURRENT_BINARY_DIR}/ccmdConfigVersion.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/ccmd
)
