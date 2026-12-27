# Perl module fxtran, built without ExtUtils::MakeMaker

function (perl_config var key)
  execute_process (
    COMMAND ${PERL_EXECUTABLE} -MConfig -e "print \$Config{${key}}"
    OUTPUT_VARIABLE value
    RESULT_VARIABLE status
  )
  if (NOT status EQUAL 0)
    message (FATAL_ERROR "Cannot get ${key} from ${PERL_EXECUTABLE}")
  endif ()
  set (${var} "${value}" PARENT_SCOPE)
endfunction ()

perl_config (perl_archlib    archlibexp)
perl_config (perl_privlib    privlibexp)
perl_config (perl_ccflags    ccflags)
perl_config (perl_vendorarch installvendorarch)

if (NOT EXISTS ${perl_archlib}/CORE/perl.h)
  message (FATAL_ERROR "perl.h not found in ${perl_archlib}/CORE: install the development files of Perl "
                       "(Debian: libperl-dev), or use -DFXTRAN_WITH_PERL=OFF")
endif ()

find_program (XSUBPP xsubpp REQUIRED)

# Install in the vendor directory of Perl if the prefix is /usr, in <prefix>/<libdir>/perl5 otherwise (add it to
# PERL5LIB)

if (NOT FXTRAN_PERL_INSTALL_DIR STREQUAL "")
  set (perl_dir ${FXTRAN_PERL_INSTALL_DIR})
elseif (CMAKE_INSTALL_PREFIX STREQUAL "/usr")
  set (perl_dir ${perl_vendorarch})
else ()
  set (perl_dir ${CMAKE_INSTALL_LIBDIR}/perl5)
endif ()

# XSLoader compares the version with the one of fxtran.pm

file (STRINGS lib/fxtran.pm version_line REGEX "^our \\$VERSION = ")
string (REGEX REPLACE ".*'(.*)'.*" "\\1" perl_version "${version_line}")
set_property (DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS lib/fxtran.pm)

set (xs_c ${CMAKE_CURRENT_BINARY_DIR}/fxtran.c)

add_custom_command (
  OUTPUT  ${xs_c}
  COMMAND ${XSUBPP} -typemap ${perl_privlib}/ExtUtils/typemap -output ${xs_c} fxtran.xs
  DEPENDS fxtran.xs
  WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
  COMMENT "Generating fxtran.c from fxtran.xs"
  VERBATIM
)

add_library (perl_fxtran MODULE ${xs_c})

separate_arguments (perl_ccflags UNIX_COMMAND "${perl_ccflags}")

target_compile_options (perl_fxtran PRIVATE ${perl_ccflags})
target_compile_definitions (perl_fxtran PRIVATE VERSION="${perl_version}" XS_VERSION="${perl_version}")
target_include_directories (perl_fxtran PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${perl_archlib}/CORE)
target_link_libraries (perl_fxtran PRIVATE libfxtran)

# Build tree: perl -I<build>/perl5

set (perl_bin ${CMAKE_BINARY_DIR}/perl5)

set_target_properties (perl_fxtran PROPERTIES
  OUTPUT_NAME fxtran
  PREFIX ""
  LIBRARY_OUTPUT_DIRECTORY ${perl_bin}/auto/fxtran
)

file (GLOB_RECURSE modules RELATIVE ${CMAKE_CURRENT_SOURCE_DIR}/lib CONFIGURE_DEPENDS lib/*.pm)

foreach (module ${modules})
  configure_file (lib/${module} ${perl_bin}/${module} COPYONLY)
endforeach ()

fxtran_install_rpath (perl_fxtran ${perl_dir}/auto/fxtran)

install (TARGETS perl_fxtran LIBRARY DESTINATION ${perl_dir}/auto/fxtran)
install (DIRECTORY lib/ DESTINATION ${perl_dir} FILES_MATCHING PATTERN "*.pm")

# Man pages of the modules with a documentation; "::" is not possible in the name of a target

if (FXTRAN_WITH_MANPAGES)
  foreach (module fxtran fxtran/error)
    string (REPLACE "/" "__" file ${module})
    string (REPLACE "/" "::" name ${module})
    set (man3 ${CMAKE_BINARY_DIR}/share/man/man3/${file}.3pm)
    add_custom_command (
      OUTPUT  ${man3}
      COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_BINARY_DIR}/share/man/man3
      COMMAND ${POD2MAN} --section=3pm --name=${name} ${CMAKE_CURRENT_SOURCE_DIR}/lib/${module}.pm ${man3}
      DEPENDS lib/${module}.pm
      COMMENT "Generating man page ${name}.3pm"
      VERBATIM
    )
    add_custom_target (man-perl-${file} ALL DEPENDS ${man3})
    install (FILES ${man3} DESTINATION ${CMAKE_INSTALL_MANDIR}/man3 RENAME ${name}.3pm)
  endforeach ()
endif ()
