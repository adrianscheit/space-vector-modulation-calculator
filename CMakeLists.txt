cmake_minimum_required(VERSION 3.16)
project(space_vector_modulation_calculator VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

option(SVM_BUILD_TESTS "Build the test suite" ON)

function(svm_enable_warnings target)
  if(MSVC)
    target_compile_options(${target} PRIVATE /W4 /permissive-)
  else()
    target_compile_options(${target} PRIVATE
      -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion)
  endif()
endfunction()

add_library(svm_core STATIC
  src/svm.cpp
  src/cli.cpp)
target_include_directories(svm_core PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>)
target_compile_features(svm_core PUBLIC cxx_std_17)
svm_enable_warnings(svm_core)

add_executable(svm-calculator src/main.cpp)
target_link_libraries(svm-calculator PRIVATE svm_core)
svm_enable_warnings(svm-calculator)

include(CTest)
if(BUILD_TESTING AND SVM_BUILD_TESTS)
  add_executable(svm-tests tests/test_svm.cpp)
  target_link_libraries(svm-tests PRIVATE svm_core)
  svm_enable_warnings(svm-tests)
  add_test(NAME svm-unit COMMAND svm-tests)

  add_test(NAME svm-cli
    COMMAND ${CMAKE_COMMAND}
      -DEXECUTABLE=$<TARGET_FILE:svm-calculator>
      -DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/cli_test
      -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/cli_test.cmake)
endif()

install(TARGETS svm-calculator RUNTIME DESTINATION bin)
install(FILES include/svm/svm.hpp include/svm/cli.hpp DESTINATION include/svm)
