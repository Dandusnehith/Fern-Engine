# Fernhollow - Cozy Woodland Exploration Game
# CMake 3.25+ required for modern features

cmake_minimum_required(VERSION 3.25)

# Allow CMake < 3.5 compatibility for third-party dependencies (glad, etc.)
# This must be set before the first project() call
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

project(Fernhollow
    VERSION 0.1.0
    LANGUAGES CXX C
    DESCRIPTION "Cozy woodland exploration and life-simulation adventure"
    HOMEPAGE_URL "https://github.com/DS_DEX_DEV/Fernhollow"
)

# =============================================================================
# CMake Policies and Settings
# =============================================================================
# Additional policies for modern CMake
if(POLICY CMP0157)
    cmake_policy(SET CMP0157 NEW)
endif()
if(POLICY CMP0156)
    cmake_policy(SET CMP0156 NEW)
endif()
if(POLICY CMP0148)
    cmake_policy(SET CMP0148 NEW)
endif()
if(POLICY CMP0149)
    cmake_policy(SET CMP0149 NEW)
endif()
if(POLICY CMP0150)
    cmake_policy(SET CMP0150 NEW)
endif()
if(POLICY CMP0151)
    cmake_policy(SET CMP0151 NEW)
endif()
if(POLICY CMP0152)
    cmake_policy(SET CMP0152 NEW)
endif()
if(POLICY CMP0153)
    cmake_policy(SET CMP0153 NEW)
endif()
if(POLICY CMP0154)
    cmake_policy(SET CMP0154 NEW)
endif()
if(POLICY CMP0155)
    cmake_policy(SET CMP0155 NEW)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# MSVC warnings
if(MSVC)
    add_compile_options(
        /W4
        /permissive-
        /external:W3
        /external:anglebrackets
        /EHsc
    )
    # Disable specific warnings that are errors in newer MSVC headers
    add_compile_options(/wd4392)  # intrinsic function argument count mismatch in MSVC headers
    # Enable GLM experimental extensions
    add_compile_definitions(GLM_ENABLE_EXPERIMENTAL)
else()
    add_compile_options(
        -Wall -Wextra -Wpedantic -Werror
        -Wno-unused-parameter
        -Wno-missing-field-initializers
    )
    add_compile_definitions(GLM_ENABLE_EXPERIMENTAL)
endif()

# Debug/Release configurations
set(CMAKE_BUILD_TYPE "RelWithDebInfo" CACHE STRING "Build type" FORCE)
set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS "Debug" "Release" "RelWithDebInfo" "MinSizeRel")

# Output directories
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# =============================================================================
# Platform Detection
# =============================================================================
if(WIN32)
    add_definitions(-D_FERNHOLLOW_WINDOWS=1)
    add_definitions(-D_CRT_SECURE_NO_WARNINGS)
    add_definitions(-DNOMINMAX)
    add_definitions(-DWIN32_LEAN_AND_MEAN)
elseif(APPLE)
    add_definitions(-D_FERNHOLLOW_MACOS=1)
elseif(UNIX)
    add_definitions(-D_FERNHOLLOW_LINUX=1)
endif()

# =============================================================================
# FetchContent for Third-Party Dependencies
# =============================================================================
include(FetchContent)

