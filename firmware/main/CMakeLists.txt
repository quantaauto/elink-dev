idf_component_register(SRCS "main.c" "can.c" "car.c" "slcan.c" "ble.c" "vbat.c"
                       PRIV_REQUIRES esp_driver_twai esp_driver_gpio esp_driver_usb_serial_jtag
                                     esp_adc esp_timer bt nvs_flash esp_app_format)
target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Werror)
