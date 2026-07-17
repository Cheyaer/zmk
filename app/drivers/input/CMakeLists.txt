/* drivers/input/CMakeLists.txt */

zephyr_library()

zephyr_library_sources_ifdef(CONFIG_INPUT_MX8650
    input_mx8650.c
    mx8650_motion.c
    mx8650_bitbang.c
)

zephyr_library_include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}
)

