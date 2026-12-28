idf_component_register(
    SRCS "src/app.cpp"
    INCLUDE_DIRS "include"
    REQUIRES 
        log 
        freertos
        wifi
        tcp_server
        core
)

if(TARGET ${COMPONENT_LIB})
    target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_20)
    target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra)
endif()