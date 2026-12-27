idf_component_register(
    SRCS "src/wifi.cpp"
    INCLUDE_DIRS "include"
    REQUIRES esp_wifi esp_netif esp_event log freertos
)

if(TARGET ${COMPONENT_LIB})
    target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_20)
    target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra)
endif()