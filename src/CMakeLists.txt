# libfxtran and the fxtran command

file (GLOB sources CONFIGURE_DEPENDS FXTRAN_*.c cpp/*.c obstack/*.c)

add_library (libfxtran ${sources})

set_target_properties (libfxtran PROPERTIES
  OUTPUT_NAME fxtran
  SOVERSION   0
)

target_include_directories (libfxtran
  PUBLIC  ${CMAKE_SOURCE_DIR}/include
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} cpp obstack
)

target_compile_definitions (libfxtran PRIVATE HAVE_CONFIG_H $<$<NOT:$<BOOL:${FXTRAN_OBSTACK}>>:NO_OBSTACK>)
target_compile_options (libfxtran PRIVATE -Wall -fsigned-char)

add_executable (fxtran fxtran.c)
target_link_libraries (fxtran PRIVATE libfxtran)
fxtran_install_rpath (fxtran ${CMAKE_INSTALL_BINDIR})

install (TARGETS fxtran libfxtran
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
  ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

# Man page; it is not compressed

if (FXTRAN_WITH_MANPAGES)
  set (man1 ${CMAKE_BINARY_DIR}/share/man/man1/fxtran.1)
  add_custom_command (
    OUTPUT  ${man1}
    COMMAND ${CMAKE_COMMAND} -DPROGRAM=$<TARGET_FILE:fxtran> -DPOD2MAN=${POD2MAN} -DOUTPUT=${man1}
            -P ${CMAKE_SOURCE_DIR}/cmake/ManPage.cmake
    DEPENDS fxtran ${CMAKE_SOURCE_DIR}/cmake/ManPage.cmake
    COMMENT "Generating man page fxtran.1"
    VERBATIM
  )
  add_custom_target (man-fxtran ALL DEPENDS ${man1})
  install (FILES ${man1} DESTINATION ${CMAKE_INSTALL_MANDIR}/man1)
endif ()
