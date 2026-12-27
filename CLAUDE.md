# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

**fxtran** is a Fortran source code parser written in C that converts Fortran source to XML-decorated output, enabling XPath queries and DOM manipulation. It supports round-tripping: recover original or modified source by stripping XML tags.

## Build Commands

```bash
# Build everything in build/ (C library, command, Perl and Python bindings, man pages)
cmake -S . -B build
cmake --build build -j

# C library and command only
cmake -S . -B build -DFXTRAN_WITH_PERL=OFF -DFXTRAN_WITH_PYTHON=OFF

# Debug build (no optimization)
cmake -S . -B build-debug -DCMAKE_BUILD_TYPE=Debug

# Tests (all, or some of them)
ctest --test-dir build -j8 --output-on-failure
ctest --test-dir build -R 'f95|roundtrip'

# Install
cmake --install build --prefix DIRECTORY
```

- Use without installation: `build/bin/fxtran`, `perl -Ibuild/perl5`, `PYTHONPATH=build/python3`
- The tests of the bindings (`perl5/t`, `python3/t`) are run by `ctest` when the modules they need are installed
- `python3/setup.py` is only for the wheels of PyPI, with the C sources compiled into the extension

## Architecture

### C Core (`src/`)
The main executable (`fxtran`) and shared library (`libfxtran.so.0`) are built from ~100 source files. Key modules:

- **FXTRAN_FREE / FXTRAN_FIXED** — Free-form (F2003+) and fixed-form (F77) Fortran parsers
- **FXTRAN_STMT** — Statement dispatching (132 statement types); `FXTRAN_STMT_TYPE` recognition, `FXTRAN_STMT_BLOCK` constructs, `FXTRAN_STMT_{DECL,UNIT,CTRL,EXEC,IO}` content of statements
- **FXTRAN_EXPR** — Expression parsing
- **FXTRAN_XML** — XML output generation (tag stack, context management, buffer handling)
- **FXTRAN_DIRECTIVE** — Code shared by all directives; `FXTRAN_OMP`, `FXTRAN_OMP_TARGET`, `FXTRAN_ACC` hold the tables and the specific clauses
- **FXTRAN_OPTS** — Command-line option parsing
- **FXTRAN_LOAD / FXTRAN_FBUFFER** — Source file loading and buffering
- **src/cpp/** — Embedded GCC C preprocessor (macro expansion, includes, directives)
- **src/obstack/** — Stack-based memory allocator

Public headers are in `include/FXTRAN/`.

### Language Bindings
- **perl5/** — XS extension wrapping the C library; depends on `XML::LibXML` and `XML::XPath::Parser`
- **python3/** — C extension module (`fxtran.c`) wrapping the C library

### Build System Notes
- `CMakeLists.txt` (options), `src/`, `perl5/`, `python3/` and `tests/CMakeLists.txt`; new files `src/FXTRAN_*.c` are found automatically
- `Release` (default) is `-O2 -g`, without `-DNDEBUG`
- The version is read from `include/FXTRAN/VERSION.h`
- Debian packaging: `packaging/debian/control` defines 6 packages (fxtran, libfxtran0, libfxtran-dev, libfxtran-perl, python3-fxtran, fxtran-doc), built with `dh --buildsystem=cmake` in Singularity containers (`scripts/singularity/README`)
