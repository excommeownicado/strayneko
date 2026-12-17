cmake_minimum_required(VERSION 3.16)
project(strayneko VERSION 1.2.1 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Choose the type of build." FORCE)
endif()
set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS Debug Release RelWithDebInfo MinSizeRel)

option(ENABLE_DEBUG "Enable debug logging support" OFF)

include(GNUInstallDirs)

find_package(X11 REQUIRED)

foreach(lib Xrandr Xext)
    if(NOT TARGET X11::${lib})
        message(FATAL_ERROR "Could not find the X11 ${lib} library (install libx${lib}-dev)")
    endif()
endforeach()

option(ENABLE_TESTS "Build tests" OFF)

add_subdirectory(src)

if(ENABLE_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

install(FILES docs/strayneko.6 DESTINATION ${CMAKE_INSTALL_MANDIR}/man6)

install(FILES resources/desktop/strayneko.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)

install(FILES resources/desktop/strayneko.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
