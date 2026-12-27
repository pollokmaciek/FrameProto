include(FetchContent)

FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.18.0
)

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(googletest)

add_executable(protocol_tests
    test_messages.cpp
    test_frame.cpp
)

target_link_libraries(protocol_tests
    PRIVATE
        mp::core
        GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(protocol_tests)