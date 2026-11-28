cmake_minimum_required(VERSION 3.20)

include(Archipelago/Dependencies.cmake)

# ============================================================================
# nlohmann_json — content fetched from the public repository
#                 and linked into the mod DLL.
# ============================================================================

# 1. Include the FetchContent module
include(FetchContent)

# 2. Declare the dependency using the minimal release tarball
FetchContent_Declare(
    nlohmann_json
    URL "https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz"
    URL_HASH SHA256=42f6e95cad6ec532fd372391373363b62a14af6d771056dbfc86160e6dfff7aa
    DOWNLOAD_EXTRACT_TIMESTAMP true
)

# 3. Make the targets available
FetchContent_MakeAvailable(nlohmann_json)

# ============================================================================
# apclientpp - header-only Archipelago client library.
# ============================================================================
set(APCLIENTPP_BUILD_TESTING OFF CACHE BOOL "" FORCE)
add_subdirectory(Archipelago/third_party/apclientpp)

# Link OpenSSL statically so the injected DLL has no extra runtime DLLs to deploy.
if(WIN32)
    set(OPENSSL_USE_STATIC_LIBS TRUE)
endif()
find_package(OpenSSL REQUIRED COMPONENTS SSL Crypto)

# WebSocket permessage-deflate support uses zlib, also linked statically.
if(WIN32)
    set(ZLIB_USE_STATIC_LIBS TRUE)
endif()
find_package(ZLIB REQUIRED)

if(MSVC)
    # The TLS backend's templates exceed MSVC's default object section limit.
    set_source_files_properties(Archipelago/ArchipelagoClient.cpp PROPERTIES COMPILE_OPTIONS /bigobj)
endif()

# ============================================================================
# Hook backends
# ============================================================================
if(WIN32)
# ============================================================================
# MinHook — compiled as a static library and linked into the mod DLL.
# ============================================================================
add_library(MinHook STATIC
    MinHook/src/buffer.c
    MinHook/src/hook.c
    MinHook/src/trampoline.c
    MinHook/src/hde/hde32.c
    MinHook/src/hde/hde64.c
)

target_include_directories(MinHook PUBLIC
    MinHook/include
)

# Suppress warnings on vendored code we are not responsible for maintaining.
target_compile_options(MinHook PRIVATE
    $<$<C_COMPILER_ID:MSVC>:/W0>
)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_SYSTEM_PROCESSOR MATCHES "x86_64|AMD64|amd64")
    FetchContent_Declare(
        frida_gum
        URL "https://github.com/frida/frida/releases/download/17.28.1/frida-gum-devkit-17.28.1-linux-x86_64.tar.xz"
        URL_HASH SHA256=19906a7f4a29a090af64523e5e008a5b72c4e9f7f6d1c094682e1be4aa44dcf8
        DOWNLOAD_EXTRACT_TIMESTAMP true
    )
    FetchContent_MakeAvailable(frida_gum)
    add_library(frida_gum STATIC IMPORTED)
    set_target_properties(frida_gum PROPERTIES
        IMPORTED_LOCATION "${frida_gum_SOURCE_DIR}/libfrida-gum.a"
        INTERFACE_INCLUDE_DIRECTORIES "${frida_gum_SOURCE_DIR}"
        INTERFACE_LINK_LIBRARIES "m;resolv;atomic;rt"
    )
else()
    message(FATAL_ERROR "Unsupported platform for RVGL Randomizer hook backend.")
endif()

