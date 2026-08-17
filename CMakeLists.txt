cmake_minimum_required(VERSION 3.14)
project(arrde_real LANGUAGES CXX)

find_package(Eigen3 3.3 REQUIRED NO_MODULE)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_compile_definitions(CEC_DATA_ROOT="${CMAKE_SOURCE_DIR}/cec_input_data")

add_executable(test_arrde_f24
    test_arrde_f24.cpp
    algorithms/arrde.cpp
    algorithms/de.cpp
    utils/utility.cpp
    cec/cec.cpp
    cec/cec2017.cpp
)

target_include_directories(test_arrde_f24 PRIVATE
    ${CMAKE_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/algorithms
    ${CMAKE_SOURCE_DIR}/utils
    ${CMAKE_SOURCE_DIR}/cec
    /usr/include/eigen3
)

target_link_libraries(test_arrde_f24 PRIVATE Eigen3::Eigen)  # preferred

target_compile_options(test_arrde_f24 PRIVATE -O3 -march=native -Wall)
