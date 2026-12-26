# core/CMakeLists.txt

set(CORE_SOURCES
        src/ack_message.cpp
        src/cmd_message.cpp
        src/ctrl_message.cpp
        src/data_message.cpp
        src/frame_codec.cpp
        src/frame_parser.cpp
)

if(ESP_PLATFORM)

    idf_component_register(
        SRCS ${CORE_SOURCES}
        INCLUDE_DIRS "include"
    )

    if(TARGET ${COMPONENT_LIB})
        target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_20)
        target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra)
    endif()
else()

    add_library(frame_core STATIC ${CORE_SOURCES})

    add_library(mp::core ALIAS frame_core)

    target_include_directories(frame_core
        PUBLIC
            "${CMAKE_CURRENT_SOURCE_DIR}/include"
    )

    target_compile_features(frame_core PUBLIC cxx_std_20)

    target_compile_options(frame_core PRIVATE
        -Wall
        -Wextra
        -Wpedantic
        -Wswitch
        -fno-exceptions
        -fno-rtti
    )
endif()