idf_component_register(SRCS "phone.cpp" "network.c" "../../main/radio.c"
    INCLUDE_DIRS "." "../../main"
    EMBED_TXTFILES "index.html"
    PRIV_REQUIRES esp_timer esp_wifi esp_phy esp_event esp_http_server esp_netif lwip heap freertos)
target_compile_definitions(${COMPONENT_LIB} PRIVATE RASTAR_CAPTURE_TIMING=1)
target_compile_options(${COMPONENT_LIB} PRIVATE $<$<COMPILE_LANGUAGE:CXX>:-std=gnu++20>)
target_link_options(${COMPONENT_LIB} INTERFACE "-T${CMAKE_CURRENT_LIST_DIR}/../../main/guard.ld")
