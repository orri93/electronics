idf_component_register(SRCS "worldclock.c" "board.c" "rtc.c" "web.c" "clock_time.c" "serialdebug.c"
                       EMBED_TXTFILES "index.html"
                       PRIV_REQUIRES esp_driver_gpio esp_driver_i2c esp_driver_dac
                                     esp_driver_ledc esp_timer esp_wifi esp_event
                                     esp_netif esp_http_server lwip esp_rom nvs_flash)

# Generate version_info.h (version.txt, git revision, build time) on every build.
idf_build_get_property(project_dir PROJECT_DIR)
set(version_dir "${CMAKE_BINARY_DIR}/generated")
add_custom_target(worldclock_version
    COMMAND ${CMAKE_COMMAND}
            -DVERSION_FILE=${project_dir}/version.txt
            -DTEMPLATE=${CMAKE_CURRENT_LIST_DIR}/version_info.h.in
            -DOUTPUT=${version_dir}/version_info.h
            -DGIT_DIR=${project_dir}
            -P ${CMAKE_CURRENT_LIST_DIR}/version_info.cmake
    BYPRODUCTS ${version_dir}/version_info.h
    VERBATIM)
add_dependencies(${COMPONENT_LIB} worldclock_version)
target_include_directories(${COMPONENT_LIB} PRIVATE ${version_dir})
