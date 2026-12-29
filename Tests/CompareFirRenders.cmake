# Both programs use the same fixed-seed input, build flags and render path;
# only the FIR dispatch changes. Compare digests for each rate/mode.
execute_process(COMMAND "${SIMD}" --verify
                RESULT_VARIABLE simd_status OUTPUT_VARIABLE simd_output)
execute_process(COMMAND "${SCALAR}" --verify
                RESULT_VARIABLE scalar_status OUTPUT_VARIABLE scalar_output)
if(NOT simd_status EQUAL 0 OR NOT scalar_status EQUAL 0)
    message(FATAL_ERROR "FIR render verification failed")
endif()
if(NOT simd_output STREQUAL scalar_output)
    message(FATAL_ERROR "FIR render digests differ:\n${simd_output}\n${scalar_output}")
endif()
message(STATUS "FIR render digests match for six rates and four modes")
