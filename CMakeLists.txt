cmake_minimum_required(VERSION 3.15)

file(READ src/include/wacom_iv_attach_version.h ver)

string(REGEX MATCH "#define WACOM_IV_ATTACH_VERSION_MAJOR ([0-9]*)" _ ${ver})
set(major_ver ${CMAKE_MATCH_1})
string(REGEX MATCH "#define WACOM_IV_ATTACH_VERSION_MINOR ([0-9]*)" _ ${ver})
set(minor_ver ${CMAKE_MATCH_1})
string(REGEX MATCH "#define WACOM_IV_ATTACH_VERSION_PATCH ([0-9]*)" _ ${ver})
set(patch_ver ${CMAKE_MATCH_1})
string(REGEX MATCH "#define WACOM_IV_ATTACH_API_VERSION ([0-9]*)" _ ${ver})
set(api_ver ${CMAKE_MATCH_1})

project(wacom-iv-attach
VERSION ${major_ver}.${minor_ver}.${patch_ver}
DESCRIPTION "User space driver for Wacom tablets that implement the Wacom IV communication protocol."
LANGUAGES C)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Set the build type." FORCE)
    set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS "Debug" "Release" "MinSizeRel" "RelWithDebInfo")
endif()

if(LINUX)
    if(NOT DEFINED ${SYSTEMD_SUPPORT})
        set(SYSTEMD_SUPPORT TRUE CACHE BOOL "Enable systemd notification support." FORCE)
    endif()

    find_package(PkgConfig REQUIRED)
    pkg_search_module(LIBEVDEV REQUIRED libevdev)
    if (${SYSTEMD_SUPPORT})
        pkg_search_module(LIBSYSTEMD REQUIRED libsystemd)
    endif()

    # libwacom-iv-attach.so
    add_library(wacom-iv-attach SHARED src/wacom_iv_attach.c
                src/os_backends/linux/linux_backend.c
                src/os_backends/generic_mutex/wacom_iv_attach_generic_mutex.c)
    target_include_directories(wacom-iv-attach PUBLIC src
                               PUBLIC src/include
                               PRIVATE src/include/private
                               PRIVATE ${LIBEVDEV_INCLUDE_DIRS})
    target_link_libraries(wacom-iv-attach PRIVATE ${LIBEVDEV_LIBRARIES})
    target_compile_definitions(wacom-iv-attach PRIVATE WAC_DLL=1)
    target_compile_definitions(wacom-iv-attach PRIVATE WAC_DYN_DLL=1)
    set_target_properties(wacom-iv-attach PROPERTIES LINK_FLAGS_RELEASE "-DNDEBUG")
    set_property(TARGET wacom-iv-attach PROPERTY SOVERSION ${api_ver})
    set_property(TARGET wacom-iv-attach PROPERTY VERSION ${major_ver}.${minor_ver}.${patch_ver})

    # Main binary.
    add_executable(wacom-iv-attach_exe src/os_backends/linux/linux_console.c)
    target_include_directories(wacom-iv-attach_exe PUBLIC src/include)
    target_compile_definitions(wacom-iv-attach_exe PRIVATE WAC_DLL=1)
    if(${SYSTEMD_SUPPORT})
        target_compile_definitions(wacom-iv-attach_exe PRIVATE ENABLE_SYSTEMD_SUPPORT=1)
        target_include_directories(wacom-iv-attach_exe PRIVATE ${LIBSYSTEMD_INCLUDE_DIRS})
        target_link_libraries(wacom-iv-attach_exe PRIVATE ${LIBSYSTEMD_LIBRARIES})
    endif()
    set_target_properties(wacom-iv-attach_exe PROPERTIES LINK_FLAGS_RELEASE "-DNDEBUG")
    target_link_libraries(wacom-iv-attach_exe PUBLIC wacom-iv-attach)
    add_dependencies(wacom-iv-attach_exe wacom-iv-attach)
    set_property(TARGET wacom-iv-attach_exe PROPERTY OUTPUT_NAME wacom-iv-attach)

else()
    message(SEND_ERROR "This program is only supported under a Linux-based OS currently. Patches for support of other operating systems welcome!")
endif()

install(TARGETS wacom-iv-attach
 RUNTIME DESTINATION ${CMAKE_INSTALL_PREFIX}/lib)

install(TARGETS wacom-iv-attach_exe
 DESTINATION ${CMAKE_BINARY_DIR}
 RUNTIME DESTINATION ${CMAKE_INSTALL_PREFIX}/bin)

install(FILES documentation/LICENSE
 DESTINATION ${CMAKE_INSTALL_PREFIX}/share/doc/wacom-iv-attach)

install(FILES documentation/README.md
 DESTINATION ${CMAKE_INSTALL_PREFIX}/share/doc/wacom-iv-attach)

install(FILES documentation/wacom-iv-attach.8
 DESTINATION ${CMAKE_INSTALL_PREFIX}/share/man/man8)

if(${SYSTEMD_SUPPORT})
    install(FILES redist/linux/systemd/wacom-iv-attach@.service
     DESTINATION ${CMAKE_INSTALL_PREFIX}/lib/systemd/system)
endif()

install(FILES redist/linux/udev/wacom_iv_attach.rules
 DESTINATION ${CMAKE_INSTALL_PREFIX}/lib/udev/rules.d)

install(FILES redist/linux/modules-load.d/wacom-iv-attach.conf
 DESTINATION ${CMAKE_INSTALL_SYSCONFDIR}/modules-load.d)

install(FILES src/include/wacom_iv_attach.h
 DESTINATION ${CMAKE_INSTALL_PREFIX}/include/wacom-iv-attach)

install(FILES src/include/wacom_iv_attach_dll.h
 DESTINATION ${CMAKE_INSTALL_PREFIX}/include/wacom-iv-attach)

install(FILES src/include/wacom_iv_attach_version.h
 DESTINATION ${CMAKE_INSTALL_PREFIX}/include/wacom-iv-attach)

