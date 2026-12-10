cmake_minimum_required(VERSION 3.25)
project(PersonalModUpdater VERSION 0.1.0 LANGUAGES CXX)

if(NOT DEFINED GEODE_SDK)
    set(GEODE_SDK "$ENV{GEODE_SDK}")
endif()
if(NOT EXISTS "${GEODE_SDK}/CMakeLists.txt")
    message(FATAL_ERROR "Set GEODE_SDK to your Geode v6.1.0 checkout.")
endif()

add_subdirectory("${GEODE_SDK}" "${CMAKE_CURRENT_BINARY_DIR}/geode-sdk")

add_library(${PROJECT_NAME} SHARED src/main.cpp)
target_compile_features(${PROJECT_NAME} PRIVATE cxx_std_23)
setup_geode_mod(${PROJECT_NAME})
