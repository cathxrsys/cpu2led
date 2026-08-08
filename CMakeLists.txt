cmake_minimum_required(VERSION 3.20)
project(cpu2led VERSION 2.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(cpu2led main.cpp)

target_compile_definitions(cpu2led PRIVATE
    CPU2LED_VERSION="${PROJECT_VERSION}"
)

target_compile_options(cpu2led PRIVATE
    -Wall -Wextra -Wpedantic
    -O2 -flto
)

target_link_options(cpu2led PRIVATE
    -flto
    -s
)

install(TARGETS cpu2led RUNTIME DESTINATION /usr/local/bin)