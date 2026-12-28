idf_component_register(
    SRCS "main.cpp"
    INCLUDE_DIRS "."
    REQUIRES 
        wifi
        tcp_server 
        core
        app
        nvs_flash
)

if(TARGET ${COMPONENT_LIB})
    target_compile_features(${COMPONENT_LIB} PRIVATE cxx_std_20)
endif()