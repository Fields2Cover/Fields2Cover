cmake_minimum_required(VERSION 3.12.4)

file(MAKE_DIRECTORY "${TEST_BINARY_DIR}/src/tests" "${TEST_BINARY_DIR}/build")
file(WRITE "${TEST_BINARY_DIR}/src/CMakeLists.txt" [=[
cmake_minimum_required(VERSION 3.12.4)
project(CheckTargetRegression NONE)
enable_testing()
if(CHECK_COLLISION)
  add_library(check INTERFACE)
endif()
add_custom_target(unittests
  COMMAND ${CMAKE_COMMAND} -E touch "${PROJECT_BINARY_DIR}/built")
add_subdirectory(tests)
include("${F2C_TEST_TARGETS_FILE}")
if(CHECK_COLLISION)
  get_target_property(check_type check TYPE)
  get_target_property(check_dependencies check MANUALLY_ADDED_DEPENDENCIES)
  if(NOT check_type STREQUAL "INTERFACE_LIBRARY" OR check_dependencies)
    message(FATAL_ERROR "The dependency's check target was changed")
  endif()
endif()
]=])
file(WRITE "${TEST_BINARY_DIR}/src/tests/CMakeLists.txt" [=[
add_test(NAME runner_test COMMAND ${CMAKE_COMMAND}
  -DBUILT_FILE=${PROJECT_BINARY_DIR}/built
  -DRAN_FILE=${PROJECT_BINARY_DIR}/ran
  -DFAIL_TEST=${FAIL_TEST}
  -P ${CMAKE_CURRENT_SOURCE_DIR}/test.cmake)
]=])
file(WRITE "${TEST_BINARY_DIR}/src/tests/test.cmake" [=[
if(NOT EXISTS "${BUILT_FILE}")
  message(FATAL_ERROR "Unit tests were not built before running CTest")
endif()
if(NOT "$ENV{GTEST_COLOR}" STREQUAL "1")
  message(FATAL_ERROR "The test environment was not passed to CTest")
endif()
file(WRITE "${RAN_FILE}" "ran")
if(FAIL_TEST)
  message(FATAL_ERROR "Intentional test failure")
endif()
]=])

execute_process(
  COMMAND "${CMAKE_COMMAND}" -G "${TEST_GENERATOR}"
    -DF2C_TEST_TARGETS_FILE=${F2C_TEST_TARGETS_FILE}
    -DCHECK_COLLISION=${CHECK_COLLISION} -DCMAKE_BUILD_TYPE=Release -DFAIL_TEST=OFF
    "${TEST_BINARY_DIR}/src"
  WORKING_DIRECTORY "${TEST_BINARY_DIR}/build"
  RESULT_VARIABLE result
)
if(NOT result EQUAL 0)
  message(FATAL_ERROR "Test project failed to configure")
endif()

set(targets fields2cover_check)
if(NOT CHECK_COLLISION)
  list(APPEND targets check)
endif()
foreach(target IN LISTS targets)
  file(REMOVE "${TEST_BINARY_DIR}/build/built" "${TEST_BINARY_DIR}/build/ran")
  execute_process(
    COMMAND "${CMAKE_COMMAND}" --build "${TEST_BINARY_DIR}/build"
      --target ${target} --config "${TEST_CONFIG}"
    RESULT_VARIABLE result
  )
  if(NOT result EQUAL 0 OR NOT EXISTS "${TEST_BINARY_DIR}/build/ran")
    message(FATAL_ERROR "${target} did not build and run the tests")
  endif()
endforeach()

execute_process(
  COMMAND "${CMAKE_COMMAND}" -DFAIL_TEST=ON "${TEST_BINARY_DIR}/src"
  WORKING_DIRECTORY "${TEST_BINARY_DIR}/build"
  RESULT_VARIABLE result
)
if(NOT result EQUAL 0)
  message(FATAL_ERROR "Test project failed to reconfigure")
endif()
foreach(target IN LISTS targets)
  file(REMOVE "${TEST_BINARY_DIR}/build/ran")
  execute_process(
    COMMAND "${CMAKE_COMMAND}" --build "${TEST_BINARY_DIR}/build"
      --target ${target} --config "${TEST_CONFIG}"
    RESULT_VARIABLE result
  )
  if(result EQUAL 0 OR NOT EXISTS "${TEST_BINARY_DIR}/build/ran")
    message(FATAL_ERROR "${target} did not propagate a test failure")
  endif()
endforeach()
