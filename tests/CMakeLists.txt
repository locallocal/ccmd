add_executable(
    ccmd-test
    test_ccmd_bool.cc
    test_ccmd_common.cc
    test_ccmd_float.cc
    test_ccmd_help.cc
    test_ccmd_int.cc
    test_ccmd_string.cc
    test_ccmd_types.cc
)
target_link_libraries(ccmd-test PRIVATE ccmd::ccmd GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(ccmd-test)

if(CCMD_BUILD_MODULE)
    add_executable(ccmd-module-test test_ccmd_module.cc)
    target_link_libraries(ccmd-module-test PRIVATE ccmd::module GTest::gtest_main)
    gtest_discover_tests(ccmd-module-test TEST_PREFIX module.)
endif()
