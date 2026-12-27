# Python module fxtran, on the extension _fxtran, which uses libfxtran. The wheels of PyPI are built by setup.py, with
# the C sources compiled into the extension.

find_package (Python3 REQUIRED COMPONENTS Interpreter Development.Module)

# Install in the directory of Python if the prefix is /usr, in <prefix>/<libdir>/pythonX.Y/site-packages otherwise (add
# it to PYTHONPATH)

if (NOT FXTRAN_PYTHON_INSTALL_DIR STREQUAL "")
  set (python_dir ${FXTRAN_PYTHON_INSTALL_DIR})
elseif (CMAKE_INSTALL_PREFIX STREQUAL "/usr")
  set (python_dir ${Python3_SITEARCH})
else ()
  set (python_dir ${CMAKE_INSTALL_LIBDIR}/python${Python3_VERSION_MAJOR}.${Python3_VERSION_MINOR}/site-packages)
endif ()

Python3_add_library (python_fxtran MODULE WITH_SOABI fxtran.c)
target_link_libraries (python_fxtran PRIVATE libfxtran)

# Build tree: PYTHONPATH=<build>/python3

set (python_bin ${CMAKE_BINARY_DIR}/python3)

set_target_properties (python_fxtran PROPERTIES
  OUTPUT_NAME _fxtran
  LIBRARY_OUTPUT_DIRECTORY ${python_bin}
)

file (GLOB modules RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} CONFIGURE_DEPENDS fxtran/*.py)

foreach (module ${modules})
  configure_file (${module} ${python_bin}/${module} COPYONLY)
endforeach ()

fxtran_install_rpath (python_fxtran ${python_dir})

install (TARGETS python_fxtran LIBRARY DESTINATION ${python_dir})
install (FILES ${modules} DESTINATION ${python_dir}/fxtran)
