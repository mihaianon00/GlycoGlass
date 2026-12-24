# SPDX-License-Identifier: GPL-3.0-only
cmake_minimum_required(VERSION 3.25)
project(DiabetLaptop CXX RC)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
add_compile_options("$<$<COMPILE_LANGUAGE:CXX>:/utf-8;/bigobj;/W4;/permissive-;/EHsc;/MP;/Zc:__cplusplus>")
file(TO_NATIVE_PATH "${CMAKE_SOURCE_DIR}" SRC_NATIVE)
add_compile_options("$<$<COMPILE_LANGUAGE:CXX>:/d1trimfile:${SRC_NATIVE}>")  # dosarul celui care construiește nu intră în programe
add_compile_definitions(UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN _WIN32_WINNT=0x0A00 NTDDI_VERSION=0x0A000006)  # nicio funcție mai nouă decât Windows 10 din 2018 (1809): altfel nu se construiește
include_directories(src)
link_libraries(windowsapp winhttp bcrypt user32 gdi32 d2d1 dwrite windowscodecs shcore advapi32 shell32 ole32)

file(GLOB CORE CONFIGURE_DEPENDS src/core/*.cpp)
file(GLOB UI CONFIGURE_DEPENDS src/ui/*.cpp)
file(GLOB GUARD CONFIGURE_DEPENDS src/guard/*.cpp)
file(GLOB APP CONFIGURE_DEPENDS src/app/*.cpp src/setup/setup_view.cpp)
file(GLOB TESTS CONFIGURE_DEPENDS tests/*.cpp)
list(FILTER GUARD EXCLUDE REGEX "/main\\.cpp$")
list(FILTER APP EXCLUDE REGEX "/main\\.cpp$")

# Fiecare fișier se compilează o singură dată, apoi intră în toate programele.
foreach(L IN ITEMS CORE UI GUARD APP)
  string(TOLOWER "part_${L}" N)
  add_library(${N} STATIC ${${L}})
endforeach()
target_precompile_headers(part_core PRIVATE src/core/pch.h)
foreach(N IN ITEMS part_ui part_guard part_app)
  target_precompile_headers(${N} REUSE_FROM part_core)
endforeach()

add_executable(tests ${TESTS} src/app/icons.rc)
target_compile_definitions(tests PRIVATE SRC_DIR=L"${CMAKE_SOURCE_DIR}")
target_link_libraries(tests PRIVATE part_app part_guard part_ui part_core)
add_executable(guard WIN32 src/guard/main.cpp src/guard/version.rc)
target_link_libraries(guard PRIVATE part_guard part_ui part_core)
add_executable(app WIN32 src/app/main.cpp src/app/icons.rc src/app/version.rc)
target_link_libraries(app PRIVATE part_app part_guard part_ui part_core)

# Un desen schimbat trebuie să ajungă în programe: altfel iconițele vechi rămân în ele
file(GLOB DRAWINGS CONFIGURE_DEPENDS res/*.png res/*.ico)
set_source_files_properties(src/app/icons.rc src/app/version.rc src/guard/version.rc PROPERTIES OBJECT_DEPENDS "${DRAWINGS}")

# Instalatorul: un singur fișier, cu app.exe și guard.exe înăuntru
add_executable(setup WIN32 src/setup/main.cpp src/setup/setup.rc)
set_target_properties(setup PROPERTIES OUTPUT_NAME "GlycoGlass-instalare")
set_source_files_properties(src/setup/setup.rc PROPERTIES OBJECT_DEPENDS "${CMAKE_BINARY_DIR}/app.exe;${CMAKE_BINARY_DIR}/guard.exe;${DRAWINGS}")
target_include_directories(setup PRIVATE ${CMAKE_BINARY_DIR})
target_link_libraries(setup PRIVATE part_app part_guard part_ui part_core)
add_dependencies(setup app guard)
