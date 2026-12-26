add_executable(app_pc
    main.cpp
)

target_link_libraries(app_pc PRIVATE mp::core)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()