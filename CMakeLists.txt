# Copyright (c) 2026 Ian Pike.
# SPDX-License-Identifier: LicenseRef-Azoth-Public-1.0 OR LicenseRef-Azoth-Commercial
#
# Licensed under the Azoth Public License, Version 1.0 (the "License"). You may
# not use this file except in compliance with the License. You may obtain a copy
# of the License in LICENSES/LicenseRef-Azoth-Public-1.0.txt or in a LICENSE
# file at the root of the repository or package that contains this file.
#
# Unless a Commercial License covers it, copying, modifying, distributing,
# deploying, installing, or running this file, or Training an AI System on it,
# with notice of the License accepts the License as its Section 8 provides. The
# License allows noncommercial use only, requires everything built from this
# file, including trained models and their weights, to be shared under the
# License with its source, and forbids Military Use and License Washing. Text
# and data mining of this file is reserved under Section 11.5 of the License.
#
# This file is provided "AS IS", WITHOUT WARRANTY OF ANY KIND. See the License
# for the terms governing it.
#
# Commercial licensing: ianpike98cs@gmail.com.

cmake_minimum_required(VERSION 4.3)
project(AzothImGuiSystem VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(AZOTH_IMGUI_SYSTEM_BUILD_TESTS "Build imgui_system tests" ${PROJECT_IS_TOP_LEVEL})

include(cmake/Sources.cmake)

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/__harness/InTree.cmake")
    include("${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/__harness/InTree.cmake")
    azoth_package_sources(imgui_system)
else()
    include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/AzothPublicSources.cmake")
    azoth_public_sources(imgui_system)
endif()

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(AzothLibrary)
azoth_library_layout("${CMAKE_CURRENT_SOURCE_DIR}")
include("${AZOTH_LIBRARY_SOURCE_ROOT}/lib/src/imgui_system/implot.cmake")

set(AZOTH_RHI_BUILD_IMGUI ON)
set(AZOTH_RHI_FETCH_IMGUI ON)

azoth_library_dependency(base AzothBase azoth::base)
azoth_library_dependency(core AzothCore azoth::core)
azoth_library_dependency(rhi AzothRHI azoth::rhi)
azoth_library_dependency(window AzothWindow azoth::window)

if(NOT TARGET azoth::rhi-imgui)
    message(FATAL_ERROR "AzothImGuiSystem: missing azoth::rhi-imgui")
endif()

include(FetchContent)
FetchContent_GetProperties(imgui SOURCE_DIR _imgui POPULATED _imgui_fetched)
if(NOT _imgui_fetched)
    message(FATAL_ERROR "AzothImGuiSystem: ImGui SDL3 sources missing. Use source RHI with ImGui fetch.")
endif()

azoth_library_fetch(implot ${AZOTH_IMPLOT_REPOSITORY} ${AZOTH_IMPLOT_TAG})
FetchContent_GetProperties(implot SOURCE_DIR _implot)

list(TRANSFORM AZOTH_IMGUI_SYSTEM_SOURCES PREPEND "${AZOTH_LIBRARY_SOURCE_ROOT}/lib/src/")

azoth_library_linkage(_linkage)
add_library(azoth_imgui_system ${_linkage} ${AZOTH_IMGUI_SYSTEM_SOURCES}
        "${_imgui}/backends/imgui_impl_sdl3.cpp"
        "${_implot}/implot.cpp"
        "${_implot}/implot_items.cpp")
add_library(azoth::imgui_system ALIAS azoth_imgui_system)
azoth_library_headers(azoth_imgui_system "${AZOTH_LIBRARY_SOURCE_ROOT}" ${AZOTH_IMGUI_SYSTEM_HEADERS})
target_include_directories(azoth_imgui_system SYSTEM PRIVATE "${_imgui}/backends" "${_implot}")
target_compile_definitions(azoth_imgui_system PRIVATE IMGUI_IMPL_API=)
target_link_libraries(azoth_imgui_system PUBLIC azoth::base azoth::core azoth::rhi azoth::rhi-imgui SDL3::SDL3 PRIVATE azoth::window)
azoth_library_options(azoth_imgui_system AZOTH_IMGUI_SYSTEM)

azoth_library_install(azoth_imgui_system AzothImGuiSystem imgui_system AzothBase AzothCore AzothRHI AzothWindow SDL3)
azoth_library_notices(AzothImGuiSystem "${AZOTH_LIBRARY_SOURCE_ROOT}" "${CMAKE_CURRENT_SOURCE_DIR}")

if(AZOTH_IMGUI_SYSTEM_BUILD_TESTS)
    enable_testing()
    azoth_library_test_dependency()
    include(GoogleTest)
    list(TRANSFORM AZOTH_IMGUI_SYSTEM_TESTS PREPEND "${AZOTH_LIBRARY_SOURCE_ROOT}/tests/")
    add_executable(azoth_imgui_system_tests ${AZOTH_IMGUI_SYSTEM_TESTS})
    # ImGui first as a consumer that calls it directly would link it. A second ImGui copy then shows.
    target_link_libraries(azoth_imgui_system_tests PRIVATE GTest::gtest_main imgui::imgui azoth::imgui_system)
    gtest_discover_tests(azoth_imgui_system_tests)
endif()
