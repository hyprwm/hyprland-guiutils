cmake_minimum_required(VERSION 3.12)

file(READ "${CMAKE_SOURCE_DIR}/VERSION" VER_RAW)
string(STRIP ${VER_RAW} VERSION)

project(
  hyprland-guiutils
  DESCRIPTION "Hyprland GUI utilities"
  VERSION ${VERSION})

set(CMAKE_MESSAGE_LOG_LEVEL "STATUS")

message(STATUS "Configuring hyprland-guiutils!")

# Get git info hash and branch
execute_process(
  COMMAND git rev-parse --abbrev-ref HEAD
  WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
  OUTPUT_VARIABLE GIT_BRANCH
  OUTPUT_STRIP_TRAILING_WHITESPACE)

execute_process(
  COMMAND git rev-parse HEAD
  WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
  OUTPUT_VARIABLE GIT_COMMIT_HASH
  OUTPUT_STRIP_TRAILING_WHITESPACE)

execute_process(
  COMMAND bash -c "git show ${GIT_COMMIT_HASH} | head -n 5 | tail -n 1 | sed -s 's/\#//g; s/^[[:space:]]*//'"
  WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
  OUTPUT_VARIABLE GIT_COMMIT_MESSAGE
  OUTPUT_STRIP_TRAILING_WHITESPACE)

execute_process(
  COMMAND bash -c "git diff-index --quiet HEAD -- || echo \"dirty\""
  WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
  OUTPUT_VARIABLE GIT_DIRTY
  OUTPUT_STRIP_TRAILING_WHITESPACE)

include_directories(.)
set(CMAKE_CXX_STANDARD 23)
add_compile_options(-Wall -Wextra -Wno-unused-parameter -Wno-unused-value
                    -Wno-missing-field-initializers -Wno-narrowing)
add_compile_definitions(GUIUTILS_VERSION="${VERSION}")

find_package(Threads REQUIRED)
find_package(PkgConfig REQUIRED)

if(CMAKE_BUILD_TYPE MATCHES Debug OR CMAKE_BUILD_TYPE MATCHES DEBUG)
  set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -pg -no-pie -fno-builtin")
  set(CMAKE_EXE_LINKER_FLAGS
      "${CMAKE_EXE_LINKER_FLAGS} -pg -no-pie -fno-builtin")
  set(CMAKE_SHARED_LINKER_FLAGS
      "${CMAKE_SHARED_LINKER_FLAGS} -pg -no-pie -fno-builtin")
endif(CMAKE_BUILD_TYPE MATCHES Debug OR CMAKE_BUILD_TYPE MATCHES DEBUG)

pkg_check_modules(
  deps
  REQUIRED
  IMPORTED_TARGET
  hyprlang>=0.6.0
  hyprutils>=0.10.2
  hyprtoolkit>=0.4.0
  pixman-1
  xkbcommon
  libdrm)

option(GUIUTILS_MULTICALL "Build a single executable with symlinks for all tools" OFF)
include(GNUInstallDirs)

string(REPLACE "\"" " " GIT_COMMIT_MESSAGE_ESCAPED "${GIT_COMMIT_MESSAGE}")

function(add_guiutil name entry)
  add_library(${name}-impl OBJECT ${ARGN})
  target_link_libraries(${name}-impl PUBLIC PkgConfig::deps Threads::Threads)

  target_compile_definitions(${name}-impl PRIVATE
    GIT_COMMIT_HASH="${GIT_COMMIT_HASH}"
    GIT_BRANCH="${GIT_BRANCH}"
    GIT_COMMIT_MESSAGE="${GIT_COMMIT_MESSAGE_ESCAPED}"
    GIT_DIRTY="${GIT_DIRTY}")

  if(NOT GUIUTILS_MULTICALL)
    add_executable(${name} ${CMAKE_SOURCE_DIR}/utils/main.cpp)
    target_compile_definitions(${name} PRIVATE GUIUTILS_ENTRY=${entry})
    target_link_libraries(${name} PRIVATE ${name}-impl)
    install(TARGETS ${name} RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
  endif()
endfunction()

set(GUIUTILS_TOOLS dialog donate-screen update-screen welcome run)
foreach(tool IN LISTS GUIUTILS_TOOLS)
  add_subdirectory(utils/${tool})
endforeach()

if(GUIUTILS_MULTICALL)
  add_executable(hyprland-guiutils utils/multicall.cpp)
  install(TARGETS hyprland-guiutils RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

  foreach(tool IN LISTS GUIUTILS_TOOLS)
    target_link_libraries(hyprland-guiutils PRIVATE hyprland-${tool}-impl)
    # Run on every build so missing symlinks are restored without relinking.
    add_custom_target(hyprland-${tool} ALL
      COMMAND ${CMAKE_COMMAND} -E create_symlink $<TARGET_FILE_NAME:hyprland-guiutils> hyprland-${tool}
      WORKING_DIRECTORY $<TARGET_FILE_DIR:hyprland-guiutils>
      DEPENDS hyprland-guiutils
      VERBATIM)
    install(FILES $<TARGET_FILE_DIR:hyprland-guiutils>/hyprland-${tool}
      DESTINATION ${CMAKE_INSTALL_BINDIR})
  endforeach()
endif()
