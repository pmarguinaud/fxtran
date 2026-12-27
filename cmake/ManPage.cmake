# cmake -DPROGRAM=... -DPOD2MAN=... -DOUTPUT=... -P ManPage.cmake
#
# Convert the output of PROGRAM -help-pod to a man page

get_filename_component (dir ${OUTPUT} DIRECTORY)
file (MAKE_DIRECTORY ${dir})

execute_process (COMMAND ${PROGRAM} -help-pod OUTPUT_FILE ${OUTPUT}.pod RESULT_VARIABLE status)

if (NOT status EQUAL 0)
  message (FATAL_ERROR "${PROGRAM} -help-pod failed: ${status}")
endif ()

execute_process (COMMAND ${POD2MAN} -n fxtran -r "" -c "" ${OUTPUT}.pod ${OUTPUT} RESULT_VARIABLE status)

if (NOT status EQUAL 0)
  message (FATAL_ERROR "${POD2MAN} failed: ${status}")
endif ()

file (REMOVE ${OUTPUT}.pod)