# ---- SDL3 ----
FetchContent_Declare(
    SDL3
    GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
    GIT_TAG release-3.2.6
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(SDL3)

# ---- GLAD (OpenGL Loader) ----
# Official GLAD generator via FetchContent - generates OpenGL 3.3 Core loader
FetchContent_Declare(
    glad
    GIT_REPOSITORY https://github.com/Dav1dde/glad.git
    GIT_TAG v0.1.36
    GIT_SHALLOW TRUE
)
# Configure GLAD for OpenGL 3.3 Core
set(GLAD_API_NAME "gl")
set(GLAD_API_VERSION "3.3")
set(GLAD_PROFILE "core")
set(GLAD_GENERATOR "c")
set(GLAD_SPEC "gl")
set(GLAD_LOADER ON)
set(GLAD_INSTALL OFF)
set(GLAD_NO_LOADER OFF)
set(GLAD_ALL_EXTENSIONS OFF)
FetchContent_MakeAvailable(glad)

# ---- GLM (Math) ----
FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG 1.0.1
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(glm)

# ---- nlohmann/json ----
FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.11.3
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(nlohmann_json)

# ---- stb_image (single header) ----
FetchContent_Declare(
    stb
    GIT_REPOSITORY https://github.com/nothings/stb.git
    GIT_TAG master
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(stb)

# ---- cgltf (glTF loader) ----
FetchContent_Declare(
    cgltf
    GIT_REPOSITORY https://github.com/jkuhlmann/cgltf.git
    GIT_TAG v1.13
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(cgltf)

# ---- miniaudio (single file) ----
FetchContent_Declare(
    miniaudio
    GIT_REPOSITORY https://github.com/mackron/miniaudio.git
    GIT_TAG master
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(miniaudio)

# Disable /WX for miniaudio (has shadow variable warning in single-header)
if(TARGET miniaudio AND MSVC)
    target_compile_options(miniaudio PRIVATE /W3 /WX-)
elseif(TARGET miniaudio)
    target_compile_options(miniaudio PRIVATE -Wno-error=shadow)
endif()

# =============================================================================
# Engine Library
# =============================================================================
add_library(fern_engine STATIC
    engine/src/core/log.cpp
    engine/src/core/config.cpp
    engine/src/core/timing.cpp
    engine/src/platform/window.cpp
    engine/src/platform/input.cpp
    engine/src/render/renderer.cpp
    engine/src/render/shader.cpp
    engine/src/render/mesh.cpp
    engine/src/render/texture.cpp
    engine/src/render/sprite.cpp
    engine/src/render/camera.cpp
    engine/src/render/material.cpp
    engine/src/audio/audio.cpp
    engine/src/assets/resource_manager.cpp
    engine/src/assets/model_loader.cpp
    engine/src/scene/entity.cpp
    engine/src/scene/transform.cpp
    engine/src/scene/scene.cpp
    engine/src/scene/collision.cpp
    engine/src/ui/ui.cpp
)

target_include_directories(fern_engine
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/engine/include>
        $<INSTALL_INTERFACE:include>
        ${cgltf_SOURCE_DIR}
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/engine/src
        ${stb_SOURCE_DIR}
        ${miniaudio_SOURCE_DIR}
        ${cgltf_SOURCE_DIR}/include
        ${cgltf_BINARY_DIR}/include
)

target_link_libraries(fern_engine PUBLIC
    SDL3::SDL3
    glad
    glm::glm
    nlohmann_json::nlohmann_json
    cgltf
)

# Platform-specific libraries
if(WIN32)
    target_link_libraries(fern_engine PUBLIC
        opengl32
        user32
        gdi32
        shell32
        ole32
        oleaut32
        uuid
        advapi32
    )
elseif(APPLE)
    find_library(COCOA Cocoa)
    find_library(IOKIT IOKit)
    find_library(COREVIDEO CoreVideo)
    target_link_libraries(fern_engine PUBLIC ${COCOA} ${IOKIT} ${COREVIDEO} "-framework OpenGL")
elseif(UNIX)
    target_link_libraries(fern_engine PUBLIC
        GL
        dl
        pthread
        m
    )
endif()

# Compile definitions for engine
target_compile_definitions(fern_engine PRIVATE
    FERN_ENGINE_BUILD
    GLAD_GLAPI_EXPORT
)

# =============================================================================
# Game Library
# =============================================================================
add_library(fern_game STATIC
    game/src/player/player.cpp
    game/src/player/player_controller.cpp
    game/src/world/world.cpp
    game/src/world/region.cpp
    game/src/world/time_weather.cpp
    game/src/items/item.cpp
    game/src/items/item_database.cpp
    game/src/inventory/inventory.cpp
    game/src/crafting/recipe.cpp
    game/src/crafting/crafting.cpp
    game/src/gardening/garden.cpp
    game/src/gardening/plant.cpp
    game/src/npc/npc.cpp
    game/src/npc/npc_manager.cpp
    game/src/dialogue/dialogue.cpp
    game/src/quests/quest.cpp
    game/src/quests/quest_manager.cpp
    game/src/save/save_system.cpp
    game/src/ui/game_ui.cpp
)

target_include_directories(fern_game
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/game/include>
        $<INSTALL_INTERFACE:include>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/game/src
        ${cgltf_BINARY_DIR}/include
)

target_link_libraries(fern_game PUBLIC fern_engine)

# =============================================================================
# Main Executable
# =============================================================================
add_executable(Fernhollow
    game/src/main.cpp
)

target_link_libraries(Fernhollow PRIVATE fern_game)

# Copy assets/shaders to build directory
add_custom_command(TARGET Fernhollow POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:Fernhollow>/content
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/content
        $<TARGET_FILE_DIR:Fernhollow>/content
    COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:Fernhollow>/data
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/game/data
        $<TARGET_FILE_DIR:Fernhollow>/data
    COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:Fernhollow>/mods
    COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:Fernhollow>/config
    COMMENT "Copying game assets and data to build output"
)

# =============================================================================
# Tests
# =============================================================================
enable_testing()

add_executable(fern_tests
    engine/tests/test_inventory.cpp
    engine/tests/test_crafting.cpp
    engine/tests/test_gardening.cpp
    engine/tests/test_save_load.cpp
    engine/tests/test_quests.cpp
    engine/tests/test_resource_nodes.cpp
)

target_link_libraries(fern_tests PRIVATE fern_game fern_engine)

add_test(NAME inventory_tests COMMAND fern_tests --gtest_filter=Inventory*)
add_test(NAME crafting_tests COMMAND fern_tests --gtest_filter=Crafting*)
add_test(NAME gardening_tests COMMAND fern_tests --gtest_filter=Gardening*)
add_test(NAME save_load_tests COMMAND fern_tests --gtest_filter=SaveLoad*)
add_test(NAME quest_tests COMMAND fern_tests --gtest_filter=Quest*)
add_test(NAME resource_node_tests COMMAND fern_tests --gtest_filter=ResourceNode*)

# =============================================================================
# Tools: fernmod (C# modding CLI)
# =============================================================================
# This will be a separate C# project, not built by CMake

# =============================================================================
# Install Targets (optional)
# =============================================================================
install(TARGETS Fernhollow
    RUNTIME DESTINATION bin
)

install(DIRECTORY content/ DESTINATION share/Fernhollow/content)
install(DIRECTORY game/data/ DESTINATION share/Fernhollow/data)

# =============================================================================
# Package Configuration (CPack)
# =============================================================================
set(CPACK_PACKAGE_NAME "Fernhollow")
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Cozy woodland exploration and life-simulation adventure")
set(CPACK_PACKAGE_VENDOR "DS_DEX_DEV Studios")
set(CPACK_PACKAGE_CONTACT "Dandusnehith")
set(CPACK_GENERATOR "ZIP")
set(CPACK_ZIP_CMD "powershell -Command \"Compress-Archive -Path * -DestinationPath\"")

include(CPack)