idf_component_register(SRCS "choose.c" INCLUDE_DIRS "../.." REQUIRES bootloader_support esp_rom soc)
target_compile_definitions(${COMPONENT_LIB} PRIVATE HANDOFF_ADDRESS=${HANDOFF_ADDRESS})
target_link_libraries(${COMPONENT_LIB} INTERFACE "-Wl,--wrap=bootloader_utility_get_selected_boot_partition" "-u __wrap_bootloader_utility_get_selected_boot_partition")
