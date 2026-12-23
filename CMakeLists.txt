cmake_minimum_required(VERSION 3.20)
project(GexDecomp C)

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR "Gex is a 32-bit program: configure with -A Win32, or from an x86 command prompt")
endif()

set(CMAKE_C_STANDARD 11)

file(GLOB GEX_SOURCES CONFIGURE_DEPENDS src/*.c)
add_executable(gex WIN32 ${GEX_SOURCES})
target_include_directories(gex PRIVATE include)
target_compile_definitions(gex PRIVATE _CRT_SECURE_NO_WARNINGS _CRT_NONSTDC_NO_WARNINGS)
target_link_libraries(gex PRIVATE winmm ddraw dsound dxguid vfw32 comctl32 advapi32 gdi32 user32 shell32)

# Dialogs, strings, icons and bitmaps belong to the game: they are copied out of your own GEX.exe
set(GEX_RESOURCES "${CMAKE_SOURCE_DIR}/resources/gex.res" CACHE FILEPATH "File made by tools/extract_resources.py")
if(EXISTS "${GEX_RESOURCES}")
    target_link_options(gex PRIVATE "${GEX_RESOURCES}")
else()
    message(WARNING "No ${GEX_RESOURCES}: the program links, but has no dialogs, strings and icons and does not start. See README.md")
endif()
