add_custom_target(fields2cover_check
  COMMAND ${CMAKE_COMMAND} -E env GTEST_COLOR=1
    ${CMAKE_CTEST_COMMAND} --verbose -C "$<CONFIG>"
  WORKING_DIRECTORY "${PROJECT_BINARY_DIR}/tests"
  DEPENDS unittests
  USES_TERMINAL
)

# Abseil defines a library named check when OR-Tools is built from source.
if(NOT TARGET check)
  add_custom_target(check DEPENDS fields2cover_check)
endif()
