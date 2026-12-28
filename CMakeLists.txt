cmake_minimum_required(VERSION 3.25)
project(PersonalModUpdater VERSION 0.2.7 LANGUAGES CXX)
option(UPDATER_FILES_TESTS "Build package replacement tests without Geode" OFF)
if(UPDATER_FILES_TESTS)
    enable_testing()
    add_executable(package-files-tests tests/package-files.cpp)
    target_compile_features(package-files-tests PRIVATE cxx_std_23)
    add_test(NAME package-files COMMAND package-files-tests)
    return()
endif()

if(NOT DEFINED GEODE_SDK)
    set(GEODE_SDK "$ENV{GEODE_SDK}")
endif()
if(NOT EXISTS "${GEODE_SDK}/CMakeLists.txt")
    message(FATAL_ERROR "Set GEODE_SDK to your Geode v6.1.0 checkout.")
endif()

if(NOT TARGET geode-sdk)
    add_subdirectory("${GEODE_SDK}" "${CMAKE_CURRENT_BINARY_DIR}/geode-sdk")
endif()

add_library(${PROJECT_NAME} SHARED src/main.cpp)
target_compile_features(${PROJECT_NAME} PRIVATE cxx_std_23)
target_compile_definitions(${PROJECT_NAME} PRIVATE GEODE_MOD_ID="lenzip1904.personal-mod-updater")
setup_geode_mod(${PROJECT_NAME} DONT_INSTALL)






