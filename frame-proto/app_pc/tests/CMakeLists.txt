include(FetchContent)

FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.18.0
)

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(googletest)

add_executable(test_messages
    test_messages.cpp
)

target_link_libraries(test_messages
    PRIVATE
        mp::core 
        GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(test_messages)