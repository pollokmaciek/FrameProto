idf_component_register(
    SRCS "src/tcp_server.cpp"
    INCLUDE_DIRS "include"
    REQUIRES 
        freertos
        core
        log 
    PRIV_REQUIRES
        lwip
)

if(TARGET ${COMPONENT_LIB})
    target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_20)
    target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra)
endif()