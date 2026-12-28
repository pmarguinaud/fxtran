# ctest --test-dir <build> -j8 --output-on-failure
#
# The makefile of each directory compares the output of fxtran with the references

find_program (MAKE NAMES gmake make REQUIRED)

# Do not share the options and the job server of the make which runs ctest
set (make ${CMAKE_COMMAND} -E env --unset=MAKEFLAGS --unset=MFLAGS --unset=MAKELEVEL ${MAKE})

# Run make in a directory, with some jobs: fxtran_add_test (<name> <directory> <jobs> [<target>])

function (fxtran_add_test name dir jobs)
  add_test (NAME ${name}
    COMMAND ${make} --no-print-directory -k -j${jobs} -C ${CMAKE_CURRENT_SOURCE_DIR}/${dir}
            FXTRAN=$<TARGET_FILE:fxtran> ${ARGN})
  set_tests_properties (${name} PROPERTIES PROCESSORS ${jobs})
endfunction ()

foreach (dir f77 f95 f03 f23 statements robustness)
  fxtran_add_test (${dir} ${dir} 1)
endforeach ()

foreach (dir OpenMP OpenMPTarget OpenACC)
  fxtran_add_test (${dir} ${dir} 4)
endforeach ()

# The targets of tests/roundtrip/makefile
foreach (options cpp cpp-openacc openmp openmptarget tags include)
  fxtran_add_test (roundtrip-${options} roundtrip 1 ${options})
endforeach ()

find_package (Threads REQUIRED)

add_executable (threads threads/threads.c)
target_link_libraries (threads PRIVATE libfxtran Threads::Threads)
set_target_properties (threads PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

file (GLOB files CONFIGURE_DEPENDS f77/*.f f95/*.f90 f03/*.f90 f23/*.f90 OpenACC/Tests/*.F90)
add_test (NAME threads COMMAND threads ${files})

# Fuzzing: the inputs which caused a problem are read again; fuzz.sh looks for new ones, with libFuzzer

add_executable (replay fuzz/replay.c fuzz/fuzz.c)
target_link_libraries (replay PRIVATE libfxtran)
set_target_properties (replay PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

file (GLOB modes RELATIVE ${CMAKE_CURRENT_SOURCE_DIR}/fuzz/inputs CONFIGURE_DEPENDS fuzz/inputs/*)
foreach (mode ${modes})
  file (GLOB files CONFIGURE_DEPENDS fuzz/inputs/${mode}/*)
  add_test (NAME fuzz-${mode} COMMAND replay ${files})
  set_tests_properties (fuzz-${mode} PROPERTIES ENVIRONMENT "FXTRAN_FUZZ_MODE=${mode}" TIMEOUT 60)
endforeach ()

if (FXTRAN_FUZZ)
  add_executable (fuzz fuzz/fuzz.c)
  target_link_libraries (fuzz PRIVATE libfxtran)
  target_link_options (fuzz PRIVATE -fsanitize=fuzzer)
  set_target_properties (fuzz PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
endif ()

# Tests of the Perl and Python modules, if the modules they need are installed

if (FXTRAN_WITH_PERL)
  execute_process (COMMAND ${PERL_EXECUTABLE} -MXML::LibXML -MXML::XPath::Parser -MTest::More -e 1
    RESULT_VARIABLE status OUTPUT_QUIET ERROR_QUIET)
  if (status EQUAL 0)
    file (GLOB files RELATIVE ${CMAKE_SOURCE_DIR}/perl5 CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/perl5/t/*.t)
    foreach (file ${files})
      get_filename_component (name ${file} NAME_WE)
      add_test (NAME perl-${name} COMMAND ${PERL_EXECUTABLE} -I${CMAKE_BINARY_DIR}/perl5 ${file}
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}/perl5)
      set_tests_properties (perl-${name} PROPERTIES ENVIRONMENT "FXTRAN=$<TARGET_FILE:fxtran>")
    endforeach ()
  else ()
    message (STATUS "The Perl module is not tested: XML::LibXML or XML::XPath::Parser is missing")
  endif ()
endif ()

if (FXTRAN_WITH_PYTHON)
  set (path "$ENV{PYTHONPATH}:${CMAKE_SOURCE_DIR}/../python-libxml2:${CMAKE_SOURCE_DIR}/../python-xpath_parser")
  execute_process (COMMAND ${CMAKE_COMMAND} -E env "PYTHONPATH=${path}"
    ${Python3_EXECUTABLE} -c "import pytest, xml_libxml, xpath_parser"
    RESULT_VARIABLE status OUTPUT_QUIET ERROR_QUIET)
  if (status EQUAL 0)
    add_test (NAME python COMMAND ${Python3_EXECUTABLE} -m pytest -p no:cacheprovider t
      WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}/python3)
    set_tests_properties (python PROPERTIES
      ENVIRONMENT "FXTRAN_BUILD=${CMAKE_BINARY_DIR};PYTHONDONTWRITEBYTECODE=1")
  else ()
    message (STATUS "The Python module is not tested: pytest, xml_libxml or xpath_parser is missing")
  endif ()
endif ()
