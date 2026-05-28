cmake_minimum_required(VERSION 3.21)
project(ascensionlogs VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT DEFINED APP_VERSION)
  set(APP_VERSION "${PROJECT_VERSION}")
endif()

set(CEF_ROOT "${CMAKE_SOURCE_DIR}/third_party/cef" CACHE PATH "CEF binary distribution root")
if(NOT EXISTS "${CEF_ROOT}/CMakeLists.txt")
  message(FATAL_ERROR
    "CEF not found at ${CEF_ROOT}. Run scripts/fetch-cef.sh (Linux) or scripts/fetch-cef.ps1 (Windows)")
endif()

if(WIN32 AND NOT CMAKE_TOOLCHAIN_FILE AND DEFINED ENV{VCPKG_ROOT})
  set(CMAKE_TOOLCHAIN_FILE "$ENV{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake"
      CACHE STRING "vcpkg toolchain")
endif()

list(APPEND CMAKE_MODULE_PATH "${CEF_ROOT}/cmake")
find_package(CEF REQUIRED)

add_subdirectory(${CEF_LIBCEF_DLL_WRAPPER_PATH} libcef_dll_wrapper)

set(CEF_TARGET AscensionLogs)
if(NOT OS_MAC)
  ADD_LOGICAL_TARGET("libcef_lib" "${CEF_LIB_DEBUG}" "${CEF_LIB_RELEASE}")
endif()
SET_CEF_TARGET_OUT_DIR()

set(ASCENSIONLOGS_SRCS
  src/app.cc
  src/app.h
  src/client_handler.cc
  src/client_handler.h
  src/bridge/native_bridge.cc
  src/bridge/native_bridge.h
  src/config/settings_store.cc
  src/config/settings_store.h
  src/logs/game_path_discovery.cc
  src/logs/game_path_discovery.h
  src/logs/discovery_util.cc
  src/logs/discovery_util.h
  src/logs/log_grouper.cc
  src/logs/log_grouper.h
  src/logs/log_prepare.cc
  src/logs/log_prepare.h
  src/logs/log_skim.cc
  src/logs/log_skim.h
  src/logs/zip_writer.cc
  src/logs/zip_writer.h
  src/upload/cookie_sync.cc
  src/upload/cookie_sync.h
  src/upload/upload_client.cc
  src/upload/upload_client.h
  src/util/json_util.cc
  src/util/json_util.h
  src/util/paths.cc
  src/util/paths.h
  src/util/single_instance.h
  src/ui/chrome_header.cc
  src/ui/chrome_header.h
  third_party/miniz/miniz.c
  third_party/miniz/miniz_zip.c
  third_party/miniz/miniz_tinfl.c
  third_party/miniz/miniz_tdef.c
)

if(OS_LINUX)
  list(APPEND ASCENSIONLOGS_SRCS
    src/main_linux.cc
    src/util/single_instance_linux.cc)
elseif(OS_WINDOWS)
  list(APPEND ASCENSIONLOGS_SRCS
    src/main_win.cc
    src/util/single_instance_stub.cc)
else()
  message(FATAL_ERROR "Only Linux and Windows are supported")
endif()

if(OS_WINDOWS)
  add_executable(${CEF_TARGET} WIN32 ${ASCENSIONLOGS_SRCS})
else()
  add_executable(${CEF_TARGET} ${ASCENSIONLOGS_SRCS})
endif()
SET_EXECUTABLE_TARGET_PROPERTIES(${CEF_TARGET})
add_dependencies(${CEF_TARGET} libcef_dll_wrapper)

find_package(CURL REQUIRED)
if(NOT TARGET CURL::libcurl AND TARGET libcurl)
  add_library(CURL::libcurl ALIAS libcurl)
endif()
target_include_directories(${CEF_TARGET} PRIVATE
  ${CMAKE_SOURCE_DIR}/src
  ${CMAKE_SOURCE_DIR}/third_party/miniz
)
target_compile_definitions(${CEF_TARGET} PRIVATE
  APP_VERSION="${APP_VERSION}"
  ASCENSIONLOGS_RESOURCE_DIR="${CMAKE_SOURCE_DIR}/resources"
)
if(MSVC)
  set(_miniz_suppress "/wd4505")
else()
  set(_miniz_suppress "-Wno-unused-function")
endif()
set_source_files_properties(
  third_party/miniz/miniz.c
  third_party/miniz/miniz_zip.c
  third_party/miniz/miniz_tinfl.c
  third_party/miniz/miniz_tdef.c
  PROPERTIES COMPILE_OPTIONS "${_miniz_suppress}"
)
target_link_libraries(${CEF_TARGET} PRIVATE
  libcef_lib
  libcef_dll_wrapper
  ${CEF_STANDARD_LIBS}
  CURL::libcurl
)

if(OS_LINUX)
  set_target_properties(${CEF_TARGET} PROPERTIES
    INSTALL_RPATH "$ORIGIN"
    BUILD_WITH_INSTALL_RPATH TRUE
    RUNTIME_OUTPUT_DIRECTORY ${CEF_TARGET_OUT_DIR}
  )
  COPY_FILES("${CEF_TARGET}" "${CEF_BINARY_FILES}" "${CEF_BINARY_DIR}" "${CEF_TARGET_OUT_DIR}")
  COPY_FILES("${CEF_TARGET}" "${CEF_RESOURCE_FILES}" "${CEF_RESOURCE_DIR}" "${CEF_TARGET_OUT_DIR}")
  if(EXISTS "${CEF_BINARY_DIR}/libminigbm.so")
    COPY_FILES("${CEF_TARGET}" "libminigbm.so" "${CEF_BINARY_DIR}" "${CEF_TARGET_OUT_DIR}")
  endif()
  SET_LINUX_SUID_PERMISSIONS("${CEF_TARGET}" "${CEF_TARGET_OUT_DIR}/chrome-sandbox")
elseif(OS_WINDOWS)
  set_target_properties(${CEF_TARGET} PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CEF_TARGET_OUT_DIR})
  COPY_FILES("${CEF_TARGET}" "${CEF_BINARY_FILES}" "${CEF_BINARY_DIR}" "${CEF_TARGET_OUT_DIR}")
  COPY_FILES("${CEF_TARGET}" "${CEF_RESOURCE_FILES}" "${CEF_RESOURCE_DIR}" "${CEF_TARGET_OUT_DIR}")
endif()

add_custom_command(TARGET ${CEF_TARGET} POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${CMAKE_SOURCE_DIR}/resources"
    "${CEF_TARGET_OUT_DIR}/resources"
)
