cmake_minimum_required(VERSION 3.24)

project(PokemonSoulSilverEngine
    VERSION 0.2.0
    DESCRIPTION "Motore RPG 2D/2.5D stile Pokemon SoulSilver + Editor Nuklear in C11"
    LANGUAGES C
)

# ------------------------------------------------------------------------------
# Standard C11 puro (nessuna estensione proprietaria, nessun C++)
# ------------------------------------------------------------------------------
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# ------------------------------------------------------------------------------
# 1. Dipendenza SDL3 tramite FetchContent (zero installazioni manuali)
# ------------------------------------------------------------------------------
include(FetchContent)

set(SDL_SHARED       ON  CACHE BOOL "Compila SDL3 come libreria condivisa" FORCE)
set(SDL_STATIC       OFF CACHE BOOL "Disabilita build statica SDL3"        FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "Disabilita libreria di test SDL3"     FORCE)
set(SDL_TESTS        OFF CACHE BOOL "Disabilita test SDL3"                 FORCE)
set(SDL_EXAMPLES     OFF CACHE BOOL "Disabilita esempi SDL3"               FORCE)

FetchContent_Declare(
    SDL3
    GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
    GIT_TAG        release-3.2.8
    GIT_SHALLOW    TRUE
    GIT_PROGRESS   TRUE
)

FetchContent_MakeAvailable(SDL3)

# ------------------------------------------------------------------------------
# 2. Dipendenze esterne locali in external/ (GLAD, stb_image, Nuklear)
#    Compilate come target separati con include SYSTEM per isolare codice 3rd-party
# ------------------------------------------------------------------------------

# GLAD2 (OpenGL 3.3 Core Profile)
add_library(glad STATIC
    external/glad/src/gl.c
)
target_include_directories(glad SYSTEM PUBLIC
    external/glad/include
)

# stb_image (Caricamento texture PNG)
add_library(stb_image STATIC
    external/stb_image/stb_image.c
)
target_include_directories(stb_image SYSTEM PUBLIC
    external/stb_image
)

# Nuklear + Backend SDL3 / OpenGL 3.3 Core
add_library(nuklear_sdl3_gl3 STATIC
    external/nuklear/nuklear_sdl3_gl3.c
)
target_include_directories(nuklear_sdl3_gl3 SYSTEM PUBLIC
    external/nuklear
)
target_link_libraries(nuklear_sdl3_gl3 PUBLIC
    SDL3::SDL3
    glad
)

# Disabilita warning sui soli header single-file di terze parti
foreach(ext_target IN ITEMS glad stb_image nuklear_sdl3_gl3)
    if(MSVC)
        target_compile_options(${ext_target} PRIVATE /w)
    else()
        target_compile_options(${ext_target} PRIVATE -w)
    endif()
endforeach()

if(UNIX)
    target_link_libraries(stb_image PUBLIC m)
    target_link_libraries(nuklear_sdl3_gl3 PUBLIC m)
endif()

# ------------------------------------------------------------------------------
# 3. Eseguibile principale del Motore 2.5D + Map Editor Integrato
# ------------------------------------------------------------------------------
add_executable(pokemon_engine
    src/main.c
    src/engine/engine.c
    src/engine/math3d.c
    src/engine/camera.c
    src/engine/renderer.c
    src/engine/input.c
    src/editor/editor.c
    src/game/tileset.c
    src/game/tilemap.c
    src/game/game.c
)

target_include_directories(pokemon_engine PRIVATE
    src
)

target_link_libraries(pokemon_engine PRIVATE
    SDL3::SDL3
    glad
    stb_image
    nuklear_sdl3_gl3
)

if(UNIX)
    target_link_libraries(pokemon_engine PRIVATE m)
endif()

# Flag di warning rigorosi applicati a tutto il codice del progetto
if(MSVC)
    target_compile_options(pokemon_engine PRIVATE /W4)
else()
    target_compile_options(pokemon_engine PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Su Windows copia automaticamente SDL3.dll accanto a pokemon_engine.exe
if(WIN32 AND TARGET SDL3::SDL3-shared)
    add_custom_command(TARGET pokemon_engine POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:SDL3::SDL3-shared>
            $<TARGET_FILE_DIR:pokemon_engine>
        COMMENT "Copia automatica di SDL3.dll nella cartella di output"
        VERBATIM
    )
endif()
