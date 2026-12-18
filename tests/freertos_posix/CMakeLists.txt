#*******************************************************************************
# Copyright (c) 2026 HR Agrartechnik GmbH
#
# This program and the accompanying materials are made available under the
# terms of the Eclipse Public License 2.0 which is available at
# http://www.eclipse.org/legal/epl-2.0.
#
# SPDX-License-Identifier: EPL-2.0
#
# Contributors:
#    Franz Hoepfinger - initial implementation
#*******************************************************************************/

# Builds 4diac FORTE with the FreeRTOS architecture (FORTE_ARCHITECTURE FreeRTOSLwIP) on a Linux host,
# against the POSIX port of the FreeRTOS kernel. With FORTE_TESTS=ON forte_test runs inside a FreeRTOS task.
#
#   cmake -S tests/freertos_posix -B build-freertos [-DFORTE_TESTS=ON]
#   cmake --build build-freertos
#   ctest --test-dir build-freertos/forte --output-on-failure
#
# The FreeRTOS kernel and lwIP are fetched from GitHub; set FETCHCONTENT_SOURCE_DIR_FREERTOS_KERNEL and
# FETCHCONTENT_SOURCE_DIR_LWIP to use local copies. lwIP runs on FreeRTOS with only the loopback interface.

cmake_minimum_required(VERSION 3.30)
project(forte_freertos_posix LANGUAGES C CXX)

if (NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
    message(FATAL_ERROR "The FreeRTOS POSIX port build of 4diac FORTE needs a Linux host")
endif ()

include(FetchContent)

add_library(freertos_config INTERFACE)
target_include_directories(freertos_config SYSTEM INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/config)

set(FREERTOS_PORT GCC_POSIX CACHE STRING "FreeRTOS port")
set(FREERTOS_HEAP 3 CACHE STRING "FreeRTOS heap implementation (3 = malloc/free)")

FetchContent_Declare(freertos_kernel
        GIT_REPOSITORY https://github.com/FreeRTOS/FreeRTOS-Kernel.git
        GIT_TAG V11.2.0
        GIT_SHALLOW TRUE
)
FetchContent_Declare(lwip
        GIT_REPOSITORY https://github.com/lwip-tcpip/lwip.git
        GIT_TAG STABLE-2_2_1_RELEASE
        GIT_SHALLOW TRUE
        SOURCE_SUBDIR no-cmake-project  # only the sources are needed, lwIP's own CMake project is not used
)
FetchContent_MakeAvailable(freertos_kernel lwip)

set(LWIP_DIR ${lwip_SOURCE_DIR})
include(${LWIP_DIR}/src/Filelists.cmake)
add_library(lwip_freertos STATIC ${lwipnoapps_SRCS} ${LWIP_DIR}/contrib/ports/freertos/sys_arch.c)
target_include_directories(lwip_freertos SYSTEM PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/lwip
        ${LWIP_DIR}/contrib/ports/freertos/include
        ${LWIP_DIR}/src/include
)
target_link_libraries(lwip_freertos PUBLIC freertos_kernel)

set(FORTE_ARCHITECTURE FreeRTOSLwIP CACHE STRING "Architecture for which to build 4diac FORTE")
set(FORTE_COM_ETH ON CACHE BOOL "Ethernet communication over lwIP")
set(FORTE_BUILD_EXECUTABLE OFF CACHE BOOL "Build 4diac FORTE as a library")

# modules of the base-tests preset in CMakePresets.json; the tests of the socket layer (tests/arch/com) are
# not built, it exists for Posix and Windows only
foreach (option IN ITEMS FORTE_COM_FBDK FORTE_COM_LOCAL FORTE_COM_STRUCT_MEMBER FORTE_IO
        FORTE_MODULE_CONVERT FORTE_MODULE_IEC61131 FORTE_MODULE_UTILS FORTE_MODULE_RECONFIGURATION
        FORTE_MODULE_RT_Events FORTE_MODULE_SIGNALPROCESSING)
    set(${option} ON CACHE BOOL "")
endforeach ()

add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../.. forte)

target_sources(forte-core PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/freertos_posix_support.c)
# only for this build tree: the kernel and the <freertos/...> include shims are not part of the forte install
target_include_directories(forte-core PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)
target_link_libraries(forte-core PUBLIC $<BUILD_INTERFACE:freertos_kernel> $<BUILD_INTERFACE:lwip_freertos>)

if (TARGET forte_test)
    # starts lwIP before the tests run and passes close() on lwIP sockets to lwIP
    target_sources(forte_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/freertos_posix_net.c)
    target_link_options(forte_test PRIVATE LINKER:--wrap=close)
endif ()
