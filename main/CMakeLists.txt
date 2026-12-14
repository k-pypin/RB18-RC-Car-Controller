idf_component_register(SRCS "main.cpp" "radio.c"
    INCLUDE_DIRS "."
    PRIV_REQUIRES esp_driver_usb_serial_jtag esp_timer esp_wifi esp_phy esp_event heap freertos)
target_compile_options(${COMPONENT_LIB} PRIVATE $<$<COMPILE_LANGUAGE:CXX>:-std=gnu++20>)
target_link_options(${COMPONENT_LIB} INTERFACE "-T${CMAKE_CURRENT_LIST_DIR}/guard.ld")
if(RASTAR_CAPTURE_TIMING)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE RASTAR_CAPTURE_TIMING=1)
endif()
