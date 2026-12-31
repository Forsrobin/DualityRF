cmake_minimum_required(VERSION 3.21)
project(DualityRF VERSION 2.5.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)
find_package(SoapySDR REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(FFTW REQUIRED IMPORTED_TARGET fftw3f)

add_compile_options(-Wall -Wextra)

add_subdirectory(src)

option(BUILD_TESTING "Build the offscreen Qt regression tests" OFF)
if(BUILD_TESTING)
    enable_testing()
    find_package(Qt6 REQUIRED COMPONENTS Test)
    add_executable(duality_tests tests/UiTest.cpp src/resources.qrc)
    target_link_libraries(duality_tests PRIVATE duality_ui Qt6::Test)
    add_test(NAME duality_tests COMMAND duality_tests)
    set_tests_properties(duality_tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;DUALITYRF_DISPLAY=dsi")
    add_test(NAME duality_spi_tests COMMAND duality_tests)
    set_tests_properties(duality_spi_tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;DUALITYRF_DISPLAY=spi")
    add_executable(rx_tests tests/RxTest.cpp)
    target_link_libraries(rx_tests PRIVATE duality_pipeline Qt6::Test)
    add_test(NAME rx_tests COMMAND rx_tests)
endif()
