cmake_minimum_required(VERSION 3.20)
project(ShadowProtocol LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Find SFML 3 and SQLite3
find_package(SFML 3 REQUIRED COMPONENTS Graphics Window System Audio)
find_package(SQLite3 REQUIRED)
find_package(nlohmann_json 3.2.0 QUIET)

set(CORE_SOURCES
    src/pathfinding/Pathfinder.cpp
    src/world/World.cpp
    src/inventory/Inventory.cpp
    src/combat/BlackoutZone.cpp
    src/ai/AIController.cpp
    src/systems/SaveSystem.cpp
    src/systems/Leaderboard.cpp
)

add_library(shadow_core STATIC ${CORE_SOURCES})
target_include_directories(shadow_core PUBLIC include)
target_link_libraries(shadow_core PUBLIC SQLite3::SQLite3)
if(nlohmann_json_FOUND)
    target_link_libraries(shadow_core PUBLIC nlohmann_json::nlohmann_json)
    target_compile_definitions(shadow_core PUBLIC HAS_NLOHMANN_JSON=1)
endif()

set(APP_SOURCES
    src/main.cpp
    src/game/Game.cpp
)
if(WIN32)
    list(APPEND APP_SOURCES assets/app.rc)
endif()

add_executable(ShadowProtocol ${APP_SOURCES})
target_link_libraries(ShadowProtocol PRIVATE
    shadow_core
    SFML::Graphics
    SFML::Window
    SFML::System
    SFML::Audio
)

# Copy config and assets folders next to executable on build
add_custom_command(TARGET ShadowProtocol POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    ${CMAKE_SOURCE_DIR}/config $<TARGET_FILE_DIR:ShadowProtocol>/config
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:ShadowProtocol>/assets
)

# Automated unit tests (no window/audio required)
enable_testing()
add_executable(shadow_protocol_tests tests/test_core.cpp)
target_link_libraries(shadow_protocol_tests PRIVATE shadow_core)
add_test(NAME CoreUnitTests COMMAND shadow_protocol_tests)
