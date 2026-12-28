# End-to-end test for the svm-calculator command-line program.
# Invoked by CTest with:
#   -DEXECUTABLE=<path to svm-calculator>
#   -DWORK_DIR=<scratch directory>

if(NOT DEFINED EXECUTABLE)
  message(FATAL_ERROR "EXECUTABLE is not defined")
endif()
if(NOT DEFINED WORK_DIR)
  message(FATAL_ERROR "WORK_DIR is not defined")
endif()

file(REMOVE_RECURSE "${WORK_DIR}")
file(MAKE_DIRECTORY "${WORK_DIR}")

function(run_calculator expected_result)
  execute_process(
    COMMAND "${EXECUTABLE}" ${ARGN}
    RESULT_VARIABLE actual_result
    OUTPUT_VARIABLE stdout
    ERROR_VARIABLE stderr)
  if(NOT "${actual_result}" STREQUAL "${expected_result}")
    message(FATAL_ERROR
      "svm-calculator ${ARGN} exited with ${actual_result}, "
      "expected ${expected_result}\nstdout: ${stdout}\nstderr: ${stderr}")
  endif()
endfunction()

run_calculator(0
  --resolution 16
  --output-dir "${WORK_DIR}"
  --csv-file samples.csv
  --c-file table.c
  --symbol demo_map)

if(NOT EXISTS "${WORK_DIR}/samples.csv")
  message(FATAL_ERROR "samples.csv was not created")
endif()
if(NOT EXISTS "${WORK_DIR}/table.c")
  message(FATAL_ERROR "table.c was not created")
endif()

file(STRINGS "${WORK_DIR}/samples.csv" csv_lines)
list(LENGTH csv_lines csv_line_count)
if(NOT csv_line_count EQUAL 17)
  message(FATAL_ERROR
    "Expected 17 CSV lines (header + 16 samples), got ${csv_line_count}")
endif()

list(GET csv_lines 0 csv_header)
set(expected_header
  "angle,phase_a,phase_b,phase_c,v_min,v_max,center,pwm_min_shift,pwm_max_shift,pwm_centered")
if(NOT csv_header STREQUAL expected_header)
  message(FATAL_ERROR "Unexpected CSV header: ${csv_header}")
endif()

file(READ "${WORK_DIR}/table.c" c_content)
if(NOT c_content MATCHES "const uint8_t demo_map\\[16\\]")
  message(FATAL_ERROR "Generated C table is missing the expected declaration")
endif()
if(NOT c_content MATCHES "#include <stdint\\.h>")
  message(FATAL_ERROR "Generated C table is missing <stdint.h>")
endif()

# Help and version must exit cleanly.
run_calculator(0 --help)
run_calculator(0 --version)

# Invalid arguments must return exit code 2.
run_calculator(2 --resolution 0)
run_calculator(2 --unknown-option)

message(STATUS "svm-calculator CLI test passed")
