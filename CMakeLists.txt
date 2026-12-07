cmake_minimum_required(VERSION 3.23)

project(arch-lightning LANGUAGES CXX)

find_package(hidapi REQUIRED)
find_package(nlohmann_json REQUIRED)

add_executable(arch-lightning)

target_include_directories(arch-lightning
        PRIVATE
        src
)

target_sources(arch-lightning
        PRIVATE
        src/main.cpp
        src/transport/hid_context.cpp
        src/transport/hid_device.cpp
        src/devices/registry.cpp
        src/devices/steelseries_apex_9_tkl.cpp
        src/devices/razer_deathadder_v2.cpp
        src/config/config.cpp
)

target_link_libraries(arch-lightning
        PRIVATE
        hidapi::hidraw
        nlohmann_json::nlohmann_json
)

target_compile_features(arch-lightning
        PRIVATE
        cxx_std_20
)

target_compile_options(arch-lightning
        PRIVATE
        -Wall -Wextra -Wpedantic
)

set_target_properties(arch-lightning
        PROPERTIES
        CXX_EXTENSIONS OFF
)

set(UDEV_RULES_DIR "/etc/udev/rules.d" CACHE PATH "Directory to install udev rules")

install(TARGETS arch-lightning RUNTIME DESTINATION bin)
install(FILES udev/70-arch-lightning.rules DESTINATION "${UDEV_RULES_DIR}")
install(CODE [[
    if("$ENV{DESTDIR}" STREQUAL "")
        execute_process(COMMAND udevadm control --reload-rules)
        execute_process(COMMAND udevadm trigger --subsystem-match=hidraw)
    endif()
]])