# ============================================================================
# randomizer shared library
# ============================================================================
set(RANDOMIZER_SOURCES
    # Core - hook infrastructure and platform entry point
    Core/dllmain.cpp
    Core/HookManager.cpp
    Core/Platform.cpp
    Core/RVGLAddresses.cpp
    Core/NativePatches.cpp

    # Mods — individual mod logic
    Mods/RandomizerState.cpp
    Mods/RandomizerInit.cpp
    Mods/CustomUnlocks.cpp
    Mods/CarHooks.cpp
    Mods/Carbox.cpp
    Mods/TrackHooks.cpp
    Mods/CupHooks.cpp
    Mods/ProfileHooks.cpp
    Mods/ProgressTableHooks.cpp
    Mods/ProgressFlagHooks.cpp
    Mods/CarPhysicsHooks.cpp
    Mods/RaceInitHooks.cpp
    Mods/CupOpponentGrid.cpp
    Mods/30CarMod.cpp
    Mods/GridShuffle.cpp
    Mods/ThirtyCarGrid.cpp
    Mods/ThirtyCarCupMod.cpp
    Mods/ExtendedCupResults.cpp
    Mods/ExtendedCupStandingsTable.cpp
    Mods/Fob.cpp
    Mods/MenuMod.cpp
    Mods/WindowMode.cpp
    Mods/KnockoutMode.cpp

    # Archipelago - network integration wrapper
    Archipelago/ArchipelagoClient.cpp
    Archipelago/ArchipelagoEventKeys.cpp
    Archipelago/ArchipelagoLog.cpp
    Archipelago/Mods/ArchipelagoHooks.cpp
    Archipelago/Mods/ArchipelagoMenu.cpp
    Archipelago/Mods/Carsanity.cpp

    # DebugUtils — debug tools
    DebugUtils/Logger.cpp        # OutputDebugStringA + file logging
    DebugUtils/CallLogger.cpp    # auto-generated passthrough hooks from map

    # Image - Image manipulation logic that interacts with the stb libraries
    Image/Image.cpp

    # Game - Game data or other utils
    Game/RVGLFunctions.cpp
    Game/SDLFunctions.cpp
    Game/RVGLMemory.cpp
    Game/GameUtils.cpp
    Game/LocaleUtils.cpp

    #Config - Handles loading the JSON configuration with the randomization data
    Config/ConfigManager.cpp

    #File - Handles loading files from the mod folder and packlist overrides
    File/FileUtils.cpp

)

if(WIN32)
    list(APPEND RANDOMIZER_SOURCES Core/HookBackend_MinHook.cpp)
else()
    list(APPEND RANDOMIZER_SOURCES Core/HookBackend_FridaGum.cpp)
endif()

add_library(randomizer SHARED ${RANDOMIZER_SOURCES})

target_include_directories(randomizer PRIVATE
    # Each subfolder is on the include path so files can use
    # #include "HookManager.h", #include "RVGLStructs.h" etc.
    # without needing to know where they live.
    ${CMAKE_CURRENT_SOURCE_DIR}/Core
    ${CMAKE_CURRENT_SOURCE_DIR}/Game
    ${CMAKE_CURRENT_SOURCE_DIR}/Mods
    ${CMAKE_CURRENT_SOURCE_DIR}/DebugUtils
    ${CMAKE_CURRENT_SOURCE_DIR}/Image
    ${CMAKE_CURRENT_SOURCE_DIR}/Image/stb
    ${CMAKE_CURRENT_SOURCE_DIR}/Config
    ${CMAKE_CURRENT_SOURCE_DIR}/File
    ${CMAKE_CURRENT_SOURCE_DIR}/Archipelago
    ${CMAKE_CURRENT_SOURCE_DIR}/Archipelago/Mods
    ${CMAKE_CURRENT_SOURCE_DIR}/Archipelago/third_party/wswrap/include
    ${CMAKE_CURRENT_SOURCE_DIR}/Archipelago/third_party/asio/asio/include
    ${CMAKE_CURRENT_SOURCE_DIR}/Archipelago/third_party/websocketpp
)

if(WIN32)
    target_include_directories(randomizer PRIVATE MinHook/include)
    target_compile_definitions(randomizer PRIVATE WIN32_LEAN_AND_MEAN _WIN32_WINNT=0x0600)
    target_link_libraries(randomizer PRIVATE
        MinHook
        kernel32
        ws2_32
        rpcrt4
        crypt32
        apclientpp
        OpenSSL::SSL
        OpenSSL::Crypto
        ZLIB::ZLIB
        nlohmann_json::nlohmann_json
    )
else()
    find_package(Threads REQUIRED)
    target_link_options(randomizer PRIVATE "LINKER:--exclude-libs,libfrida-gum.a")
    target_link_libraries(randomizer PRIVATE
        frida_gum
        ${CMAKE_DL_LIBS}
        Threads::Threads
        apclientpp
        OpenSSL::SSL
        OpenSSL::Crypto
        ZLIB::ZLIB
        nlohmann_json::nlohmann_json
    )
endif()

set_target_properties(randomizer PROPERTIES OUTPUT_NAME "randomizer" PREFIX "")

# ============================================================================
# Post-build: copy the mod library next to the test launcher.
# ============================================================================
if(WIN32)
    add_custom_command(TARGET randomizer POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy
            $<TARGET_FILE:randomizer>
            ${CMAKE_BINARY_DIR}/Launcher/$<CONFIG>/randomizer.dll
        COMMENT "Copying randomizer.dll next to TestLauncher"
    )
else()
    add_custom_command(TARGET randomizer POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy
            $<TARGET_FILE:randomizer>
            ${CMAKE_BINARY_DIR}/Launcher/randomizer.so
        COMMENT "Copying randomizer.so next to TestLauncher"
    )
endif()
