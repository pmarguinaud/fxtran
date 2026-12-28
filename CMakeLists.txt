cmake_minimum_required (VERSION 3.18)

# Release: optimised, with debugging symbols, without -DNDEBUG (keep the assertions)
set (CMAKE_C_FLAGS_RELEASE "-O2 -g" CACHE STRING "C flags of Release builds")

# The version is the one of include/FXTRAN/VERSION.h
file (STRINGS include/FXTRAN/VERSION.h version_line REGEX "#define FXTRAN_VERSION ")
string (REGEX REPLACE ".*\"(.*)\".*" "\\1" version "${version_line}")
set_property (DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS include/FXTRAN/VERSION.h)

project (fxtran VERSION ${version} LANGUAGES C)

# Options

option (BUILD_SHARED_LIBS     "Build libfxtran as a shared library"                         ON)
option (FXTRAN_WITH_PERL      "Build the Perl module fxtran"                                ON)
option (FXTRAN_WITH_PYTHON    "Build the Python module fxtran"                              ON)
option (FXTRAN_WITH_MANPAGES  "Generate man pages (fxtran is run with -help-pod)"           ON)
option (FXTRAN_OBSTACK        "Allocate memory with the obstacks of src/obstack"            OFF)
option (FXTRAN_FUZZ           "Build the fuzzer of tests/fuzz (Clang is needed)"            OFF)

set (FXTRAN_PYTHON_INSTALL_DIR "" CACHE PATH "Install directory of the Python module (default: from the prefix)")
set (FXTRAN_PERL_INSTALL_DIR   "" CACHE PATH "Install directory of the Perl module (default: from the prefix)")

# Settings

set (CMAKE_POSITION_INDEPENDENT_CODE ON)

if (NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set (CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif ()

# Fuzzing: everything is compiled with the instrumentation of libFuzzer and with sanitizers

if (FXTRAN_FUZZ)
  if (NOT CMAKE_C_COMPILER_ID STREQUAL "Clang")
    message (FATAL_ERROR "FXTRAN_FUZZ needs Clang: -DCMAKE_C_COMPILER=clang")
  endif ()
  add_compile_options (-fsanitize=fuzzer-no-link,address,undefined -fno-sanitize-recover=undefined
                       -fsanitize-ignorelist=${CMAKE_SOURCE_DIR}/tests/fuzz/ignorelist.txt)
  add_link_options (-fsanitize=address,undefined)
endif ()

include (GNUInstallDirs)

set (CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set (CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set (CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# Installed files find libfxtran with a path relative to their directory, so that the prefix may be changed at
# installation (cmake --install <build> --prefix <prefix>). Nothing is needed in /usr.

function (fxtran_install_rpath target dir)
  if (CMAKE_INSTALL_PREFIX STREQUAL "/usr")
    return ()
  endif ()
  if (IS_ABSOLUTE ${dir} OR IS_ABSOLUTE ${CMAKE_INSTALL_LIBDIR})
    set (rpath ${CMAKE_INSTALL_FULL_LIBDIR})
  else ()
    file (RELATIVE_PATH path /${dir} /${CMAKE_INSTALL_LIBDIR})
    set (rpath "$ORIGIN/${path}")
  endif ()
  set_target_properties (${target} PROPERTIES INSTALL_RPATH "${rpath}")
endfunction ()

if (FXTRAN_WITH_PERL OR FXTRAN_WITH_MANPAGES)
  find_package (Perl REQUIRED)
  find_program (POD2MAN pod2man REQUIRED)
endif ()

# Subdirectories

include (CTest)

add_subdirectory (src)

if (FXTRAN_WITH_PERL)
  add_subdirectory (perl5)
endif ()

if (FXTRAN_WITH_PYTHON)
  add_subdirectory (python3)
endif ()

if (BUILD_TESTING)
  add_subdirectory (tests)
endif ()

# Headers and documentation

install (DIRECTORY include/FXTRAN DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install (DIRECTORY share/doc/fxtran DESTINATION ${CMAKE_INSTALL_DATADIR}/doc)
