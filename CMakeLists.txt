cmake_minimum_required(VERSION 3.20)
project(tswb LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(TSWB_SANITIZE "Build with ASan and UBSan" OFF)
if(TSWB_SANITIZE)
  add_compile_options(-fsanitize=address,undefined -fno-sanitize-recover=all)
  add_link_options(-fsanitize=address,undefined)
endif()

find_package(OpenSSL 3.5 REQUIRED COMPONENTS Crypto)
find_library(ZSTD_LIBRARY zstd REQUIRED)

add_library(tswb src/tswb.cpp src/mldsa.cpp)
target_include_directories(tswb PUBLIC include)
target_compile_options(tswb PRIVATE -Wall -Wextra -Werror)
target_link_libraries(tswb PUBLIC OpenSSL::Crypto ${ZSTD_LIBRARY})

enable_testing()
add_executable(decode_test tests/decode_test.cpp)
target_link_libraries(decode_test PRIVATE tswb)
add_test(NAME decode COMMAND decode_test)
add_executable(mldsa_test tests/mldsa_test.cpp)
target_link_libraries(mldsa_test PRIVATE tswb)
add_test(NAME mldsa COMMAND mldsa_test)
add_executable(interop_test tests/interop_test.cpp)
target_link_libraries(interop_test PRIVATE tswb)
add_test(NAME interop COMMAND interop_test ${CMAKE_SOURCE_DIR}/tests/vectors)

# API server. cpp-httplib is pinned by commit and content hash.
find_package(SQLite3 REQUIRED)
find_package(Threads REQUIRED)
file(DOWNLOAD
  https://raw.githubusercontent.com/yhirose/cpp-httplib/82d0e2ba0960a0dca6c419d5ca532247c0ce5c07/httplib.h
  ${CMAKE_BINARY_DIR}/vendor/httplib.h
  EXPECTED_HASH SHA256=46b65a60191ad2ece1b3e15288ee95c10929d22b965a08f8e61dc44a45e2b9b9)
add_library(tswb_api server/store.cpp server/http.cpp server/worker.cpp)
target_include_directories(tswb_api PUBLIC server)
target_include_directories(tswb_api SYSTEM PUBLIC ${CMAKE_BINARY_DIR}/vendor)
target_compile_options(tswb_api PRIVATE -Wall -Wextra -Werror)
target_link_libraries(tswb_api PUBLIC tswb SQLite::SQLite3 Threads::Threads)
add_executable(tswb-server server/main.cpp)
target_link_libraries(tswb-server PRIVATE tswb_api)
add_executable(tswb-worker server/worker_main.cpp)
target_link_libraries(tswb-worker PRIVATE tswb_api)
add_executable(api_test tests/api_test.cpp)
target_link_libraries(api_test PRIVATE tswb_api)
add_test(NAME api COMMAND api_test)
