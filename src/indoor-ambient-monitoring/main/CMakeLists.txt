idf_component_register(
    SRCS
        "indoor-ambient-monitoring.c"
        "convert.c"
        "format.c"
        "sensor.c"
        "sensor_math.c"
        "serialdebug.c"
        "wifi.c"
        "reporting.c"
    INCLUDE_DIRS "."
    PRIV_REQUIRES esp_driver_gpio esp_driver_spi esp_event esp_hw_support esp_netif esp_timer
                  esp_wifi mqtt nvs_flash)

if(CONFIG_IAM_DISPLAY)
    target_sources(${COMPONENT_LIB} PRIVATE "display.c" "fonts.c")
endif()

idf_build_get_property(project_dir PROJECT_DIR)
set(version_dir "${CMAKE_BINARY_DIR}/generated")
add_custom_target(indoor_ambient_monitoring_version
    COMMAND ${CMAKE_COMMAND}
            -DVERSION_FILE=${project_dir}/version.txt
            -DTEMPLATE=${CMAKE_CURRENT_LIST_DIR}/version_info.h.in
            -DOUTPUT=${version_dir}/version_info.h
            -DGIT_DIR=${project_dir}
            -P ${CMAKE_CURRENT_LIST_DIR}/version_info.cmake
    BYPRODUCTS ${version_dir}/version_info.h
    VERBATIM)
add_dependencies(${COMPONENT_LIB} indoor_ambient_monitoring_version)
target_include_directories(${COMPONENT_LIB} PRIVATE ${version_dir})
