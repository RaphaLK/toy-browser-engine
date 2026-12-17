cmake_minimum_required(VERSION 3.20)
project(toybrowser LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(TOY_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" ON)

add_library(toy_compile_options INTERFACE)
target_compile_options(toy_compile_options INTERFACE
    -Wall
    -Wextra
    -Wpedantic
    -Wconversion
    -Werror=return-type
)

if(TOY_ENABLE_SANITIZERS)
    target_compile_options(toy_compile_options INTERFACE
        -fsanitize=address,undefined
        -fno-omit-frame-pointer
        -g
    )
    target_link_options(toy_compile_options INTERFACE
        -fsanitize=address,undefined
    )
endif()

include(CTest)
add_subdirectory(third_party)
add_subdirectory(src)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
