# fxtran — Technical Architecture

## Table of Contents

1. [Overview](#overview)
2. [Repository Layout](#repository-layout)
3. [Build System](#build-system)
4. [Processing Pipeline](#processing-pipeline)
5. [Source Loading and Preprocessing](#source-loading-and-preprocessing)
6. [Character Classification](#character-classification)
7. [Free-form and Fixed-form Parsers](#free-form-and-fixed-form-parsers)
8. [Directive Handling](#directive-handling)
9. [Statement Parsing](#statement-parsing)
10. [Expression Parsing](#expression-parsing)
11. [XML Output System](#xml-output-system)
12. [Key Data Structures](#key-data-structures)
13. [Error Handling](#error-handling)
14. [Language Bindings](#language-bindings)
15. [Command-line Interface](#command-line-interface)

---

## Overview

**fxtran** is a Fortran source code parser written in C. It converts Fortran source files
(both free-form and fixed-form) into an XML-decorated representation, enabling the use of
standard XML tools — XPath queries, XSLT transforms, and DOM manipulation — on Fortran
code. The transformation is fully reversible: stripping all XML tags from the output
recovers the original source exactly, unchanged character by character (round-tripping).

The tool supports:

- Fortran 77 through Fortran 2018
- Free-form (F90+) and fixed-form (F77) source
- OpenMP, OpenACC, and OpenMP Target offloading directives
- C preprocessor directives (`#include`, `#define`, conditional compilation)
- User-defined sentinel directives
- A C library (`libfxtran`) with Perl XS and Python 3 extension bindings

---

## Repository Layout

```
fxtran/
├── src/                        C core: parser, XML generator, directives
│   ├── cpp/                    Embedded GCC cpplib (C preprocessor)
│   ├── obstack/                Stack-based memory allocator
│   ├── fxtran.c                main() entry point (14 lines)
│   ├── FXTRAN_RUN.c            Top-level pipeline orchestration
│   ├── FXTRAN_FREE.c           Free-form tokenizer
│   ├── FXTRAN_FIXED.c          Fixed-form tokenizer
│   ├── FXTRAN_STMT.c           Statements: tables, dispatch, recovery after an error
│   ├── FXTRAN_STMT_*.c         Statements: recognition, constructs, content (see Statement Parsing)
│   ├── FXTRAN_EXPR.c           Expression parser (~1200 lines)
│   ├── FXTRAN_XML.c            XML output engine
│   ├── FXTRAN_OMP.c            OpenMP: tables and clauses
│   ├── FXTRAN_OMP_TARGET.c     OpenMP Target: tables and clauses
│   ├── FXTRAN_ACC.c            OpenACC: tables and clauses
│   ├── FXTRAN_DIRECTIVE.c      Code shared by all directives, directives of the user (-directive)
│   ├── FXTRAN_OPTS.c           Command-line option parsing
│   ├── FXTRAN_LOAD.c           File loading and CPP dispatch
│   ├── FXTRAN_NAMELIST.c       Fortran NAMELIST parser
│   ├── FXTRAN_MISC.c           Utilities (eat_word, str_at_level, …)
│   ├── FXTRAN_FILE.c           Source file tracking for #include
│   ├── FXTRAN_CPP_INTF.c       Interface to the embedded preprocessor
│   ├── FXTRAN_ALPHA.h          XML tag name string table (macro-generated)
│   ├── FXTRAN_CHARINFO.h       FXTRAN_char_info struct definition
│   ├── FXTRAN_MASK.h           Character mask constants
│   ├── FXTRAN_INTRINSIC.h      Fortran intrinsic function table
│   └── FXTRAN_XML.h            XML macro API (XST, XET, XAD, …)
├── include/FXTRAN/
│   ├── RUN.h                   Public C API (FXTRAN_RUN, FXTRAN_RUN_error)
│   └── VERSION.h               Version of fxtran
├── perl5/
│   ├── fxtran.xs               Perl XS wrapper
│   ├── t/                      Perl test suite (Test::More)
│   └── …
├── python3/
│   ├── fxtran.c                Python 3 C extension (_fxtran)
│   ├── fxtran/                 Python package: run(), DOM layer (optional)
│   ├── t/                      Python test suite (pytest)
│   └── …
├── tests/                      Tests of the C core
├── packaging/debian/           Debian packaging
├── scripts/singularity/        Build and test the Debian packages in containers
├── cmake/                      CMake script for the man page
└── CMakeLists.txt              Build; also in src/, perl5/, python3/ and tests/
```

---

## Build System

fxtran is built with CMake (3.18 or later), in a separate directory:

```sh
cmake -S . -B build
cmake --build build -j
ctest --test-dir build -j8 --output-on-failure
cmake --install build --prefix DIRECTORY
```

| Option | Default | Effect |
|--------|---------|--------|
| `FXTRAN_WITH_PERL` | `ON` | Build the Perl module (the development files of Perl are needed) |
| `FXTRAN_WITH_PYTHON` | `ON` | Build the Python 3 module (the development files of Python are needed) |
| `FXTRAN_WITH_MANPAGES` | `ON` | Generate the man pages |
| `BUILD_SHARED_LIBS` | `ON` | With `OFF`, `libfxtran` is linked into the executable and the modules |
| `BUILD_TESTING` | `ON` | Prepare the tests |
| `FXTRAN_FUZZ` | `OFF` | Build the fuzzer, with sanitizers (Clang is needed) |
| `FXTRAN_OBSTACK` | `OFF` | Use the allocator of `src/obstack` instead of `malloc` |
| `CMAKE_BUILD_TYPE` | `Release` | `Release` is `-O2 -g`; `Debug` is not optimised |
| `FXTRAN_PERL_INSTALL_DIR`, `FXTRAN_PYTHON_INSTALL_DIR` | | Installation directories of the modules |

The build directory can be used without installation: `build/bin/fxtran`, `perl -Ibuild/perl5`, `PYTHONPATH=build/python3`.

If the prefix is `/usr`, the modules are installed in the directories of Perl and Python. Otherwise, they are in
`<prefix>/lib/perl5` (add it to `PERL5LIB`) and `<prefix>/lib/pythonX.Y/site-packages` (add it to `PYTHONPATH`).

The Debian packages are built and tested in Singularity containers: see `scripts/singularity/README`.

`python3/setup.py` is only used for the wheels of PyPI: the C sources are compiled into the Python extension.

### Tests

`ctest` runs the suites of `tests/`, and those of `perl5/t` and `python3/t` if the modules they need (`XML::LibXML` and
`XML::XPath::Parser`; `pytest`, `xml_libxml` and `xpath_parser`) are installed; `cmake` prints a message otherwise. Select
tests with `-R`, for instance `ctest --test-dir build -R roundtrip`. The makefiles of the directories of `tests/` can also be
used directly, for instance `make -C tests/f95`; they use `build/bin/fxtran`, or `FXTRAN=path/to/fxtran`.

| Directory | Test |
|-----------|------|
| `f77`, `f95`, `f03`, `f23`, `OpenMP`, `OpenMPTarget`, `OpenACC` | Compare the XML with the references in `xml/` (`tests/compare.mk`) |
| `statements` | The same, for the statements which are not in the other directories; `types.sh` checks that each type of `FXTRAN_statement_list` is in the references |
| `roundtrip` | Recover the source from the XML of all these files, with several sets of options; no reference is needed (`roundtrip.pl`); included files are compared too (`include/`) |
| `robustness` | Command line, unusual input, errors, encoding |
| `threads` | Parse in several threads |
| `fuzz` | Read again the inputs which caused a problem (`inputs/`); `fuzz.sh` looks for new ones, see below |

- To add a test, add a source file, then run `make reference` in its directory and check the new XML.
- To add a type of statement, add it to a source file too: `tests/statements` fails when a type is not in any reference.
- When a difference is wanted, run `make reference` and look at it with `git diff`.
- To check the round trip on other files, run `make FILES="FILE|DIRECTORY ..."` in `tests/roundtrip`.
- Files which are not supported or not valid are listed in `REJECTED` (makefile of the directory): `fxtran` must stop with an
  error. The test fails when such a file is parsed, so that it is removed from the list and gets a reference.

### Fuzzing

`tests/fuzz/fuzz.sh` looks for inputs which crash fxtran. It uses libFuzzer, which comes with Clang: the files of `tests/` are
changed at random, and the changes which reach new parts of the code are kept and changed again. Memory errors and undefined
behaviour are found by the sanitizers. The fuzz target (`fuzz.c`) also checks that the source code is recovered from the
XML, and that `-keep-going` does not change the result when there is no error.

```sh
cmake -S . -B build-fuzz -DFXTRAN_FUZZ=ON -DCMAKE_C_COMPILER=clang
cmake --build build-fuzz -j --target fuzz
tests/fuzz/fuzz.sh build-fuzz                  # 60 seconds for each mode
tests/fuzz/fuzz.sh build-fuzz 3600 free cpp    # one hour, for these modes
RUNS=10000 tests/fuzz/fuzz.sh build-fuzz       # 10000 inputs for each mode, always the same ones
```

A mode is a set of options of fxtran: `free`, `fixed`, `tags`, `openmp`, `openmptarget`, `cpp`, `namelist`. When there is a problem,
the script prints the input, and the commands to make it smaller and to read it again. Once the problem is corrected, add
the small input to `tests/fuzz/inputs/MODE`: `ctest` reads these files again (Clang is not needed), and `fuzz.sh` starts from them too.

The inputs are random: two runs may find different problems, but a problem which was found can always be read again. With
`RUNS`, the inputs are the same for a given version of fxtran and of Clang (`SEED=n` changes them): this is done at each push,
and a longer random run is made every week (`.github/workflows/fuzz.yml`).

The inputs found are kept in `build-fuzz/fuzz` for the next run. A run without any problem does not prove that there is none.

### Object Files (C Core)

The core library is built from roughly 30 C translation units, and from those of the two
sub-directories `cpp/` and `obstack/`. The main objects are:

```
FXTRAN_RUN.o   FXTRAN_FREE.o    FXTRAN_FIXED.o
FXTRAN_STMT.o  FXTRAN_EXPR.o    FXTRAN_XML.o
FXTRAN_STMT_{TYPE,BLOCK,UTIL,DECL,UNIT,CTRL,EXEC,IO}.o
FXTRAN_OMP.o   FXTRAN_OMP_TARGET.o  FXTRAN_ACC.o  FXTRAN_DIRECTIVE.o
FXTRAN_OPTS.o  FXTRAN_LOAD.o    FXTRAN_CPP_INTF.o
FXTRAN_MISC.o  FXTRAN_FILE.o    FXTRAN_FILE_FUNC.o
FXTRAN_FBUFFER.o  FXTRAN_NAMELIST.o  FXTRAN_XCP.o
FXTRAN_BBT.o   FXTRAN_CHARINFO.o  FXTRAN_ERROR.o
```

---

## Processing Pipeline

```
 ┌───────────┐     ┌──────────────────────────────┐     ┌──────────────┐
 │  fxtran   │────▶│         FXTRAN_RUN()         │────▶│ XML string   │
 │  (main)   │     │         FXTRAN_RUN.c         │     │  output      │
 └───────────┘     └──────────────────────────────┘     └──────────────┘
                                  │
                   ┌──────────────┼──────────────────────────┐
                   ▼              ▼                          ▼
            Parse options    Load source                Emit XML header
            FXTRAN_OPTS.c   FXTRAN_LOAD.c               <object …>
                   │              │
                   │    ┌─────────┴──────────┐
                   │    ▼                    ▼
                   │  With CPP          Without CPP
                   │  FXTRAN_load_cpp()  FXTRAN_load_nocpp()
                   │    │                    │
                   │    └─────────┬──────────┘
                   │              ▼
                   │    text[] + FXTRAN_char_info ci[]
                   │              │
                   │    ┌─────────┴──────────┐
                   │    ▼                    ▼
                   │  FREE form          FIXED form
                   │  FXTRAN_FREE_decode  FXTRAN_FIXED_decode
                   │    │                    │
                   │    └─────────┬──────────┘
                   │              ▼
                   │    Statement loop → FXTRAN_stmt()
                   │              │
                   │    ┌─────────┴──────────┐
                   │    ▼                    ▼
                   │  Directive?         Regular stmt?
                   │  FXTRAN_dump_omp/   FXTRAN_stmt()
                   │  FXTRAN_dump_acc/   FXTRAN_STMT.c
                   │  FXTRAN_dump_omptd
                   │              │
                   └──────────────▼
                              </object>
```

`FXTRAN_RUN()` is the single public entry point for both the standalone binary and
the language bindings:

```c
/* include/FXTRAN/RUN.h */
int FXTRAN_RUN(int    argc,   /* number of arguments          */
               char * argv[], /* arguments (options + source) */
               char * Text,   /* in-memory source, or NULL    */
               char ** Xml,   /* output XML (caller-allocated) */
               char ** Err);  /* error message, or NULL       */
```

---

## Source Loading and Preprocessing

### Without the C Preprocessor (`FXTRAN_load_nocpp`)

The source file is read into a dynamically growing `FXTRAN_FBUFFER`. Carriage
returns (`\r`) are removed. Tabs are kept, in both forms: they are written as
`&#009;` in the XML, so that the source code can be recovered. With
`-strip-spaces` (hence `-strip` and `-canonic`), they are removed like spaces,
except in strings and in preprocessor lines.

### With the Embedded GCC Preprocessor (`FXTRAN_load_cpp`)

fxtran bundles a copy of GCC's `cpplib` (under `src/cpp/`). The interface layer
`FXTRAN_CPP_INTF.c` drives it via a callback:

```c
int FXTRAN_cpp_intf(
    const char * filename,
    FXTRAN_file ** root,          /* file-inclusion tree (out) */
    FXTRAN_cpp2loc ** c2l,        /* CPP output → source map   */
    FXTRAN_opts * opts,
    void * obj,
    void (*append)(void*, char*, int)  /* callback: consume output */
);
```

The `append` callback accumulates the preprocessed text in the same
`FXTRAN_FBUFFER`. A `FXTRAN_cpp2loc` array records the mapping from each byte
of preprocessed output back to its original file and line, enabling
source-accurate error messages and `<file>` element boundaries in the XML even
after macro expansion.

---

## Character Classification

### The `FXTRAN_char_info` Array

After loading, fxtran allocates an array of `FXTRAN_char_info` structures with
one entry per character in the source text:

```c
/* src/FXTRAN_CHARINFO.h */
typedef struct FXTRAN_char_info {
    int  parens;   /* parenthesis nesting depth                    */
    int  dots;     /* number of dots seen (for decimal-point logic) */
    char mask;     /* character classification (see below)         */
    int  column;   /* column position in line                      */
    int  line;     /* line number                                  */
    int  rank;     /* context rank (expression hierarchy)         */
    int  offset;   /* byte offset in output buffer                */
} FXTRAN_char_info;
```

This parallel array is threaded through every parsing function alongside the raw
`text` pointer. It decouples semantic context (what a character *is*) from its
byte value (what a character *says*), which is central to how fxtran handles
directives, strings, and comments without ambiguity.

### Mask Values (`src/FXTRAN_MASK.h`)

| Constant | Value | Meaning |
|----------|-------|---------|
| `FXTRAN_NON` | `'\0'` | Unclassified |
| `FXTRAN_COD` | `'x'` | Regular Fortran code |
| `FXTRAN_STR` | `'"'` | Inside a character string |
| `FXTRAN_COM` | `'!'` | Comment text |
| `FXTRAN_CPP` | `'#'` | C preprocessor directive |
| `FXTRAN_LAB` | `'L'` | Statement label |
| `FXTRAN_SMC` | `';'` | Semicolon separator |
| `FXTRAN_SPC` | `' '` | Insignificant whitespace |
| `FXTRAN_OMD` | `'$'` | OpenMP directive sentinel (`!$OMP`) |
| `FXTRAN_OMC` | `'~'` | OpenMP code (continuation line) |
| `FXTRAN_ACC` | `'A'` | OpenACC directive sentinel (`!$ACC`) |
| `FXTRAN_OTD` | `'O'` | OpenMP Target directive sentinel |
| `FXTRAN_DDD` | `'D'` | Custom directive sentinel |
| `FXTRAN_CO1` | `'&'` | Free-form continuation (end of line) |
| `FXTRAN_CO2` | `'>'` | Free-form continuation (beginning of line) |
| `FXTRAN_MAL` | `'M'` | Fixed-form left margin (cols 1–6) |
| `FXTRAN_MAR` | `'R'` | Fixed-form right margin (col 73+) |
| `FXTRAN_ZER` | `'0'` | Fixed-form label-zero column |
| `FXTRAN_NAM` | `'n'` | Identifier name |
| `FXTRAN_OPR` | `'+'` | Operator |
| `FXTRAN_LIT` | `'8'` | Numeric literal |
| `FXTRAN_BOZ` | `'Z'` | Binary / octal / hex literal |
| `FXTRAN_KWD` | `'_'` | Keyword |
| `FXTRAN_CPT` | `'%'` | Derived-type component selector |
| `FXTRAN_OPT` | `'@'` | Optional directive |

---

## Free-form and Fixed-form Parsers

### Free-form (`FXTRAN_FREE.c`)

`FXTRAN_FREE_decode()` performs a single left-to-right scan over the source
text, maintaining a small set of boolean state flags:

| Flag | Meaning |
|------|---------|
| `q` | Inside a string literal (set to `'` or `"`) |
| `Q` | Continuing a string across a continuation line |
| `C` | Inside a comment (reset at `\n`) |
| `S` | Only whitespace seen since start of line (used to detect directive sentinels) |
| `OMP` | Current line is an OpenMP directive |
| `ACC` | Current line is an OpenACC directive |
| `OTD` | Current line is an OpenMP Target directive |
| `DDD` | Current line is a custom directive |

At each `!` character that appears at the start of a line (after whitespace), the
scanner looks ahead for `$OMP`, `$ACC`, or a user-defined sentinel and delegates
to the corresponding `FXTRAN_handle_*` function to classify the entire directive
(see [Directive Handling](#directive-handling)).

After the scan the `ci[]` array is fully populated. `FXTRAN_FREE_decode()` then
calls `FXTRAN_str_decode()` to iterate over statements and generate XML.

### Fixed-form (`FXTRAN_FIXED.c`)

`FXTRAN_FIXED_decode()` follows the same pattern but applies the fixed-form
column rules:

- Columns 1–5: statement label (`FXTRAN_LAB` / `FXTRAN_MAL`)
- Column 6: continuation marker (`FXTRAN_CO1`)
- Columns 7–72: code (`FXTRAN_COD`)
- Columns 73+: right-margin noise (`FXTRAN_MAR`)

A tab in columns 1–6 leads to column 7. If it is followed by a digit from 1 to 9 and
there is nothing but blanks before it, this digit is a continuation marker (DEC tab
format, as gfortran does). After column 6, a tab counts for one character.

---

## Directive Handling

A *language* of directives is described by a structure `FXTRAN_directive_lang`
(`FXTRAN_DIRECTIVE.h`): name, sentinel, mask, table of directives, table of clauses.

| Language | Option | Description | Mask of the sentinel |
|----------|--------|-------------|----------------------|
| OpenMP | `-openmp` | `FXTRAN_OMP.c` | `FXTRAN_OMD`; `FXTRAN_OMC` for `!$` (conditional compilation) |
| OpenMP Target | `-openmp-target` | `FXTRAN_OMP_TARGET.c` | `FXTRAN_OTD` |
| OpenACC | `-openacc` | `FXTRAN_ACC.c` | `FXTRAN_ACC` |
| Directives of the user | `-directive STR` | `custom_lang` in `FXTRAN_DIRECTIVE.c`; no tables, the content is not parsed | `FXTRAN_DDD` |

`FXTRAN_DIRECTIVE.c` holds the code shared by all of them:

1. **Detection** — `FXTRAN_handle_sentinel()` is called for each `!` by the tokenizers of
   both source forms. It sets the masks of the sentinel and returns its length. The case of
   the sentinel is ignored. It is followed by a blank; in the continuation of a directive, `&`
   is accepted too (any character in fixed form, where it is in column 6).
2. **Check** — `FXTRAN_check_directive()` gives the language of a statement, or `NULL`, and
   raises an error if a continuation line has another sentinel.
3. **Parsing** — `FXTRAN_dump_directive()` looks for the directive in the table and emits it.
   What follows the keyword is read by the function of the table, usually
   `FXTRAN_directive_clauses()`, which reads clauses until the end of the directive.

### Tables

```c
static const FXTRAN_directive directives[] =
{
  D (ENDPARALLELDO, _S(END) H _S(PARALLEL) H _S(DO), CLAUSES),   /* <end-parallel-do-openmp> */
  D (FLUSH,         _S(FLUSH),                       omp_flush),
  ...

static const FXTRAN_clause clauses[] =
{
  C (NOWAIT,        FXTRAN_clause_expr,              NULL),      /* the argument may be missing */
  C (NUM_THREADS,   FXTRAN_clause_expr,              NULL),
  ...
```

`H` is `"-"` and `_S(X)` is the string defined in `FXTRAN_ALPHA.h` for `X`. The longest
keyword wins, so the order of the lines does not matter.

The function of a clause reads what follows the keyword and returns the number of characters
it has read; the tags `<clause>` and `<N>` are emitted by `FXTRAN_directive_clauses()`. The
common forms are in `FXTRAN_DIRECTIVE.c`: expression (`FXTRAN_clause_expr`), word
(`FXTRAN_clause_type`), type and chunk (`FXTRAN_clause_schedule`), names and common blocks
(`FXTRAN_directive_names`), expressions (`FXTRAN_directive_exprs`), modifiers before a colon
(`FXTRAN_directive_prefixes`), operator of a reduction (`FXTRAN_directive_operator`). The other
ones are in the file of their language.

If the field `next` of a language is not `NULL`, the tables of this other language are searched too.
`FXTRAN_OMP.c` holds only what is not written in the same way with `-openmp` and with `-openmp-target`;
all the rest, OpenMP 5.2 and 6.0 included, is in `FXTRAN_OMP_TARGET.c` and is known by both options.

`FXTRAN_directive_nested()` parses a directive (or clauses) inside the parentheses of a clause:
`metadirective when (... : parallel do)`, `apply (reverse)`, `absent (task)`.

To add a directive or a clause, add a line in the table, and a function if its arguments have a
new form. New words go in `FXTRAN_ALPHA.pl`, which writes `FXTRAN_ALPHA.h`. To add a language, write its description, declare it
in `FXTRAN_DIRECTIVE.h` and add it to `langs[]` in `FXTRAN_DIRECTIVE.c`.

---

## Statement Parsing

### Source Files

| File | Content |
|------|---------|
| `FXTRAN_STMT.h` | Statement list, construct stack, functions used by the other modules |
| `FXTRAN_STMT.c` | Tables, `stmt_as_str()`, dispatcher `FXTRAN_stmt()`, `-keep-going` |
| `FXTRAN_STMT_TYPE.c` | Recognition: `get_FXTRAN_stmt_type()` |
| `FXTRAN_STMT_BLOCK.c` | Construct stack, `stmt_block_handle()` |
| `FXTRAN_STMT_UTIL.c` | Syntax shared by several statements: names, lists, arguments, types, attributes, entities |
| `FXTRAN_STMT_DECL.c` | Emitters: declarations |
| `FXTRAN_STMT_UNIT.c` | Emitters: program units, interfaces, `USE`, `IMPORT` |
| `FXTRAN_STMT_CTRL.c` | Emitters: `IF`, `DO`, `WHERE`, `SELECT`, `BLOCK` and other constructs |
| `FXTRAN_STMT_EXEC.c` | Emitters: assignment, `CALL`, `ALLOCATE`, `GOTO`, `STOP`, images |
| `FXTRAN_STMT_IO.c` | Emitters: input and output |
| `FXTRAN_STMT_PRIV.h` | What the files above share; not to be included by other modules |

`FXTRAN_STMT_PRIV.h` declares one emitter for each statement of the list, so an emitter can be
in any of these files; if it is missing, the library cannot be linked. The symbols declared there are not
exported by the library.

To add a statement: add it to `FXTRAN_statement_list` (`FXTRAN_STMT.h`) with its keyword, and to `stmt_as_str()`,
write its emitter with `def_extra_proto (NAME)`, and, if it opens or closes a construct, extend
`stmt_block_handle()`. `get_FXTRAN_stmt_type()` is changed only if the keyword is not enough (`BY_CODE`).

### Statement Type Table

`FXTRAN_STMT.h` defines 132 Fortran statement types through a single
`FXTRAN_statement_list` macro:

```c
#define FXTRAN_statement_list(macro) \
  macro (ASSIGNMENT,   1, 77,  0, BY_CODE) \
  macro (IF,           1, 77,  0, BY_CODE) \
  macro (ALLOCATE,     1, 90,  0, KEYWORD ("ALLOCATE")) \
  macro (BLOCK,        1,  8,  0, WHOLE ("BLOCK")) \
  macro (CLASSIS,      1,  3,  0, KEYWORD ("CLASSIS(") KEYWORD ("CLASSDEFAULT")) \
  macro (PROGRAM,      0, 77,  0, UNIT ("PROGRAM")) \
  …
```

The five arguments per statement are: name, whether it is executable (1) or
declarative (0), the Fortran standard that introduced it, whether it is
an attribute statement, and how it is recognised:

| Recognition | Meaning |
|-------------|---------|
| `KEYWORD ("…")` | The statement begins with this keyword |
| `WHOLE ("…")` | This keyword is the whole statement |
| `UNIT ("…")` | The statement begins with this keyword, only where a program unit is expected |
| `BY_CODE` | The first word is not enough: special code in `get_FXTRAN_stmt_type()` |

Keywords are written as in the normalised text: upper case, without blanks. A statement may have several of them.

The macro is instantiated several times to build parallel tables:

| Table | Type | Purpose |
|-------|------|---------|
| `FXTRAN_stmt_exec[]` | `char` | 1 = executable, 0 = declarative |
| `FXTRAN_stmt_attr[]` | `char` | non-zero = attribute statement |
| `FXTRAN_stmt_std[]`  | `int`  | Year of standard (1977, 1990, 2003 …) |
| `FXTRAN_stmt_name[]` | `const char *` | Statement name string |

The XML tag name for each statement type is produced by `stmt_as_str()`, which
maps each `FXTRAN_stmt_type` enum value to a hyphenated string built from the
`FXTRAN_ALPHA.h` macros, e.g. `FXTRAN_POINTERASSIGNMENT` →
`"pointer-assignment-stmt"`.

### Statement Identification (`get_FXTRAN_stmt_type`)

`get_FXTRAN_stmt_type()` identifies the statement type from the normalised text
(whitespace removed, case-folded). It proceeds in three tiers:

**Tier 1 — fast structural checks (at parenthesis level 0).**
Before looking at keywords, the function searches for `=`, `=>`, or `:` at
nesting level 0:

- `=>` at level 0 → `POINTER_ASSIGNMENT` (unless after `IF(…)`, `WHERE(…)`,
  `FORALL(…)`)
- `=` at level 0 → `ASSIGNMENT` (same caveat)
- `word:` at level 0 → named construct label; recurse on the suffix

**Tier 2 — program-unit and interface context.**
When a program unit is expected (after `CONTAINS`, or at the top level), the
function calls `grok_fs()` to recognise `FUNCTION` / `SUBROUTINE` headers
(including prefix keywords like `PURE`, `ELEMENTAL`, `RECURSIVE`). Inside an
`INTERFACE` block, `MODULE PROCEDURE` is handled separately.

**Tier 3 — keywords.**
`stmt_keyword()` compares the text with the keywords of `FXTRAN_statement_list`. The tests are generated by the C
preprocessor from the last column of the table. The longest keyword which matches is taken (`IMPLICITNONE`, not
`IMPLICIT`), so the order of the table does not matter. `unit_keyword()` does the same for `UNIT` keywords in tier 2.

The statements marked `BY_CODE` are recognised by hand-written code:

- `ELSEWHERE` in a `WHERE` construct and Cray pointers, before the keywords, because they begin with the keyword of
  another statement (`ELSE`, `POINTER`);
- `IF`, `DO`, `WHERE`, `FORALL` and `GOTO`, which have several forms (`DO 10` or `DO`, `WHERE (…)` alone or followed by an assignment);
- `END` alone and `END SELECT`, whose type depends on the current program unit or construct.

When no type is identified, the statement is tagged `<broken-stmt>` and parsing
continues (best-effort mode).

### Construct Stack

Nested constructs (`DO`, `IF`, `SELECT CASE`, etc.) are tracked by
`FXTRAN_stmt_stack`:

```c
typedef struct FXTRAN_stmt_stack {
    int  lev;                           /* current nesting level   */
    int  broken;                        /* error flag              */
    FXTRAN_stmt_stack_state state[1024];
} FXTRAN_stmt_stack;

typedef struct FXTRAN_stmt_stack_state {
    FXTRAN_stmt_type type;              /* construct type          */
    int  seen_contains;                 /* CONTAINS encountered    */
    int  do_label;                      /* label for labelled DO   */
    int  nstmt;                         /* statements in construct */
} FXTRAN_stmt_stack_state;
```

`stmt_block_handle()` is called for every statement and manages the stack:

- Opening statements (`DO`, `IF … THEN`, `SELECT CASE`, `TYPE`, `MODULE`, …)
  push a new entry with `FXTRAN_stmt_stack_incr()`.
- `CONTAINS` sets the `seen_contains` flag on the current entry; this switches
  the context from specification to internal subprogram mode.
- Closing statements (`END DO`, `END IF`, …) pop the stack with
  `FXTRAN_stmt_stack_decr()` after validating that the type matches.
- A mismatch sets the `broken` flag and throws via `FXTRAN_stmt_stack_break()`,
  which unwinds to the `setjmp` recovery point.

When `-construct-tag` is active, `stmt_block_handle` additionally emits
`<do-construct>`, `<if-construct>`, `<select-case-construct>` wrapper elements
around the statements they enclose, by inserting open/close tags via the
`xml_tu` structure (a pair of pending tag arrays that are flushed before and
after the statement tag).

### Statement Dispatcher and Emitters

`FXTRAN_stmt()` is the central dispatch function. For each statement it:

1. Checks for OMP / ACC / OpenMP-Target / custom directive flags set by the
   tokenizer; if present, delegates to `FXTRAN_dump_ompd()`,
   `FXTRAN_dump_accd()`, etc.
2. Otherwise calls `get_FXTRAN_stmt_type()` to identify the type.
3. Calls `stmt_block_handle()` to update the construct stack and emit any
   wrapping construct tags.
4. Opens the statement XML element: `FXTRAN_xml_start_tag(stmt_as_str(type), …)`.
5. Dispatches to the type-specific emitter via a macro-generated switch:
   ```c
   switch (type) {
   #define macro_cextra(t,x,nn,isatt) \
     case FXTRAN_##t: stmt_##t##_extra(text1, ci1, stack, ctx); break;
     FXTRAN_statement_list(macro_cextra)
   }
   ```
   Each `stmt_XXX_extra()` function reads the statement-specific syntax,
   calling `FXTRAN_expr()` for sub-expressions and the XML macros to emit tags.
6. Closes the statement element.

The two-function split (`get_FXTRAN_stmt_type` + `stmt_XXX_extra`) keeps
identification logic separate from XML-generation logic.

### Type Declarations and Attribute Statements

Type declaration statements (`INTEGER`, `REAL`, `CHARACTER`, `TYPE(…)`,
`CLASS(…)`, …) are all mapped to the single `FXTRAN_TYPEDECL` type. The
`stmt_TYPEDECL_extra()` emitter handles the full attribute list (`::`
separator, `INTENT`, `DIMENSION`, `POINTER`, `ALLOCATABLE`, `SAVE`, …) and the
entity list, including initialisation expressions.

Attribute-only statements (`ALLOCATABLE`, `POINTER`, `TARGET`, `VOLATILE`, …)
are identified by the `isatt` column in `FXTRAN_statement_list` and share a
common emitter pattern.

### I/O Statements

`READ`, `WRITE`, `PRINT`, `OPEN`, `CLOSE`, `INQUIRE`, `FLUSH`, `WAIT`,
`BACKSPACE`, `ENDFILE`, `REWIND` all use a common helper,
`stmt_actual_args()`, parameterised by a `stmt_actual_args_parms` struct that
specifies the list element tag name, whether type specifiers are allowed, and
whether `*` is a valid argument. This allows I/O control specifiers
(`UNIT=`, `FMT=`, `IOSTAT=`, `IOMSG=`, `ADVANCE=`, …) to be emitted with
their correct XML element names without duplicating the list-walking code.

---

## Expression Parsing

### Overview

`FXTRAN_expr()` in `FXTRAN_EXPR.c` is the single public entry point for
expression parsing. Rather than a classic recursive-descent parser with
one function per precedence level, it works in two phases:

1. **Operator scan** — a flat left-to-right scan over the expression text at
   the current parenthesis nesting level, collecting alternating
   operand/operator segments into parallel arrays `K1[]`, `K2[]`, `OP[]`.
2. **Tree construction** — `FXTRAN_expr0` / `FXTRAN_expr1` build the operator
   tree bottom-up by finding the lowest-precedence operator and recursing.

### Operator Precedence (`op_chrs`)

`op_chrs()` maps each operator token to a floating-point *rank* (lower = binds
more loosely) and an associativity *order* (+1 = left-to-right, −1 = right-to-left):

| Rank | Operators | Associativity |
|------|-----------|---------------|
| 13 | user-defined unary (`.OP.`) | — |
| 12 | `**` | right-to-left |
| 11 / 11.5 | `*` / `/` | left-to-right |
| 10 | unary `+` `-` | — |
| 9 / 9.5 | binary `+` / `-` | left-to-right |
| 8 | `//` | left-to-right |
| 7 | `.EQ.` `.NE.` `.LT.` `.LE.` `.GT.` `.GE.` `==` `/=` `<` `<=` `>` `>=` | non-associative |
| 6 | `.NOT.` | — |
| 5 | `.AND.` | left-to-right |
| 4 | `.OR.` | left-to-right |
| 3 | `.EQV.` | left-to-right |
| 2 | `.NEQV.` | left-to-right |
| 1 | user-defined binary (`.OP.`) | left-to-right |

The half-integer ranks for `/` (11.5) and binary `-` (9.5) force correct
left-associativity when these appear alongside `*` or `+` at the same nominal
level: `FXTRAN_expr1` selects the operator with the *lowest* rank; when two
operators share a rank it picks the leftmost (for left-associative) or
rightmost (for right-associative) one according to the `order` field.

User-defined operators (`.MYOP.`) are detected by scanning for a leading `.`,
reading the word between the dots, and verifying the closing `.`. They receive
rank 13 (unary) or rank 1 (binary) depending on position.

### Tree Construction (`FXTRAN_expr0` / `FXTRAN_expr1`)

```
FXTRAN_expr(t, ci, kmax, ctx)
  │
  ├─ scan left-to-right at level ci->parens
  │   collect K1[], K2[], OP[] arrays
  │
  ├─ if no operators found → FXTRAN_expr_primary()
  │
  └─ FXTRAN_expr0()      assign rank + order to each operator slot
       └─ FXTRAN_expr1() find minimum-rank operator i0
            ├─ emit <operator-E>
            ├─ recurse on left sub-array  [0 .. i0-1]
            ├─ emit <operator> token
            └─ recurse on right sub-array [i0+1 .. kop-1]
```

`FXTRAN_expr1` is called recursively on the left and right sub-arrays, until
each sub-array contains a single non-operator slot, at which point
`FXTRAN_expr_primary` is called.

### Primary Expressions (`FXTRAN_expr_primary`)

`FXTRAN_expr_primary` classifies the current token and dispatches to the
appropriate sub-parser:

| Token pattern | Sub-parser | XML element |
|---------------|-----------|-------------|
| `(/` or `[` | `FXTRAN_expr_array_constructor` | `<array-constructor-E>` |
| `B"`, `O"`, `Z"`, `X"` | `FXTRAN_expr_boz_litteral_constant` | `<literal-E>` |
| `%name(` | `FXTRAN_expr_percent` | `<function>` |
| identifier | `FXTRAN_expr_named` | `<named-E>` |
| `id_"` (named kind string) | `FXTRAN_expr_string_with_named_kind` | `<string-E>` |
| `n_"` (integer kind string) | `FXTRAN_expr_string_with_int_kind` | `<string-E>` |
| `"` | `FXTRAN_expr_string` | `<string-E>` |
| `(` | `FXTRAN_expr_parens` | `<parens-E>`, or `<conditional-E>` for `(c ? a : b)` |
| digit or `.` (non-dot context) | `FXTRAN_expr_numeric_litteral_constant` | `<literal-E>` |
| `.TRUE.` / `.FALSE.` | `FXTRAN_expr_logical_litteral_constant` | `<literal-E>` |

String literals support substring notation via a trailing ref list
(`"hello"(2:4)`), which is handled by `FXTRAN_ref_list` after the closing
quote.

### Named References and Subscript Disambiguation

After parsing an identifier, `FXTRAN_ref_list` consumes any trailing
subscript/component chain:

- `(…)` — parenthesised reference, disambiguated by `FXTRAN_grok_parens`:
  - `RANGE` — contains `:` at the current level → array section, parsed by
    `array_ref` into `<array-R>` / `<section-subscript-LT>` / `<lower-bound>` /
    `<upper-bound>` / `<stride>` elements.
  - `ARGKW` — contains `name=` at the current level → actual argument list,
    parsed by `FXTRAN_actual_args` into `<arg>` / `<arg-name>` elements.
  - `ITRTR` — iterator form (for `FORALL`/`DO CONCURRENT`), parsed by
    `iterator`.
  - `UNKNW` — cannot determine statically; emitted as `<parens-R>` /
    `<element-LT>`.
- `[…]` — coarray reference, parsed by `coarray_ref` into
  `<coarray-R>` / `<cosection-subscript-LT>`.
- `%name` — structure component access, parsed by `FXTRAN_ref_component` into
  `<component-R>`.

Multiple suffixes chain inside a single `<R-LT>` list:
```xml
<named-E>
  <N><n>A</n></N>
  <R-LT>
    <array-R>(<section-subscript-LT>…</section-subscript-LT>)</array-R>
    <component-R>%<N><n>X</n></N></component-R>
  </R-LT>
</named-E>
```

Array constructors with a type specifier (`[INTEGER(8) :: …]`) parse the type
prefix before the value list; the type name is emitted as `<type-name>` if it
is a derived type, or as a full `FXTRAN_typespec` if it is intrinsic.

### Flat-Expression Modes

Two options suppress the nested XML structure:

| Option | Effect |
|--------|--------|
| `-flat-expr` | All `XST`/`XET` calls inside the expression parser are no-ops; the expression appears as a flat character sequence. |
| `-flat-op-expr` | Only operator expressions are flattened; primaries (named refs, literals, parens) still produce their own elements. |

These modes are useful when tools only need to query statement-level structure
and do not need to navigate into expressions.

---

## XML Output System

### The Context Object

All XML generation is mediated through `FXTRAN_xmlctx` (defined in
`FXTRAN_XML.h`). It holds:

- `FXTRAN_FBUFFER fb` — the output buffer
- `text` and `ci` — pointers into the source and its mask array, advanced as
  characters are consumed
- A tag stack (`stack[]` + `lev`) for open-but-not-yet-closed elements
- `FXTRAN_opts opts` — the parsed command-line options
- `jmp_buf env_buf` — the error recovery point (see
  [Error Handling](#error-handling))

### The Macro API

The XML macros are defined in `FXTRAN_XML.h` and operate on the `ctx` implicit
variable that is in scope in every parsing function:

| Macro | Effect |
|-------|--------|
| `XST(tag)` | Emit `<tag>`, push onto tag stack |
| `XET()` | Emit `</tag>` for innermost open tag, pop stack |
| `XNT(tag, len)` | Emit `<tag>text[0..len]</tag>` (name token) |
| `XNO(tag, len)` | Emit `<tag>text[0..len]</tag>` (operator token) |
| `XNW(tag, len)` | Emit `<tag>text[0..len]</tag>` (keyword token) |
| `XAD(n)` | Advance both `t` and `ci` by `n` characters |
| `XSA(attr)` | Emit `<_attr_>` (attribute wrapper) |
| `XEA()` | Emit `</_attr_>` |
| `XSD(x)` | Set/unset the dump flag |
| `XSP()` | Emit a space (honouring `-strip-spaces`) |

`XAD(n)` is critical: it must be called instead of plain `t++` or `t += n`
whenever text is consumed inside an open XML element, because it advances the
`ci` pointer in lockstep. Failing to do so causes the XML element boundaries to
be misaligned with the source characters — which was the root cause of the
`DEFAULT` clause bug fixed in this branch.

### Tag Name String Table (`FXTRAN_ALPHA.h`)

All XML tag names are defined as `FXTRAN_STRING_<CONCEPT>` macros, for example:

```c
#define FXTRAN_STRING_CLAUSE    "clause"
#define FXTRAN_STRING_NAME      "N"
#define FXTRAN_STRING_TYPE      "T"
#define FXTRAN_STRING_VARIABLE  "V"
#define FXTRAN_STRING_LIST      "LT"
#define FXTRAN_STRING_MAP       "map"
#define FXTRAN_STRING_DEPEND    "depend"
#define FXTRAN_STRING_OPENMP    "openmp"
#define FXTRAN_STRING_TARGET    "target"
…
```

The macros `_S(X)` and `H` allow composing multi-word tag names at compile time:

```c
_T(_S(TARGET) H _S(OPENMP))   /* expands to "target-openmp" */
```

### Output Buffer (`FXTRAN_FBUFFER`)

`FXTRAN_FBUFFER` is a dynamically grown heap buffer:

```c
typedef struct FXTRAN_FBUFFER {
    char * str;   /* base pointer         */
    char * cur;   /* write cursor         */
    int    len;   /* total capacity       */
    int    len0;  /* initial capacity     */
} FXTRAN_FBUFFER;
```

Key operations: `FXTRAN_FBUFFER_putc`, `FXTRAN_FBUFFER_printf`,
`FXTRAN_FBUFFER_ncat` (append n bytes), `FXTRAN_FBUFFER_extend` (grow if
needed). When writing to the output, characters are XML-escaped on the fly by
`FXTRAN_FBUFFER_append_escaped_str()`, which also handles case conversion
(`-uppercase`), space stripping (`-strip-spaces`), and linefeed stripping
(`-strip-linefeed`).

### Round-tripping

Because every character of the source text is passed through `XAD` (which
copies from `text` into the output buffer, XML-escaping as needed), and because
every XML tag is inserted *around* source characters rather than *replacing*
them, stripping all XML tags from the output yields exactly the original source.
This property is maintained even across preprocessed files: CPP-expanded text
appears inside `<file name="…">` elements that record the original filename, so
the transformation remains auditable.

---

## Key Data Structures

### `FXTRAN_char_info`

Per-character metadata array allocated parallel to the source text. See
[Character Classification](#character-classification).

### `FXTRAN_xmlctx`

Global state threaded through all parsing and XML-generation functions.
Holds the output buffer, source pointers, tag stack, options, and error context.

### `FXTRAN_stmt_stack`

Construct-nesting tracker used in `FXTRAN_stmt()` to match opening and closing
constructs. Maximum nesting depth is 1024.

### `FXTRAN_opts`

Flat structure populated by `FXTRAN_OPTS.c` from `argv[]`. All options are
stored here and consulted throughout parsing and XML generation.

### `FXTRAN_FBUFFER`

Growable output buffer shared between the XML engine and the CPP interface.

### `FXTRAN_file` / `FXTRAN_cpp2loc`

`FXTRAN_file` is a tree of source files (the root file plus any files pulled in
via `#include`). `FXTRAN_cpp2loc` maps byte offsets in the preprocessed text
back to `(file, line)` pairs in the original sources.

---

## Error Handling

fxtran uses `setjmp`/`longjmp` for error propagation:

1. `FXTRAN_xmlctx_eval(ctx)` calls `setjmp` and returns 0 on the first
   invocation.
2. Any parsing function can call `FXTRAN_THROW("message …")`, which records the
   error in `ctx->error` and calls `longjmp` to unwind directly back to
   `FXTRAN_xmlctx_eval`.
3. The caller checks `ctx->error.message != NULL` to detect failure.

This mechanism avoids the need to propagate error return codes through every
call site. `FXTRAN_ABORT` is a synonym.

An error is a `FXTRAN_error` (`include/FXTRAN/RUN.h`): file, line, column (in
characters), message, and full text. `FXTRAN_RUN_error` returns this structure;
`FXTRAN_RUN` returns or prints the full text, formatted in `FXTRAN_ERROR.c`:

```
a.F90:3:5: Expected either an integer or an identifier

      | 0         1         2         3         4         5         6         7
    2 | x = 1
    3 | y = a + b * 1_+2
            ^
    4 | end

At FXTRAN_EXPR.c:42
```

The position refers to the source code: file which contains the statement (an
included file, for instance), and macro rather than its expansion. It is the
position of the last part of the statement written in the XML. As expressions are
examined before they are written, this is often the beginning of the expression,
and the error is there or further in the statement. An error raised by an option,
or by a file which cannot be read, has no position.

The last line gives the place where the error was raised in the code of fxtran. With
`-gdb`, it is also written in `main.gdb`, to be run by `gdb -x main.gdb fxtran`.

### `-keep-going`

By default, an error in a statement stops the parse and there is no output. With
`-keep-going`, `FXTRAN_dump_fc_stmt` saves the state of the parser before each
statement (output, position, tags, constructs, masks) and restores it when an
error is raised. The statement is then:

1. parsed again without looking at its content, so that a broken `DO` or
   `SUBROUTINE` statement still opens its construct;
2. if this fails too, ignored, apart from its tag.

In both cases it is tagged `<broken-stmt>` (`<broken-openmp>`, `<broken-openacc>`
for directives). The end of a program unit closes the constructs left open in this
unit. The original source can still be recovered by removing the tags.

Errors are printed on stderr as `file:line:column: message`, and the exit status is 0. The
Perl and Python functions do not raise an error: look for `broken-stmt` elements in
the result. Errors which do not belong to a statement (such as an unterminated
character constant in free form) still stop the parse.

---

## Language Bindings

### Perl XS (`perl5/fxtran.xs`)

The Perl module exposes a single function `fxtran::run(...)`. Its calling
convention mirrors the C API: all arguments but the last are command-line
options; the last argument is the Fortran source text. The XS glue:

1. Converts the Perl argument list into a `char *argv[]`
2. Calls `FXTRAN_RUN_error(argc, argv, source, &xml, &error)`
3. Returns the XML string on success, or `croak`s on error with an `fxtran::error`
   object: used as a string, it is the full text of the error, and its methods
   `file`, `line`, `column` and `message` give its parts

```perl
use fxtran;
my $xml = fxtran::run('-openmp-target', '-construct-tag', '-no-include', $src);
```

The module also provides `fxtran::xpath` which wraps `XML::LibXML` and
`XML::XPath::Parser` for convenient XPath evaluation on the returned XML.

### Python 3 (`python3/`)

The C extension `_fxtran` (`python3/fxtran.c`) exposes `run(...)` with
identical semantics, using the standard CPython extension API. On error it
raises `_fxtran.error`, with attributes `file`, `line`, `column` and `message` (`None`
if they are unknown). The `fxtran` package wraps it in two layers.

**Core** (no dependency): `fxtran.run(...)` returns the XML as a `str`,
`fxtran.help()` the options as XML. Errors raise `fxtran.Error`, a subclass of
`fxtran.error` (the exception of the extension), so code written for the
extension alone works unchanged:

```python
import fxtran
try:
    xml = fxtran.run('-openmp-target', '-construct-tag', '-no-include', src)
except fxtran.error as err:
    print(err.line, err.column, err.message)
```

**DOM layer**: the port of the Perl modules, with the Perl names. `fxtran.parse`,
`s`, `e`, `t`, `n`, `setOptions` and `fxtran.parser` return
[python-libxml2](https://github.com/pmarguinaud/python-libxml2) nodes;
`fxtran.xpath` provides `F` and `f`, and also needs
[python-xpath_parser](https://github.com/pmarguinaud/python-xpath_parser).

```python
import fxtran
from fxtran.xpath import F
stmt = fxtran.s('X = A + B')
names = F('.//n', stmt, 1)   # ['X', 'A', 'B']
```

These dependencies are optional: `pip install fxtran` gives the core,
`pip install fxtran[dom]` the DOM layer too. They are imported when the DOM
layer is first used; if one is missing, it raises an `ImportError` that names
it, and the core keeps working.

---

## Command-line Interface

### Source Form

| Option | Meaning |
|--------|---------|
| `-form free` | Free form, whatever the file extension |
| `-form fixed` | Fixed form, whatever the file extension |
| (default) | Set by the file extension |

A file with an unknown extension is preprocessed only if `-cpp` is given.

### Directives

| Option | Meaning |
|--------|---------|
| `-openmp` | Enable OpenMP directive parsing |
| `-openacc` | Enable OpenACC directive parsing |
| `-openmp-target` | Enable OpenMP Target directive parsing |
| `-directive STR` | Enable custom directive with sentinel `STR` |

### Preprocessing

| Option | Meaning |
|--------|---------|
| `-cpp` | Run the embedded GCC preprocessor |
| `-nocpp` | Skip preprocessing (default for `.F90`) |
| `-no-include` | Ignore `INCLUDE` statements |
| `-D NAME[=VAL]` | Preprocessor `#define` |
| `-I PATH` | Preprocessor include path |

### Output Control

| Option | Meaning |
|--------|---------|
| `-construct-tag` | Emit construct wrapper tags (e.g. `<do-construct>`) |
| `-code-tag` | Emit `<code>` tags around executable statements |
| `-name-attr` | Emit `name=` attributes on program-unit elements |
| `-flat-expr` | Flatten all expressions to plain text |
| `-flat-op-expr` | Flatten only operator expressions |
| `-strip` | Remove comments, linefeeds, and insignificant spaces |
| `-strip-comments` | Remove comments only |
| `-strip-spaces` | Normalise whitespace |
| `-uppercase` | Convert identifiers to upper case |
| `-xml-stylesheet FILE` | Prepend `<?xml-stylesheet?>` PI |

### Debugging

| Option | Meaning |
|--------|---------|
| `-keep-going` | Tag statements with errors as `<broken-stmt>`, print the errors on stderr, and continue (see *Error Handling*) |
| `-dump-mask` | Print character mask array to stderr |
| `-dump-stmt-list` | Print all recognised statement types and exit |
| `-gdb` | After an error, write in `main.gdb` the commands to stop where it was raised |
| `-version` | Print the version, also given by the attribute `fxtran-version` of the root element |
| `-help` | Print usage to stdout |
| `-help-pod` | Print POD documentation (used to generate man page) |
