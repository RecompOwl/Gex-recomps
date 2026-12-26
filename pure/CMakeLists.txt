cmake_minimum_required(VERSION 3.20)
project(GexDecomp C)

set(CMAKE_C_STANDARD 11)

file(GLOB GEX_SOURCES CONFIGURE_DEPENDS src/*.c)
add_executable(gex WIN32 ${GEX_SOURCES})
target_include_directories(gex PRIVATE include)
target_compile_definitions(gex PRIVATE _CRT_SECURE_NO_WARNINGS _CRT_NONSTDC_NO_WARNINGS)
target_link_libraries(gex PRIVATE winmm ddraw dsound dxguid vfw32 comctl32 advapi32 gdi32 user32 shell32)
if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    # The level files have room for 32-bit addresses only, so all memory must lie below 2 GB (see PTR32 in gex_base.h)
    target_link_options(gex PRIVATE LINKER:/LARGEADDRESSAWARE:NO)
endif()

# Dialogs, strings, icons and bitmaps belong to the game: they are copied out of your own GEX.exe
set(GEX_RESOURCES "${CMAKE_SOURCE_DIR}/resources/gex.res" CACHE FILEPATH "File made by tools/extract_resources.py")
if(EXISTS "${GEX_RESOURCES}")
    target_link_options(gex PRIVATE "${GEX_RESOURCES}")
else()
    message(WARNING "No ${GEX_RESOURCES}: the program links, but has no dialogs, strings and icons and does not start. See README.md")
endif()
