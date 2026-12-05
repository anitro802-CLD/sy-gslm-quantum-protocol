cmake_minimum_required(VERSION 3.16)
project(sy_gslm_quantum_protocol VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(sy_gslm_core STATIC
    src/sy_gslm.cpp
)

target_include_directories(sy_gslm_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

if(MSVC)
    target_compile_options(sy_gslm_core PRIVATE /W4 /O2)
else()
    target_compile_options(sy_gslm_core PRIVATE -Wall -Wextra -Wpedantic -O3)
endif()

add_executable(sygslm_tests
    tests/statistical_and_consensus_tests.cpp
)
target_link_libraries(sygslm_tests PRIVATE sy_gslm_core)

add_executable(build_regtest_tx
    examples/build_regtest_tx.cpp
)
target_link_libraries(build_regtest_tx PRIVATE sy_gslm_core)

add_executable(encode_address
    examples/encode_address.cpp
)
target_link_libraries(encode_address PRIVATE sy_gslm_core)

enable_testing()
add_test(NAME StatisticalAndConsensusTests COMMAND sygslm_tests)
