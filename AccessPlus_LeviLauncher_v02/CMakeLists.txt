cmake_minimum_required(VERSION 3.22)
project(AccessPlus VERSION 0.3.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

include(FetchContent)
FetchContent_Declare(
    preloader_android
    GIT_REPOSITORY https://github.com/LiteLDev/preloader-android.git
    GIT_TAG 0.2.2
)
FetchContent_MakeAvailable(preloader_android)

add_library(accessplus SHARED
    src/main.cpp
)

target_link_libraries(accessplus PRIVATE preloader)
target_compile_options(accessplus PRIVATE -Wall -Wextra -Wpedantic)
set_target_properties(accessplus PROPERTIES
    OUTPUT_NAME "accessplus"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/package/AccessPlus"
)

set(PACKAGE_DIR "${CMAKE_BINARY_DIR}/package/AccessPlus")
file(MAKE_DIRECTORY "${PACKAGE_DIR}/config")
configure_file(manifest.json.in "${PACKAGE_DIR}/manifest.json" @ONLY)
configure_file(config/config.json "${PACKAGE_DIR}/config/config.json" COPYONLY)
configure_file(config/config.schema.json "${PACKAGE_DIR}/config/config.schema.json" COPYONLY)
