cmake_minimum_required(VERSION 3.16)
project(GexDecomp C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()

option(GEX_SANITIZE "gcc and clang: report memory errors and undefined behaviour" OFF)
option(GEX_BUNDLED_SDL "Download and build SDL2 even if it is installed" OFF)

option(GEX_NODE "Emscripten: a program for Node.js for the tests instead of a page" OFF)

# SDL2: the installed one, else this version is downloaded and linked into the program
if(NOT EMSCRIPTEN AND NOT GEX_BUNDLED_SDL)
    find_package(SDL2 CONFIG QUIET)
endif()
if(NOT EMSCRIPTEN AND NOT TARGET SDL2::SDL2 AND NOT TARGET SDL2::SDL2-static)
    include(FetchContent)
    set(SDL_SHARED OFF CACHE BOOL "" FORCE)
    set(SDL_STATIC ON CACHE BOOL "" FORCE)
    set(SDL_TEST OFF CACHE BOOL "" FORCE)
    set(SDL2_DISABLE_INSTALL ON CACHE BOOL "" FORCE)
    FetchContent_Declare(SDL2
        URL https://github.com/libsdl-org/SDL/releases/download/release-2.32.10/SDL2-2.32.10.tar.gz
        URL_HASH SHA256=5f5993c530f084535c65a6879e9b26ad441169b3e25d789d83287040a9ca5165)
    FetchContent_MakeAvailable(SDL2)
endif()

file(GLOB GEX_SOURCES CONFIGURE_DEPENDS src/*.c src/platform/*.c)
add_executable(gex WIN32 ${GEX_SOURCES})
target_include_directories(gex PRIVATE include)

if(TARGET SDL2::SDL2main)
    target_link_libraries(gex PRIVATE SDL2::SDL2main)
endif()
if(EMSCRIPTEN)
    # The SDL2 of Emscripten. The game waits inside its loops, Asyncify gives the time to the browser then
    target_compile_options(gex PRIVATE -sUSE_SDL=2)
    target_link_options(gex PRIVATE -sUSE_SDL=2 -sASYNCIFY -sASYNCIFY_STACK_SIZE=65536 -sSTACK_SIZE=1MB
        -sALLOW_MEMORY_GROWTH)
    if(GEX_NODE)
        target_link_options(gex PRIVATE -sNODERAWFS -sEXIT_RUNTIME -sENVIRONMENT=node)
    else()
        set_target_properties(gex PROPERTIES SUFFIX .html LINK_DEPENDS ${CMAKE_SOURCE_DIR}/web/shell.html)
        target_link_options(gex PRIVATE --shell-file ${CMAKE_SOURCE_DIR}/web/shell.html -lidbfs.js -sENVIRONMENT=web
            -sEXPORTED_RUNTIME_METHODS=FS,IDBFS,callMain -sFORCE_FILESYSTEM)
    endif()
elseif(TARGET SDL2::SDL2)
    target_link_libraries(gex PRIVATE SDL2::SDL2)
else()
    target_link_libraries(gex PRIVATE SDL2::SDL2-static)
endif()

if(WIN32)
    target_compile_definitions(gex PRIVATE _CRT_SECURE_NO_WARNINGS)
else()
    target_link_libraries(gex PRIVATE m)
endif()
if(MSVC)
    target_compile_options(gex PRIVATE /W3 /we4013)
else()
    target_compile_options(gex PRIVATE -Wall -Wextra -Werror=implicit-function-declaration -Wno-unused-parameter -Wno-missing-field-initializers)
    if(GEX_SANITIZE)
        target_compile_options(gex PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(gex PRIVATE -fsanitize=address,undefined)
    endif()
endif()
