cmake_minimum_required(VERSION 3.20)
project(tswb LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(TSWB_SANITIZE "Build with ASan and UBSan" OFF)
if(TSWB_SANITIZE)
  add_compile_options(-fsanitize=address,undefined -fno-sanitize-recover=all)
  add_link_options(-fsanitize=address,undefined)
endif()

find_package(OpenSSL REQUIRED COMPONENTS Crypto)
find_library(ZSTD_LIBRARY zstd REQUIRED)

add_library(tswb src/tswb.cpp)
target_include_directories(tswb PUBLIC include)
target_compile_options(tswb PRIVATE -Wall -Wextra -Werror)
target_link_libraries(tswb PUBLIC OpenSSL::Crypto ${ZSTD_LIBRARY})

enable_testing()
add_executable(decode_test tests/decode_test.cpp)
target_link_libraries(decode_test PRIVATE tswb)
add_test(NAME decode COMMAND decode_test)
