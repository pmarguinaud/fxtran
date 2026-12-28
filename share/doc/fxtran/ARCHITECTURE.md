# Technical documentation of fxtran

fxtran parses Fortran source code and inserts XML tags in it. The result is an XML document, which can be searched with
XPath and changed with a DOM library. When the tags are removed, the source code is recovered.

This document has three parts, which can be read separately:

- [Part 1](#part-1-algorithms) describes the **algorithms**: how the source code becomes XML.
- [Part 2](#part-2-technical-aspects) describes the **technical aspects**: structure of the code, data, memory, threads,
  build, tests. It is written for those who change fxtran.
- [Part 3](#part-3-user-interface) describes the **user interface**: command, options, XML, C, Perl and Python functions.
  Start here to use fxtran.

## Contents

**[Overview](#overview)**

**[Part 1. Algorithms](#part-1-algorithms)**

1. [Steps](#11-steps)
2. [Loading the source code](#12-loading-the-source-code)
3. [Preprocessing](#13-preprocessing)
4. [Classification of characters](#14-classification-of-characters)
5. [Extraction of statements](#15-extraction-of-statements)
6. [Normalisation](#16-normalisation)
7. [Recognition of statements](#17-recognition-of-statements)
8. [Constructs and program units](#18-constructs-and-program-units)
9. [Content of statements](#19-content-of-statements)
10. [Expressions](#110-expressions)
11. [Directives](#111-directives)
12. [Writing the XML](#112-writing-the-xml)
13. [Errors and recovery](#113-errors-and-recovery)
14. [Namelists](#114-namelists)
15. [Cost](#115-cost)

**[Part 2. Technical aspects](#part-2-technical-aspects)**

1. [Repository](#21-repository)
2. [Modules](#22-modules)
3. [Data structures](#23-data-structures)
4. [Writing a parsing function](#24-writing-a-parsing-function)
5. [Names of the tags](#25-names-of-the-tags)
6. [Memory](#26-memory)
7. [Errors](#27-errors)
8. [Threads](#28-threads)
9. [Embedded preprocessor](#29-embedded-preprocessor)
10. [Perl and Python modules](#210-perl-and-python-modules)
11. [Build](#211-build)
12. [Tests](#212-tests)
13. [Continuous integration, packages and releases](#213-continuous-integration-packages-and-releases)
14. [How to extend fxtran](#214-how-to-extend-fxtran)
15. [Debugging](#215-debugging)

**[Part 3. User interface](#part-3-user-interface)**

1. [Command](#31-command)
2. [Options](#32-options)
3. [Structure of the XML](#33-structure-of-the-xml)
4. [Elements](#34-elements)
5. [Preprocessor and included files](#35-preprocessor-and-included-files)
6. [Encoding](#36-encoding)
7. [Recovering the source code](#37-recovering-the-source-code)
8. [Searching with XPath](#38-searching-with-xpath)
9. [Error messages](#39-error-messages)
10. [C](#310-c)
11. [Perl](#311-perl)
12. [Python](#312-python)
13. [Namelist files](#313-namelist-files)
14. [Display in a browser](#314-display-in-a-browser)
15. [Limits](#315-limits)

---

## Overview

Fortran is difficult to parse from its published grammar: there are no reserved words (`if = 1` is valid), blanks are not
significant in fixed form, and real code contains preprocessor lines and directives. Besides, a tool which transforms source
code must keep what a compiler ignores: comments, layout, continuation lines.

Three principles explain most of the design:

- **The text is never generated again.** Tags are inserted around the original characters.
- **The statement is the unit of work.** Each statement is isolated, normalised, recognised and tagged on its own.
- **Only the syntax is analysed.** There is no table of symbols. `A(I)` may be an array element or a function call: fxtran
  writes a neutral `<parens-R>`, and the user decides.

This is the result for `x = a + b ! sum` (line breaks and indentation were added here; fxtran adds none):

```xml
<a-stmt>
  <E-1><named-E><N><n>x</n></N></named-E></E-1> <a>=</a>
  <E-2>
    <op-E>
      <named-E><N><n>a</n></N></named-E> <op><o>+</o></op> <named-E><N><n>b</n></N></named-E>
    </op-E>
  </E-2>
</a-stmt> <C>! sum</C>
```

What is supported:

- Fortran 77 to Fortran 2018, and a part of Fortran 2023 (conditional expressions, for instance), in free and fixed form;
- OpenMP (up to 6.0) and OpenACC directives, and directives of the user (any sentinel `!$xxx`);
- the C preprocessor and included files;
- namelist data files;
- source code in Latin-1 or UTF-8.

---

# Part 1. Algorithms

## 1.1 Steps

```
   file or string
         |
   1. load                  read, convert to UTF-8, run the preprocessor, expand includes     1.2, 1.3
         |
   2. classify              give a mask to each character: code, string, comment...           1.4
         |
         v
   3. extract               take the characters of the next statement  <-----------+          1.5
         |                                                                         |
   4. normalise             remove blanks, upper case, empty strings, levels       |          1.6
         |                                                                         |
   5. recognise             find the type of the statement                         |          1.7
         |                                                                         |
   6. update constructs     push or pop IF, DO, MODULE...                          |          1.8
         |                                                                         |
   7. tag                   parse the content, write tags and original text  ------+          1.9 to 1.12
         |
        XML
```

Steps 1 and 2 process the whole text. Steps 3 to 7 are repeated for each statement. Directives follow the same path, except
that steps 5 and 6 are replaced by a search in the tables of the directives (1.11).

There is no separate lexical analyser: after step 4, the statement is a string without blanks, and the parsing functions
read it directly. There is no tree in memory either: tags are written as soon as they are known.

## 1.2 Loading the source code

`FXTRAN_LOAD.c` has three entry points: `FXTRAN_load_cpp` (file, with the preprocessor), `FXTRAN_load_nocpp` (file, without
it) and `FXTRAN_load_text` (string given by a program; the preprocessor is never used). All of them return a single text and
fill two structures of the context:

- `root`, the list of the files which were read. Each one has its name, its original text, its encoding, a link to the file
  which includes it (`up`), and the line of this inclusion;
- `c2l`, an array with one element for each line of the text: file, line in this file, and number of lines of the file it
  covers (more than one when the preprocessor joins lines). This array allows going back from the text which is parsed to the
  source code.

The following changes are made when a file is read:

| Change | Reason |
|--------|--------|
| Conversion to UTF-8, according to `-encoding` | Columns are counted in characters, and characters are never cut ([3.6](#36-encoding)) |
| Carriage returns are removed | DOS files |
| A newline is added after the last line if it is missing | All lines end in the same way |

Tabs are kept. Without the preprocessor, the text is copied line by line. When a line is a Fortran `INCLUDE`, the included
file is read in the same way (recursively), and its lines are inserted there. With `-no-include`, the line is kept, and
becomes an `<include-stmt>` statement.

An included file is searched in the directory of the file which includes it, then in the directories given by `-I`, in the same
order, and then in the current directory (for Fortran `INCLUDE` lines only). If it is not found, its name is also tried in Latin-1, as names were converted to UTF-8 with the source code.

## 1.3 Preprocessing

The embedded preprocessor is the one of GCC (cpplib), used in *traditional* mode: it reads characters and not C tokens, so
that Fortran text is not damaged. It returns logical lines one by one, and `FXTRAN_CPP_INTF.c` adds them to the text and
fills the element of `c2l` for this line. Fortran `INCLUDE` lines are given back to the preprocessor, which reads the file.

The difficulty is to keep the source code: the text which is parsed is the one after macro expansion, but the original
text has to be written in the XML. Two mechanisms are used.

**Lines which are removed** (`#define`, code excluded by `#if`...) are found with `c2l`: when two successive lines of the text
come from lines 10 and 15 of the same file, lines 11 to 14 were removed. They are copied from the file into an
`<unseen>` element.

**Characters which are replaced** are recorded by the preprocessor. Each replacement in a line gives a `FXTRAN_xcp`
structure: characters `[c1,c2[` of the line were replaced by a string. There are three kinds of them: expansion of a macro,
C comment, and end of line removed by a backslash. When a macro calls another one, several replacements apply to the same
place. `FXTRAN_delta_back` goes back from the last replacement to the first one, and gives for each column of the
preprocessed line (`FXTRAN_xcp_mask`):

- its column in the source code, if the character was not replaced;
- otherwise, the columns of the macro in the source code and a number which identifies the expansion;
- the columns of the text which was removed just before it, if there is some.

The writer then puts the expansion in `<cpp ref="cpp-N">` and the original text in `<cpp-section id="cpp-N">`
([3.5](#35-preprocessor-and-included-files)).

## 1.4 Classification of characters

This step is the base of the others. An array parallel to the text holds one `FXTRAN_char_info` structure for each
character, with its *mask*: the class of the character. After this step, a character with the mask `x` is code: a `!`
in a string or a `&` in a comment cannot be misinterpreted anymore.

The option `-dump-mask` prints each line followed by its masks:

```
call foo ('a,b', & ! note
xxxx xxx x"""""x & !!!!!!
  x)
  xx
```

| Mask | Constant | Meaning |
|------|----------|---------|
| `x` | `FXTRAN_COD` | Code |
| `"` | `FXTRAN_STR` | Character string, with its quotes |
| `!` | `FXTRAN_COM` | Comment |
| ` ` | `FXTRAN_SPC` | Blank or tab |
| `;` | `FXTRAN_SMC` | Semicolon |
| `&` | `FXTRAN_CO1` | Continuation at the end of a line (free form) |
| `>` | `FXTRAN_CO2` | Continuation at the beginning of a line: `&` in free form, column 6 in fixed form |
| `L` | `FXTRAN_LAB` | Label of a statement |
| `M` | `FXTRAN_MAL` | Left margin (fixed form) |
| `0` | `FXTRAN_ZER` | `0` in column 6 (fixed form) |
| `R` | `FXTRAN_MAR` | After the last column which is read |
| `#` | `FXTRAN_CPP` | Preprocessor line |
| `@` | `FXTRAN_OPT` | Line which begins with `@` (optional directive) |
| `$` `O` `A` `D` | `FXTRAN_OMD`, `_OTD`, `_ACC`, `_DDD` | Sentinel of a directive: `-openmp`, `-openmp-target`, `-openacc`, `-directive` |
| `~` | `FXTRAN_OMC` | `!$` before code (OpenMP conditional compilation) |

Newlines are their own mask. When the content of a statement is parsed, the mask of its characters of code is refined, in
order to write the innermost tags: `n` name, `+` operator, `8` literal, `Z` binary, octal or hexadecimal constant, `_`
keyword, `%` component.

### Free form

`FXTRAN_FREE_decode` reads the text once, from left to right. Its state is small:

| Variable | Meaning |
|----------|---------|
| `q` | Quote of the current string, or 0 |
| `Q` | Quote of a string which continues on the next line, or 0 |
| `C` | Inside a comment |
| `S` | Only blanks since the beginning of the line |
| `state` | Languages of the current directive, and whether the line begins with a sentinel |

The rules are:

- In code, `&` is a continuation, at the beginning of the line if `S` is true, at its end otherwise.
- In a string, `&` is a continuation only if nothing but blanks follows on the line; otherwise it is a part of the string.
- In a string which continues, blanks at the beginning of the line and an optional `&` are not a part of the string.
- A newline in a string which does not continue is an error (`Unterminated character constant`).
- `#` or `@` in code: the rest of the line is a preprocessor line or an optional directive.
- `!` begins a sentinel, if one of the options for directives accepts it, or a comment.
- Characters after column 132 (`-line-length`) belong to the right margin. Comments are not cut.

### Fixed form

`FXTRAN_FIXED_decode` works in the same way, with the columns:

| Columns | Rule |
|---------|------|
| 1 | `C`, `c`, `*` or `!` begins a comment or a sentinel; `#` a preprocessor line |
| 1 to 5 | Label, which may contain blanks; otherwise left margin |
| 6 | Blank: new statement; `0`: the same; any other character: continuation |
| 7 to 72 | Code. The last column is set by `-line-length` |
| 73 and more | Right margin |

A string continues on the next line without any mark other than column 6. A tab in the margin leads to column 7; if a digit
from 1 to 9 follows and there is no label, it leads to column 6 and the digit marks a continuation (as gfortran does). After
column 6, a tab counts for one character.

### Directives

For each `!` (`FXTRAN_handle_sentinel`), the sentinels of the enabled languages are compared with the text, whatever their
case. Only blanks may precede a sentinel, and a blank must follow it, or `&` in the continuation of a directive. In fixed
form, the character which follows is in column 6: a blank or `0` begins a directive, anything else continues it.

The characters after the sentinel are then classified as code. This is why a directive goes through the same steps as a
statement, continuation lines included.

## 1.5 Extraction of statements

A second pass groups the characters whose mask is code or string. A statement ends:

- at a semicolon;
- in free form, at a newline, unless the line ends with a continuation: comments, empty lines and preprocessor lines are
  then skipped until the next code;
- in fixed form, when a new line of code begins without a continuation mark in column 6. The end of a statement is
  thus known only when the next one is found.

In free form, the digits at the beginning of the statement are its label.

`FXTRAN_dump_fc_stmt` receives the positions of the first and last characters. It copies the characters of code and of strings
into a new text; blanks, comments, continuations and margins disappear.

## 1.6 Normalisation

`FXTRAN_restrict_tci` changes this text to make the next steps simple:

- letters become upper case;
- each string is reduced to two characters, `""`, whatever its length and its quotes.

`call foo ('a,b', & ! note` followed by `x)` becomes `CALLFOO("",X)`. Each character keeps its position (`offset`) in
the original text: this is what allows inserting tags in the right place.

`FXTRAN_set_char_info_dop` then computes two attributes for each character:

- **`parens`**, the nesting level of parentheses and brackets. An opening parenthesis and its closing one have the level
  outside of them.
- **`dots`**, true in operators such as `.AND.` or `.MYOP.` and in logical constants, and false for decimal points. A word
  between two dots is an operator. In `1.E6.OR.B`, `E6` is between two dots too: when a digit precedes the first dot, and the
  word looks like an exponent, the function looks ahead for another operator.

Parentheses and dots must be balanced, otherwise there is an error.

Most of the next decisions use the function **`FXTRAN_str_at_level (t, ci, str, level)`**, which looks for a string at a
given nesting level. For instance, a comma at level 0 separates the items of a list, whereas a comma at level 1 is in a
sub-expression. It returns the position plus one, or 0.

## 1.7 Recognition of statements

`get_FXTRAN_stmt_type` (`FXTRAN_STMT_TYPE.c`) gives one of the 132 types of statements. The tests are made in this order:

1. **Shape.** Without `::` nor comma at level 0, `=>` at level 0 means a pointer assignment, and `=` an assignment.
   `IF(...)`, `WHERE(...)` and `FORALL(...)` followed by a letter are excluded before. This is how `if = 1` and `data = 3`
   are understood.
2. **Name of a construct.** If a word followed by `:` begins the statement, recognition starts again after the colon.
3. **Context.** Where a program unit may begin (at the beginning of the file, after another unit, after `CONTAINS`), the function
   looks for `MODULE`, `PROGRAM`, `SUBMODULE`, `BLOCKDATA`, then for `SUBROUTINE` and `FUNCTION`, after prefixes such as
   `PURE` or `RECURSIVE` or after a type. In an interface or in the procedures of a derived type, `PROCEDURE` is
   processed here too. If there is nothing of this kind at the beginning of the file, the statement belongs to a main
   program without a `PROGRAM` statement.
4. **Exceptions.** `ELSEWHERE` in a `WHERE` construct and Cray pointers (`-cray-pointer`) are tested before the keywords, since
   they begin with the keyword of another statement (`ELSE`, `POINTER`).
5. **Keywords.** The beginning of the text is compared with the keywords of the table of statements, and the longest one is
   taken: `IMPLICITNONE`, not `IMPLICIT`. The order of the table does not matter.
6. **Special code**, when the first word is not enough: `DO 10` or `DO`; `WHERE (...)` alone or with an assignment; the three
   forms of `IF` and of `GOTO`; `END` alone and `END SELECT`, whose type is given by the construct which is open.

A type declaration inside a derived type becomes a component declaration.

If no type is found, the statement is tagged `<broken-stmt>`, no error is raised, and the parse continues.

## 1.8 Constructs and program units

`FXTRAN_STMT_BLOCK.c` holds a stack of the program units and constructs which are open (1024 levels). Each element has its
type, a flag set by `CONTAINS`, and, for `DO 10`, the label.

| Statement | Action |
|-----------|--------|
| Opening (`DO`, `IF ... THEN`, `MODULE`, `TYPE`...) | Push |
| Alternative (`ELSE`, `CASE`, `ELSEWHERE`, `TYPE IS`...) | Check that the top of the stack has the right type |
| Closing (`END DO`, `END IF`...) | Check the type, and pop |
| `CONTAINS` | Set the flag: a program unit is expected |
| Any statement with a label | Pop all the `DO` loops which end with this label |

A wrong nesting is an error, and the stack must be empty at the end of the file.

With `-construct-tag`, the same events open and close elements around the statements. A construct with several branches has
one element for the construct and one for each branch: `<if-construct>` contains one or several `<if-block>`.

```
<if-construct>
  <if-block>    <if-then-stmt>   ...
  </if-block>
  <if-block>    <else-stmt>      ...
                <end-if-stmt>
  </if-block>
</if-construct>
```

The tags to close and to open are first put in a structure `xml_tu`, as some of them come before the statement (`else`), and
others after it (`endif`).

## 1.9 Content of statements

Each type of statement has its function, `stmt_XXX_extra`, which reads the normalised text and opens and closes tags. These
functions are short, because most of the syntax is shared (`FXTRAN_STMT_UTIL.c`):

| Function | Syntax |
|----------|--------|
| `FXTRAN_process_list` | List of items; calls a function for each item |
| `stmt_actual_args` | `(a, k=b, *)`: arguments of a call, `ALLOCATE`, specifiers of input and output. A table (`saap_...`) gives the names of the tags for each case |
| `stmt_entity_list` | `a (10), b = 1`: entities of a declaration, with shape, length and initial value |
| `FXTRAN_typespec` | `REAL (KIND=8)`, `CHARACTER (LEN=*)`, `TYPE (T)` |
| `FXTRAN_attr` | `INTENT (IN)`, `DIMENSION (10)`, `BIND (C)`... |
| `stmt_unit_name`, `stmt_endunit_name` | Name of a program unit, at its beginning and at its end |
| `stmt_bos_named_label`, `stmt_eos_named_label` | Name of a construct, before and after the statement |

`IF (...) x = y`, `WHERE (...) x = y` and `FORALL (...) x = y` contain another statement: `FXTRAN_stmt` is called again for
it, inside an `<action-stmt>` element.

## 1.10 Expressions

`FXTRAN_expr` (`FXTRAN_EXPR.c`) parses an expression in two steps:

1. **Scan.** Read the text from left to right, at the level of parentheses of the expression, and cut it into operands and
   operators. Names and numbers are skipped as a whole, so that the sign in `1.E-3` is not an operator.
2. **Split.** Look for the operator with the lowest rank; it becomes the root. Do the same with the left and right parts. A
   part without operators is a *primary*.

### Ranks

| Rank | Operators | Order |
|------|-----------|-------|
| 13 | defined unary (`.op. a`) | 0 |
| 12 | `**` | +1 |
| 11 | `*` | +1 |
| 11 | `/` | -2 |
| 10 | unary `+` `-` | +1 |
| 9 | binary `+` | +1 |
| 9 | binary `-` | -1 |
| 8 | `//` | +1 |
| 7 | `==` `/=` `<` `<=` `>` `>=` and `.EQ.` `.NE.` `.LT.` `.LE.` `.GT.` `.GE.` | 0 |
| 6 | `.NOT.` | 0 |
| 5 | `.AND.` | +1 |
| 4 | `.OR.` | +1 |
| 3 | `.EQV.` | +1 |
| 2 | `.NEQV.` | +1 |
| 0 | defined binary (`a .op. b`) | -1 |

The *order* is used when the lowest rank appears several times:

- `+1`: the expression may be split at the first occurrence. `a+b+c` gives `a+(b+c)`;
- `-1`: it is split at the last one. `a-b-c` gives `(a-b)-c`;
- `-2`: the same, and nothing on the left may be split. `i*j/k` gives `(i*j)/k`: with integers, `i*(j/k)` is different.

```
    a - b - c              a + b + c              i * j / k

        -                      +                      /
       / \                    / \                    / \
      -   c                  a   +                  *   k
     / \                        / \                / \
    a   b                      b   c              i   j
```

**Two differences with the standard.** The standard nests `a+b+c` to the left, and gives the same precedence to `.EQV.` and
`.NEQV.`. The trees of fxtran are mathematically equivalent; a tool which depends on the order of evaluation of floating-point
operations should not rely on them.

### Primaries

`FXTRAN_expr_primary` looks at the first characters. The strings are reduced to `""` at this stage.

| Text | Meaning | Element |
|------|---------|---------|
| `(/ ... /)`, `[ ... ]` | Array constructor, with an optional type | `<array-constructor-E>` |
| `Z'1F'`, `'1F'Z` | Binary, octal or hexadecimal constant | `<literal-E>` |
| `%VAL (a)` | Built-in function of some compilers | `<function>` |
| name | Name and references | `<named-E>` |
| `'...'`, `4_'...'`, `k_'...'` | String, with an optional kind | `<string-E>` |
| `(a)` | Parentheses | `<parens-E>` |
| `(1., 2.)` | Complex constant | `<parens-E>` with `<element-LT>` |
| `(a(i), i=1,n)` | Implied loop | `<parens-E>` with `<iterator>` |
| `(c ? a : b)` | Conditional expression (Fortran 2023) | `<conditional-E>` |
| `1`, `1.0_jprb` | Number, with an optional kind | `<literal-E>` |
| `.TRUE.`, `.FALSE.` | Logical constant | `<literal-E>` |

### References

What follows a name is a list of references, in any number: `a(i)%b(j)[k]`.

- `%name` is a component;
- `[...]` is a coarray reference;
- `(...)` is classified by its content only (`FXTRAN_grok_parens`), since fxtran does not know what the name is:

| Content | Meaning | Element |
|---------|---------|---------|
| a `:` at this level | Array section | `<array-R>` |
| `name=` in an argument | Call with keywords | `<parens-R>` with `<arg-spec>` |
| anything else | Array element or call: unknown | `<parens-R>` with `<element-LT>` |

## 1.11 Directives

A directive goes through extraction and normalisation: `!$omp parallel do private (i)` becomes `PARALLELDOPRIVATE(I)`. Its
language is given by the mask of the sentinel (`FXTRAN_check_directive`), and all its lines must have the same sentinel.

A language is described by two tables: directives and clauses. The same algorithm is used for all of them:

1. Look for the longest directive which begins the text. If there is none, write `<broken-openmp>` or `<broken-openacc>`.
2. Call the function given by the table for this directive, which reads its arguments if there are some.
3. Look for the longest clause which begins the rest of the text, and call its function, which returns the number of
   characters it has read. Repeat until the end.

Taking the longest keyword solves cases such as `PARALLELDOSIMD` and `PARALLELDO`, whatever the order of the tables. Lists of
variables and expressions are parsed by the functions used for Fortran. Some clauses contain a directive
(`when (... : parallel do)`): `FXTRAN_directive_nested` copies it, and the algorithm is applied to the copy.

Directives of the user (`-directive`) have no tables: their content is not parsed.

## 1.12 Writing the XML

The writer (`FXTRAN_XML.c`) has a *current position* in the original text. To open or close a tag at a position `p`:

1. copy the text from the current position to `p`;
2. write the tag, and push it on the stack of tags or pop it.

The parsing functions thus never copy the text; they only give positions. The writer copies everything between these
positions, comments and continuations included, even in the middle of a statement.

While it copies, the writer cuts the text into sequences of characters with the same mask, and puts each one into an element:
`<C>` for a comment, `<cnt>` for a continuation, `<S>` for a string, `<n>` for a name... Blanks and newlines are
copied without an element, and code too, unless `-code-tag` is given. Special characters are replaced:

| Character | XML |
|-----------|-----|
| `<` `>` `&` `"` | `&lt;` `&gt;` `&amp;` `&quot;` |
| Tab | `&#009;` |
| Not ASCII | `&#233;`: the XML contains only ASCII characters |
| Not allowed in XML | `<unknown-char code="N">?</unknown-char>` |

At each newline, the writer uses `c2l` ([1.2](#12-loading-the-source-code)) to know whether:

- the next line comes from another file: `<file>` elements are closed and opened, after the common ancestor of the two files;
- lines were removed by the preprocessor: they are written in `<unseen>`;
- in a line, some characters come from a macro: `<cpp>` and `<cpp-section>` are written.

The options which remove or change something (`-strip...`, `-uppercase`) act here, when the text is copied. With
`-strip-spaces`, a blank is added where two words would be joined, and between a word and a parenthesis (`foo (a)`), so that
two versions of a code which differ only by their blanks give the same result.

### Why the source code is recovered

The current position only increases, each character between two positions is copied once, and tags are the only other thing
which is written. Removing the tags therefore gives the text which was parsed. For preprocessed files, `<unseen>` and
`<cpp-section>` hold the text which was removed, and `<cpp>` the text which was added: `<cpp ref="...">` elements must be
removed with their content. This is checked by the tests for all their files ([2.12](#212-tests)).

## 1.13 Errors and recovery

By default, an error in a statement stops the parse, and there is no XML. A statement which is not *recognised* is not an error
(1.7).

With `-keep-going`, the state of the parser is saved before each statement: length of the output, position, open tags,
constructs, masks of the statement, current line of each file. When an error is raised, the state is restored, and the
statement is:

1. parsed again without looking at its content. If its type is recognised, constructs are updated: a wrong `DO` or
   `SUBROUTINE` statement still opens its construct, and the next `END DO` is not an error;
2. if this fails too, written without any other effect.

In both cases, it is tagged `<broken-stmt>` (`<broken-openmp>`, `<broken-openacc>`). Besides, the end of a program unit closes
the constructs left open in this unit, so that an error in a procedure has no effect on the next one.

**Position of an error.** The parsing functions do not give a position when they raise an error. The writer knows it: what was
already written has been parsed, so the error is at the current position or after it, in the statement. `c2l` and the columns
of the macros (1.3) then give the file, the line and the column in the source code. Expressions are scanned before
they are written: the position is often the beginning of the expression which contains the error.

## 1.14 Namelists

With `-namelist`, `FXTRAN_NAMELIST_decode` replaces steps 2 to 7. Characters are classified (comments, strings), and the whole
file is normalised at once: blanks, newlines and comments are replaced by a single blank where they separate two values. Blocks
(`&NAME ... /` or `&end`), items (`NAME=`) and values are then read one after the other. The name of an item is parsed as an
expression (`A(2)%B`). Values may be numbers, strings, complex or logical constants, repeated (`3*0.5`) or empty.

## 1.15 Cost

Measured on a desktop computer, with generated files (assignments and calls), an optimised build and default options:

| Input | Size | Time | Memory | XML |
|-------|------|------|--------|-----|
| 1,000 lines | 39 kB | 0.02 s | 4 MB | 0.7 MB |
| 10,000 lines | 0.4 MB | 0.15 s | 21 MB | 7 MB |
| 100,000 lines | 3.9 MB | 0.7 s | 190 MB | 69 MB |
| One statement with 40,000 values | 0.5 MB | 0.14 s | 41 MB | 3.7 MB |
| One call with 20,000 arguments | 0.25 MB | 0.6 s | 22 MB | 1.7 MB |

Time and memory grow linearly with the number of statements. Some functions read the rest of the statement again for each item,
so the worst case is quadratic with the length of a statement; this is visible only for very long ones, such as the last
line of the table. In practice, the volume of the XML matters more, since a DOM library has to load it: see `-flat-expr`.

---

# Part 2. Technical aspects

## 2.1 Repository

```
fxtran/
├── CMakeLists.txt         Build; also in src/, perl5/, python3/ and tests/
├── include/FXTRAN/        Public headers: RUN.h (C functions), VERSION.h (version of fxtran)
├── src/                   C code: library libfxtran and command fxtran
│   ├── cpp/               Preprocessor of GCC (cpplib)
│   └── obstack/           Allocator, not used by default
├── perl5/                 Perl module: fxtran.xs, lib/, t/ (tests)
├── python3/               Python module: fxtran.c, fxtran/ (package), t/ (tests), setup.py (wheels)
├── tests/                 Tests of the C code
├── share/doc/fxtran/      Documentation
├── www/                   Style sheet, CSS and JavaScript to look at the XML in a browser
├── cmake/                 Script which creates the man page
├── packaging/debian/      Debian packages
├── scripts/singularity/   Containers to build and test the Debian packages
└── .github/workflows/     Continuous integration, publication on PyPI
```

## 2.2 Modules

The C code in `src/` has about 14,000 lines, without the preprocessor (about 17,000 lines).

| Files `src/FXTRAN_...` | Role | See |
|--------|------|-----|
| `RUN` | Entry point: options, load, decode, write the result, free | [3.10](#310-c) |
| `OPTS` | Options of the command, help in text, XML and POD | [3.2](#32-options) |
| `LOAD`, `FILE` | Reading, include files, relation between lines and files | [1.2](#12-loading-the-source-code) |
| `ENCODING` | Conversion to UTF-8 | [3.6](#36-encoding) |
| `CPP_INTF`, `XCP` | Interface with the preprocessor, columns of the macros | [1.3](#13-preprocessing) |
| `FREE`, `FIXED` | Classification of characters, extraction of statements | [1.4](#14-classification-of-characters) |
| `MISC` | Normalisation, search at a level of parentheses, reading of files | [1.6](#16-normalisation) |
| `STMT` | Tables of statements, call of the emitters, `-keep-going` | [1.13](#113-errors-and-recovery) |
| `STMT_TYPE` | Recognition of statements | [1.7](#17-recognition-of-statements) |
| `STMT_BLOCK` | Stack of constructs | [1.8](#18-constructs-and-program-units) |
| `STMT_UTIL` | Syntax shared by several statements | [1.9](#19-content-of-statements) |
| `STMT_DECL` | Emitters: declarations | |
| `STMT_UNIT` | Emitters: program units, interfaces, `USE`, `IMPORT` | |
| `STMT_CTRL` | Emitters: `IF`, `DO`, `WHERE`, `SELECT`, `BLOCK` and other constructs | |
| `STMT_EXEC` | Emitters: assignment, `CALL`, `ALLOCATE`, `GOTO`, `STOP`, images | |
| `STMT_IO` | Emitters: input and output | |
| `EXPR` | Expressions, references, constants | [1.10](#110-expressions) |
| `DIRECTIVE` | Code shared by all directives, and directives of the user | [1.11](#111-directives) |
| `OMP`, `OMP_TARGET`, `ACC` | Tables of directives and clauses, clauses with a special syntax | |
| `NAMELIST` | Namelist files | [1.14](#114-namelists) |
| `XML` | Writer: position, tags, options which change the text | [1.12](#112-writing-the-xml) |
| `FILE_FUNC` | Elements `<file>`, `<include>` and `<unseen>` | |
| `FBUFFER` | Text which grows; replacement of special characters | |
| `ALLOC` | Temporary arrays | [2.6](#26-memory) |
| `ERROR`, `GDB` | Errors and their position; commands for gdb | [2.7](#27-errors) |
| `CHARINFO`, `MASK`, `CTYPE`, `TAG`, `NS` | Array of characters, masks, tests of characters, tags of the masks, namespaces | |
| `ALPHA` | Words of the tags; `FXTRAN_ALPHA.h` is generated by `FXTRAN_ALPHA.pl` | [2.5](#25-names-of-the-tags) |
| `INTRINSIC.h` | List of intrinsic functions; not used for the moment | |

`FXTRAN_STMT.h` is the interface of the statements for the other modules. `FXTRAN_STMT_PRIV.h` holds what the files
`FXTRAN_STMT*.c` share, and must not be included elsewhere.

Main calls:

```
main                                      fxtran.c
└─ FXTRAN_RUN ─ FXTRAN_RUN_error          FXTRAN_RUN.c
   ├─ FXTRAN_parse_opts                   FXTRAN_OPTS.c
   ├─ FXTRAN_load_cpp | _nocpp | _text    FXTRAN_LOAD.c
   ├─ FXTRAN_FREE_decode | _FIXED_decode  classification, then for each statement:
   │  └─ FXTRAN_dump_fc_stmt              FXTRAN_STMT.c: extraction, -keep-going
   │     └─ FXTRAN_stmt                   normalisation
   │        ├─ FXTRAN_dump_directive      FXTRAN_DIRECTIVE.c, for directives
   │        ├─ get_FXTRAN_stmt_type       FXTRAN_STMT_TYPE.c
   │        ├─ stmt_block_handle          FXTRAN_STMT_BLOCK.c
   │        └─ stmt_XXX_extra             FXTRAN_STMT_{DECL,UNIT,CTRL,EXEC,IO}.c
   │           └─ FXTRAN_expr             FXTRAN_EXPR.c
   └─ FXTRAN_xml_finish_doc               FXTRAN_XML.c
```

## 2.3 Data structures

### `FXTRAN_xmlctx`: the context

Everything which belongs to a parse is in this structure, which is given to all functions (`ctx`). There are no global
variables.

| Fields | Content |
|--------|---------|
| `text`, `ci` | Text which is parsed, and its array of characters |
| `pos`, `line` | Current position of the writer |
| `fb` | Output |
| `stack`, `lev` | Tags which are open (1024 levels) |
| `opts` | Options |
| `root`, `c2l` | Files, and origin of each line |
| `dump` | False when nothing must be written (`XSD`) |
| `in_stmt`, `stmt_pos1`, `stmt_pos2` | Current statement |
| `alloc_area` | Memory of the temporary arrays |
| `env_buf`, `error`, `err`, `err_pos` | Where to go after an error, and its description |
| `recover`, `verbose` | `-keep-going` |

### `FXTRAN_char_info`: a character

```c
typedef struct FXTRAN_char_info
{
  int parens;  /* Nesting level of parentheses, in a statement */
  int dots;    /* In .AND., .TRUE., etc. */
  char mask;   /* Class of the character */
  int column;  /* In bytes, from 0 */
  int line;    /* In the text which is parsed, from 0 */
  int rank;    /* Position in the array */
  int offset;  /* Position in the text which is parsed */
} FXTRAN_char_info;
```

There is an array for the whole text (`ctx->ci`). Each statement then has its own arrays, which are smaller and smaller: the
characters of code and strings, then the normalised text.

### Other structures

| Structure | Content |
|-----------|---------|
| `FXTRAN_file` | A file: name, text, encoding, line of its inclusion, current line of the writer |
| `FXTRAN_cpp2loc` | Origin of a line of the text: file, line, number of lines, macros |
| `FXTRAN_xcp`, `FXTRAN_xcp_mask` | Replacements made by the preprocessor in a line; origin of each column |
| `FXTRAN_stmt_stack` | Constructs which are open: type, `CONTAINS`, label |
| `xml_tu` | Elements to close and to open before and after a statement (`-construct-tag`) |
| `FXTRAN_directive_lang` | A language of directives: sentinel, mask, tables |
| `FXTRAN_FBUFFER` | A text which grows (its size is at least doubled when it is full) |
| `FXTRAN_error` | An error; this structure is public (`RUN.h`) |

### Table of statements

`FXTRAN_statement_list` (`FXTRAN_STMT.h`) has one line for each type of statement:

```c
#define FXTRAN_statement_list(macro) \
  macro (ASSIGNMENT,   1, 77,  0, BY_CODE) \
  macro (ALLOCATE,     1, 90,  0, KEYWORD ("ALLOCATE")) \
  macro (BLOCK,        1,  8,  0, WHOLE ("BLOCK")) \
  macro (CLASSIS,      1,  3,  0, KEYWORD ("CLASSIS(") KEYWORD ("CLASSDEFAULT")) \
  macro (PROGRAM,      0, 77,  0, UNIT ("PROGRAM")) \
  ...
```

The columns are: name, executable or not, year of the standard, attribute or not, and how the statement is recognised:

| Recognition | Meaning |
|-------------|---------|
| `KEYWORD ("...")` | The statement begins with this keyword |
| `WHOLE ("...")` | This keyword is the whole statement |
| `UNIT ("...")` | The statement begins with this keyword, only where a program unit is expected |
| `BY_CODE` | The first word is not enough: there is special code in `get_FXTRAN_stmt_type` |

Keywords are written as in the normalised text: upper case, without blanks. The table is used several times, with different
definitions of `macro`, to generate the enumeration `FXTRAN_stmt_type`, the arrays of properties, the declarations of the
emitters, the `switch` which calls them, and the comparisons with the keywords. An emitter which is missing is an
error of the linker.

## 2.4 Writing a parsing function

All parsing functions have the same first arguments: the normalised text `t`, its array of characters `ci`, and the
context `ctx`. Most of them return the number of characters they have read. They use these macros (`FXTRAN_XML.h`):

| Macro | Effect |
|-------|--------|
| `XAD (n)` | Go forward: add `n` to `t` and to `ci` |
| `XST (tag)` | Open an element before the next character |
| `XET ()` | Close the last element after the previous character |
| `XNT (tag, n)` | Put the `n` next characters in an element, as a name (does not go forward) |
| `XNO (tag, n)` | The same for an operator |
| `XNW (tag, n)` | The same for a keyword, with the attribute `n` |
| `XSD (0)`, `XSD (1)` | Stop and start writing, to look ahead with the usual functions |
| `XSA (s)`, `XEA ()` | Open and close an element whose name is between underscores: `<_T-spec_>` |
| `XSP ()` | Write a blank with `-strip-spaces` |

`t` and `ci` must always advance together, otherwise tags are put in the wrong place: use `XAD`, never `t++`. As an example,
this is the emitter of `READ`:

```c
def_extra_proto (READ)
{
  int k;

  XAD (4);                                       /* READ */

  k = stmt_actual_args (t, ci, ctx, &saap_io);   /* (unit, format, iostat=...) */
  XAD (k);

  if (t[0])                                      /* Items */
    {
      k = strlen (t);
      FXTRAN_process_list (t, ci, ctx, ",", _T(_S(INPUT) H _S(ITEM) H _S(LIST)), k, input_item, NULL);
    }
}
```

Rules:

- **Temporary arrays** whose size depends on the statement are declared with `alloc (int, K, n);`, never with `int K[n];`
  ([2.6](#26-memory)).
- **Tests of characters** use `FXTRAN_isdigit`, `FXTRAN_isalpha`... of `FXTRAN_CTYPE.h`, not `ctype.h`, which depends on
  the locale and does not accept negative values.
- **Errors** are raised with `FXTRAN_THROW ("format", ...)`, which does not return. Check what the text contains before
  reading it: a statement may be wrong in any way.
- **Memory** which is not in the context (`malloc`) is lost if an error is raised before it is freed.

## 2.5 Names of the tags

Names are made of short words, joined by `-`. The words are listed in `FXTRAN_ALPHA.pl`, which generates the header
`FXTRAN_ALPHA.h` with one macro for each word. In the code, names are built by the C compiler:

```c
_T(_S(END) H _S(DO) H _S(STMT))     /* "end-do-stmt" */
_T(_S(NAME) H _S(LIST))             /* "N-LT" */
```

`_S(X)` is the string of the word `X`, and `H` is `"-"`. A word which is not in the list is an error of the compiler.

## 2.6 Memory

| Kind | Life | Released by |
|------|------|-------------|
| Text, array of characters, files, output | Whole parse | `FXTRAN_xmlctx_free` |
| Temporary arrays (`alloc`) | One statement | `FXTRAN_alloc_release`, when the next statement begins |
| Memory of the preprocessor | Preprocessing | `cpp_destroy` and `FXTRAN_cpp_intf` |
| XML and error returned to the caller | | The caller |

The temporary arrays (`FXTRAN_ALLOC.c`) are taken one after the other in large blocks, which belong to the context. This is
better than arrays on the stack for two reasons: the stack of a thread is small, and a long statement would exhaust it;
and nothing is lost when `longjmp` leaves the functions after an error. Individual arrays are not freed. A recursive
function may recycle its own ones before it returns, with `FXTRAN_alloc_save` and `FXTRAN_alloc_restore`: this is what
`FXTRAN_expr` does.

With AddressSanitizer, the unused parts of the blocks are marked, so that an access outside of an array is detected.

## 2.7 Errors

`FXTRAN_THROW` and `FXTRAN_ABORT` are synonyms. They call `FXTRAN_ERROR`, which formats the message, computes the position
([1.13](#113-errors-and-recovery)), fills `ctx->error`, and calls `longjmp`. `FXTRAN_RUN_error` had called `setjmp`
(`FXTRAN_xmlctx_eval`) at the beginning: it frees the context and returns 1. With `-keep-going`, `longjmp` goes back to the
beginning of the statement instead.

No function has to check the errors of the functions it calls. When a function knows the position better than the writer, it
sets `ctx->err_pos` before raising the error.

The preprocessor is different: it prints its own messages on the standard error output (file which is missing, wrong
directive), and continues when it can.

## 2.8 Threads

`FXTRAN_RUN` and `FXTRAN_RUN_error` can be called by several threads at the same time: each call has its own context, and the
data shared by the calls are constant. The Python module releases the global lock while it parses.

Do not add static variables which change. `tests/threads` parses the same files in 8 threads with a small stack (512 kB),
and compares the results; it is also run with ThreadSanitizer and AddressSanitizer in continuous integration.

Options which write a file with a fixed name (`-gdb`), or on the standard output, are not meant for threads.

## 2.9 Embedded preprocessor

`src/cpp/` holds cpplib, the preprocessor library of GCC. It was changed for fxtran:

| File | Change |
|------|--------|
| `traditional.c` | Each replacement (macro, comment, end of line) is recorded; `#include` lines are kept with `-no-include` |
| `files.c` | Conversion to UTF-8, names of files in Latin-1, carriage returns, number of files which were not found, search of Fortran `INCLUDE` files, memory which was not freed |
| `directives.c` | `#line` does not change the position in the file which is read, so that its text can be found |

No macro is defined by fxtran, apart from the ones which cpplib always defines (`__LINE__`, `__FILE__`, `__DATE__`...); others are given
with `-D`. The macros of a compiler (`__GFORTRAN__`, `_OPENMP`...) are thus not defined.

## 2.10 Perl and Python modules

Both modules have two layers:

| | Perl | Python |
|---|------|--------|
| Interface with the library | `fxtran.xs`: `fxtran::run` | `fxtran.c`: `_fxtran.run` |
| Error | object `fxtran::error` | exception `fxtran.Error` |
| DOM layer | `fxtran.pm`, `parser.pm`, `xpath.pm`, `stmt.pm`, `alpha.pm` | `__init__.py`, `parser.py`, `xpath.py`, `stmt.py`, `alpha.py` |
| Needs | `XML::LibXML`, `XML::XPath::Parser` | `xml_libxml`, `xpath_parser` (DOM layer only) |

- `run` receives the options, and the source code as last argument. It adds the file name `_.F90`, so that the source code is in
  free form unless `-form fixed` is given. A string of characters is given to the library in UTF-8, with `-encoding utf-8`.
- `parser` parses programs, statements or expressions: a statement is completed with `END`, an expression is put in an
  assignment, and the part which was asked for is returned. The names of the options come from `-help-xml`.
- `xpath` parses the XPath expression to add the prefix of the namespace to the names of the elements.
- The Python extension uses only the stable ABI of Python 3.6: one wheel works with all later versions. The modules of the DOM
  layer are imported when they are used, so that `fxtran.run` works without them.

## 2.11 Build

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
| `FXTRAN_WITH_MANPAGES` | `ON` | Generate the man pages (Perl is needed) |
| `BUILD_SHARED_LIBS` | `ON` | With `OFF`, `libfxtran` is linked into the executable and the modules |
| `BUILD_TESTING` | `ON` | Prepare the tests |
| `FXTRAN_FUZZ` | `OFF` | Build the fuzzer, with sanitizers (Clang is needed) |
| `FXTRAN_OBSTACK` | `OFF` | Use the allocator of `src/obstack` instead of `malloc` |
| `CMAKE_BUILD_TYPE` | `Release` | `Release` is `-O2 -g`; `Debug` is not optimised |
| `FXTRAN_PERL_INSTALL_DIR`, `FXTRAN_PYTHON_INSTALL_DIR` | | Installation directories of the modules |

The C library and the command alone need only a C compiler and CMake:

```sh
cmake -S . -B build -DFXTRAN_WITH_PERL=OFF -DFXTRAN_WITH_PYTHON=OFF -DFXTRAN_WITH_MANPAGES=OFF
```

The build directory can be used without installation: `build/bin/fxtran`, `perl -Ibuild/perl5`, `PYTHONPATH=build/python3`.

If the prefix is `/usr`, the modules are installed in the directories of Perl and Python. Otherwise, they are in
`<prefix>/lib/perl5` (add it to `PERL5LIB`) and `<prefix>/lib/pythonX.Y/site-packages` (add it to `PYTHONPATH`).

New files `src/FXTRAN_*.c` are found automatically. `python3/setup.py` is only used for the wheels of PyPI: the C sources are
compiled into the Python extension.

## 2.12 Tests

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

A mode is a set of options of fxtran: `free`, `fixed`, `tags`, `openmp`, `openmptarget`, `cpp`, `namelist`. When there is a
problem, the script prints the input, and the commands to make it smaller and to read it again. Once the problem is corrected,
add the small input to `tests/fuzz/inputs/MODE`: `ctest` reads these files again (Clang is not needed), and `fuzz.sh` starts
from them too.

The inputs are random: two runs may find different problems, but a problem which was found can always be read again. With
`RUNS`, the inputs are the same for a given version of fxtran and of Clang (`SEED=n` changes them).

The inputs found are kept in `build-fuzz/fuzz` for the next run. A run without any problem does not prove that there is none.

## 2.13 Continuous integration, packages and releases

| Workflow | When | Content |
|----------|------|---------|
| `tests.yml` | Each push | All the suites of `ctest`, with GCC and Clang, Perl and Python modules included; the suites of the C code with AddressSanitizer (memory leaks included) and UndefinedBehaviorSanitizer |
| `python-wheel.yml` | Each push | Build the Python wheel, and test it with several versions of Python |
| `threads.yml` | Each push | `tests/threads` with ThreadSanitizer and AddressSanitizer |
| `fuzz.yml` | Each push; every Sunday | 10,000 inputs for each mode, always the same ones; on Sunday, 30 minutes of random inputs for each mode |
| `release.yaml` | Tag `X.Y` or `X.Y.Z` | Build the wheels (x86_64, aarch64) and publish them on PyPI |

**Debian packages.** `packaging/debian/` defines `fxtran`, `libfxtran0`, `libfxtran-dev`, `libfxtran-perl`, `python3-fxtran` and
`fxtran-doc`. They are built and tested in Singularity containers: see `scripts/singularity/README`.

**Version.** It is in `include/FXTRAN/VERSION.h`, which is read by CMake and `setup.py`. The versions of
`perl5/lib/fxtran.pm` and `packaging/debian/changelog` must be changed at the same time, and the release tag must be the same.

## 2.14 How to extend fxtran

### Add a statement

1. Add a line to `FXTRAN_statement_list` (`FXTRAN_STMT.h`), with its keyword.
2. Add its tag to `stmt_as_str` (`FXTRAN_STMT.c`).
3. Write its emitter, `def_extra_proto (NAME)`, in one of the files `FXTRAN_STMT_{DECL,UNIT,CTRL,EXEC,IO}.c`. If it has no
   content, `def_stmt_empty (NAME)` is enough.
4. If the keyword is not enough, use `BY_CODE` and change `get_FXTRAN_stmt_type`.
5. If it opens or closes a construct, change `stmt_block_handle` (`FXTRAN_STMT_BLOCK.c`).
6. Add it to a test, otherwise `ctest` fails.

### Add a directive or a clause

Add a line to a table of `FXTRAN_OMP_TARGET.c` (OpenMP) or `FXTRAN_ACC.c` (OpenACC):

```c
static const FXTRAN_directive directives[] =
{
  D (ENDPARALLELDO, _S(END) H _S(PARALLEL) H _S(DO), CLAUSES),   /* <end-parallel-do-openmp> */
  ...

static const FXTRAN_clause clauses[] =
{
  C (NOWAIT,        FXTRAN_clause_expr,              NULL),      /* The argument may be missing */
  C (NUM_THREADS,   FXTRAN_clause_expr,              NULL),
  ...
```

The function of a clause reads what follows the keyword and returns the number of characters it has read; the elements
`<clause>` and `<N>` are written by the caller. The usual forms are in `FXTRAN_DIRECTIVE.c`:

| Function | Syntax |
|----------|--------|
| `FXTRAN_clause_expr` | `(expression)`, may be missing |
| `FXTRAN_clause_type` | `(word)` |
| `FXTRAN_clause_schedule` | `(modifier : type, chunk)` |
| `FXTRAN_directive_names`, `_names_list` | Names, array sections and common blocks |
| `FXTRAN_directive_exprs` | Expressions |
| `FXTRAN_directive_prefixes` | Modifiers before a colon |
| `FXTRAN_directive_operator` | Operator of a reduction |
| `FXTRAN_directive_nested` | Directive or clauses inside a clause |

`FXTRAN_OMP.c` holds only what is not written in the same way with `-openmp` and with `-openmp-target`. All the rest of
OpenMP is in `FXTRAN_OMP_TARGET.c`, and is known by both options, because the field `next` of the first language points to the
second one.

To add a language, write its description (`FXTRAN_directive_lang`), declare it in `FXTRAN_DIRECTIVE.h`, add it to `langs[]`,
and add its option.

### Add an option

1. Add a field to `FXTRAN_opts` (`FXTRAN_OPTS.h`).
2. Add a line `FXTRAN_handle_flag`, `FXTRAN_handle_charopt` or `FXTRAN_handle_intopt` in `FXTRAN_OPTS.c`. The help, the man
   page and the `setOptions` functions of Perl and Python use it automatically.
3. Free the string in `FXTRAN_free_opts0` if there is one.
4. Describe it in this document, and add it to the tests, for instance to the options of `tests/roundtrip/makefile`.

### Add a word for the tags

Add it to `FXTRAN_ALPHA.pl`, and run this script to generate `FXTRAN_ALPHA.h`.

## 2.15 Debugging

- `-dump-mask` shows how characters are classified. Look at it first when a comment, a string or a continuation is wrong.
- The last line of an error, `At FXTRAN_EXPR.c:42`, gives the place where it was raised.
- `-gdb` writes the file `main.gdb` after an error; `gdb -x main.gdb fxtran` then stops at this place.
- `-show-lines -debugL` adds the numbers of the lines to `<L/>`: line of the text, line of the file, line of the writer.
- To look for memory errors: `cmake -S . -B build-asan -DCMAKE_BUILD_TYPE=Debug -DCMAKE_C_FLAGS=-fsanitize=address`
  (add `-DFXTRAN_WITH_PERL=OFF -DFXTRAN_WITH_PYTHON=OFF`).

---

# Part 3. User interface

## 3.1 Command

```sh
fxtran [OPTIONS] file.F90              # write file.F90.xml
fxtran [OPTIONS] -o out.xml file.F90   # write out.xml
fxtran [OPTIONS] -o - file.F90         # write on the standard output
```

Options and file name can be given in any order. There is one file for each call.

The extension of the file sets the form of the source code, and whether the preprocessor is used:

| Extension | Form | Last column | Preprocessor |
|-----------|------|-------|---------------|
| `.f90` `.f95` `.f03` `.f08` | free | 132 | no |
| `.F90` `.F95` `.F03` `.F08` | free | 132 | yes |
| `.f` | fixed | 72 | no |
| `.F` `.FOR` `.FTN` | fixed | 72 | yes |
| others | `-form` is needed | | no |

The options `-form`, `-cpp`, `-no-cpp` and `-line-length` take precedence over the extension.

The exit status is 0, or 1 after an error; there is then no XML. **A statement which is not recognised is not an error**: look
for `broken-stmt` in the XML ([3.9](#39-error-messages)).

Usual sets of options:

| Purpose | Options |
|---------|---------|
| Analyse or transform a file as it is written | `-construct-tag -no-cpp -no-include` |
| Analyse what the compiler sees | `-construct-tag -I DIR -DNAME=VALUE` |
| Transform a file with OpenMP and OpenACC directives | `-construct-tag -no-cpp -no-include -openmp -openacc` |
| Compare two versions, without their layout | `-canonic` |
| Read as much as possible of a file with errors | `-keep-going` |

With `-no-cpp`, both branches of `#ifdef ... #else ... #endif` are parsed. This is an error if their statements do not form a
correct nesting, for instance two `SUBROUTINE` statements for a single `END SUBROUTINE`.

## 3.2 Options

### Input

| Option | Meaning |
|--------|---------|
| `-form free`, `-form fixed` | Form of the source code |
| `-line-length N` | Last column which is read; 0 means no limit |
| `-encoding X` | `latin-1` (default), `utf-8` or `auto` ([3.6](#36-encoding)) |
| `-cray-pointer` | Accept Cray pointers: `POINTER (P, X)` |
| `-namelist` | The file is a namelist ([3.13](#313-namelist-files)) |
| `-namelist-diff` | The same, and `-` is accepted instead of an item or of a value, to delete it |

### Preprocessor and included files

| Option | Meaning |
|--------|---------|
| `-cpp`, `-no-cpp` | Use the preprocessor or not |
| `-DNAME`, `-DNAME=VALUE`, `-UNAME` | Define or undefine a macro (no blank after `-D`) |
| `-I DIR`, `-IDIR` | Directory where included files are searched |
| `-no-include` | Keep `#include` and `INCLUDE` lines, instead of reading the files |
| `-check-include` | Stop with an error if an included file is missing, when the preprocessor is used. By default, a message is printed and the parse continues |

Without the preprocessor, a missing file is always an error.

Included files are searched in the directory of the file which includes them, then in the directories given by `-I`, and then, for
`INCLUDE` lines only, in the current directory.

### Directives

| Option | Meaning |
|--------|---------|
| `-openmp` | OpenMP directives (`!$omp`), and code after `!$` |
| `-openmp-target` | The same directives, with other elements for some clauses; not the code after `!$`. It takes precedence over `-openmp` |
| `-openacc` | OpenACC directives (`!$acc`) |
| `-directive NAME` | Directives `!$NAME`; their content is not parsed |

Without these options, directives are comments.

### Structure of the XML

| Option | Meaning |
|--------|---------|
| `-construct-tag` | Add elements around program units and constructs. Recommended to analyse code |
| `-name-attr` | Add the name in upper case, or the operator, as an attribute: `<N n="FOO"><n>foo</n></N>` |
| `-flat-expr` | No elements for expressions (`named-E`, `op-E`, `literal-E`...): only names, operators and constants |
| `-flat-op-expr` | A single `<op-E>` for all the operators of the same level of parentheses |
| `-code-tag` | Put the code which has no other tag in `<c>` |
| `-show-lines` | Add an empty element `<L/>` at the beginning of each line |
| `-xml-stylesheet FILE` | Add a reference to a style sheet |

### Changes of the text

With these options, the source code is not recovered exactly.

| Option | Meaning |
|--------|---------|
| `-strip-comments` | Remove comments |
| `-strip-spaces` | Remove blanks, tabs and margins; keep or add those which separate words |
| `-strip-linefeed` | Remove empty lines, line breaks inside a statement, and semicolons |
| `-strip-continue` | Remove continuation marks |
| `-strip` | The four options above |
| `-uppercase` | Write the code in upper case (not strings nor comments) |
| `-canonic` | `-strip` and `-uppercase` |
| `-strip-executable-statements` | Remove executable statements, for instance to keep the interface of procedures |

Do not use `-strip-linefeed` without `-strip-comments`: when a statement continues after a comment, its next line would be put
after this comment.

### Others

| Option | Meaning |
|--------|---------|
| `-o FILE` | Output file; `-` is the standard output |
| `-keep-going` | Tag statements with errors as `<broken-stmt>`, print the errors, and continue |
| `-version` | Print the version |
| `-help`, `-help-xml`, `-help-pod` | Print the options |
| `-dump-stmt-list` | Print the types of statements: tag, year of the standard, executable or not |
| `-dump-mask`, `-gdb`, `-debugL` | For developers ([2.15](#215-debugging)) |

## 3.3 Structure of the XML

```xml
<?xml version="1.0"?>
<object xmlns="http://fxtran.net/#syntax" fxtran-version="1.1" source-form="FREE" source-width="132"
        openmp="0" openacc="0" openmp-target="0">
  <file name="a.F90">
    ... the source code, with tags ...
  </file>
</object>
```

- `<object>` gives the version of fxtran and the main options. For a namelist, the root is `<namelist>`, and the namespace is
  `http://fxtran.net/#namelist`.
- `<file>` holds a file. Included files are other `<file>` elements inside it. A string given to the C, Perl or Python functions
  has the name `string`.
- Blanks, newlines and comments between statements are directly in `<file>`, or in the elements of `-construct-tag`.
- Labels are before their statement: `<label>10</label> <continue-stmt>continue</continue-stmt>`.

## 3.4 Elements

### Vocabulary

Names of elements are made of words joined by `-`. The most frequent ones are shortened:

| Word | Meaning | Examples |
|------|---------|----------|
| `N` | name | `N`, `module-N`, `arg-N` |
| `E` | expression | `named-E`, `op-E`, `condition-E` |
| `T` | type | `T-decl-stmt`, `derived-T-spec`, `T-stmt` |
| `LT` | list | `element-LT`, `EN-decl-LT` |
| `R` | reference: what follows a name | `R-LT`, `array-R`, `component-R` |
| `EN` | entity | `EN-decl`, `EN-N` |
| `V` | variable | `do-V`, `V-LT` |
| `K` | kind | `K-spec`, `K-selector` |
| `a` | assignment | `a-stmt`, `pointer-a-stmt` |
| `op` | operator | `op`, `op-E` |
| `DIM` | dimension | `DIM-stmt` |

The other words are not shortened: `end-subroutine-stmt`, `lower-bound`, `section-subscript`.

### Innermost elements

These elements contain only text:

| Element | Content | Element | Content |
|---------|---------|---------|---------|
| `n` | name | `C` | comment |
| `o` | operator | `cnt` | continuation mark |
| `l` | constant | `smc` | semicolon |
| `boz` | binary, octal or hexadecimal constant | `label` | label |
| `S` | string, with its quotes | `m` | left margin (fixed form) |
| `k` | keyword of an argument | `zer` | `0` in column 6 (fixed form) |
| `ct` | component, after `%` | `rm` | right margin |
| `c` | other code (`-code-tag`) | `cpp` | preprocessor line |
| `omp`, `acc` | sentinel | `opt` | line which begins with `@` |

A name may be cut by a continuation: `<N>` then contains several `<n>`. Use the text of `<N>`, or the attribute of
`-name-attr`, rather than the text of `<n>`.

### Statements

There is one element for each statement; its name ends with `-stmt`. `fxtran -dump-stmt-list` prints all of them. Main ones:

| Statement | Element | Content |
|-----------|---------|---------|
| `x = y` | `a-stmt` | `E-1`, `a`, `E-2` |
| `p => q` | `pointer-a-stmt` | `E-1`, `a`, `E-2` |
| `call s (a, k=b)` | `call-stmt` | `procedure-designator`, `arg-spec` / `arg` / `arg-N` |
| `if (c) x = y` | `if-stmt` | `condition-E`, `action-stmt` |
| `if (c) then` | `if-then-stmt` | `condition-E` |
| `do i = 1, n, 2` | `do-stmt` | `do-V`, `lower-bound`, `upper-bound`, `step` |
| `integer, intent (in) :: a (10)` | `T-decl-stmt` | `_T-spec_`, `attribute`, `EN-decl-LT` / `EN-decl` / `EN-N`, `array-spec` |
| `integer :: i` in a derived type | `component-decl-stmt` | the same |
| `use m, only : a => b` | `use-stmt` | `module-N`, `rename-LT` / `rename` / `use-N`, `N` |
| `subroutine s (a)` | `subroutine-stmt` | `subroutine-N`, `dummy-arg-LT` / `arg-N` |
| `read (unit=1) x` | `read-stmt` | `io-control-spec` / `io-control`, `input-item-LT` / `input-item` |
| `allocate (a (n), stat=i)` | `allocate-stmt` | `arg-spec` / `arg` |
| not recognised | `broken-stmt` | text |

`call foo (a, k=b)` gives (line breaks and indentation were added):

```xml
<call-stmt>call <procedure-designator><named-E><N><n>foo</n></N></named-E></procedure-designator> (
  <arg-spec>
    <arg><named-E><N><n>a</n></N></named-E></arg>,
    <arg><arg-N n="K"><k>k</k></arg-N>=<named-E><N><n>b</n></N></named-E></arg>
  </arg-spec>)
</call-stmt>
```

### Expressions

| Expression | Element |
|------------|---------|
| `a`, `a (i)`, `a%b` | `named-E`: `N`, then `R-LT` if there are references |
| `a + b`, `-a` | `op-E`: operands and `op` |
| `1.0_jprb`, `z'1f'`, `.true.` | `literal-E` |
| `'abc'` | `string-E` |
| `(a)`, `(1., 2.)`, `(a (i), i=1,n)` | `parens-E` |
| `[1, 2]`, `(/ 1, 2 /)` | `array-constructor-E`: `ac-value-LT` / `ac-value` |
| `(c ? a : b)` | `conditional-E`: `condition-E`, `value-E` |
| `*` | `star-E` |

| Reference | Element |
|-----------|---------|
| `(i, j)`: array element or call | `parens-R`: `element-LT` / `element` |
| `(i, k=j)`: call | `parens-R`: `arg-spec` / `arg` / `arg-N` |
| `(1:n, j)`: array section | `array-R`: `section-subscript-LT` / `section-subscript` / `lower-bound`, `upper-bound`, `stride` |
| `%b` | `component-R`: `ct` |
| `[k]` | `coarray-R` |

`y%z(1:n, j)` gives (line breaks and indentation were added):

```xml
<named-E><N><n>y</n></N>
  <R-LT>
    <component-R>%<ct>z</ct></component-R>
    <array-R>(<section-subscript-LT>
      <section-subscript>
        <lower-bound><literal-E><l>1</l></literal-E></lower-bound>:<upper-bound><named-E><N><n>n</n></N></named-E></upper-bound>
      </section-subscript>,
      <section-subscript><lower-bound><named-E><N><n>j</n></N></named-E></lower-bound></section-subscript>
    </section-subscript-LT>)</array-R>
  </R-LT>
</named-E>
```

### Program units and constructs

With `-construct-tag`:

| Element | Branches |
|---------|----------|
| `program-unit`: main program, module, submodule, subroutine, function, block data | |
| `if-construct` | `if-block` |
| `selectcase-construct`, `selecttype-construct`, `selectrank-construct` | `selectcase-block`, `selecttype-block`, `selectrank-block` |
| `where-construct` | `where-block` |
| `do-construct`, `do-label-construct` (`DO 10`) | |
| `associate-construct`, `block-construct`, `critical-construct`, `change-team-construct`, `forall-construct` | |
| `interface-construct`, `T-construct` (derived type), `enum-construct` | |

The first statement of a `program-unit` gives its kind. The `SELECT` statement is in a first block, without any case.

### Directives

The sentinel is before the directive, and is repeated on each line. The name of the element is the one of the directive,
followed by the language:

```xml
<omp>!$omp</omp> <parallel-do-openmp>parallel do <clause><N>private</N> (<V-N><N><n>i</n></N></V-N>)</clause> <cnt>&amp;</cnt>
<omp>!$omp</omp> <cnt>&amp;</cnt> <clause><N>reduction</N> (<op><o>+</o></op>: <V-LT><V><n>s</n></V></V-LT>)</clause></parallel-do-openmp>
```

| Directive | Element |
|-----------|---------|
| `!$omp parallel do` | `<omp>`, `<parallel-do-openmp>` |
| `!$acc parallel loop` | `<acc>`, `<parallel-loop-openacc>` |
| `!$ x = 1` with `-openmp` | `<omp>`, then the usual statement |
| `!$foo bar` with `-directive foo` | `<foo>`, `<foo-directive>` |
| not recognised | `<broken-openmp>`, `<broken-openacc>` |

Clauses are `<clause>` elements, whose `<N>` holds the name.

## 3.5 Preprocessor and included files

For this file:

```fortran
#define N 10
#ifdef FOO
x = 0
#endif
x = N /* c */ + 1
end
```

the XML is, with the preprocessor (only the interesting elements are shown):

```xml
<unseen>#define N 10
#ifdef FOO
x = 0
#endif
</unseen><a-stmt>... <cpp ref="cpp-1"><l>10</l></cpp><cpp-section id="cpp-1">N</cpp-section> <cpp-section id="cpp-2">/* c */</cpp-section> ...
```

| Element | Content |
|---------|---------|
| `<unseen>` | Lines which the preprocessor has removed |
| `<cpp ref="cpp-1">` | Result of the expansion of a macro; there may be several of them for the same macro |
| `<cpp-section id="cpp-1">` | The macro in the source code, or a text which was removed (C comment, macro without a value) |
| `<cpp>`, without attribute | Preprocessor line (`-no-cpp`) |

Included files (`#include` and `INCLUDE`):

| Options | XML |
|---------|-----|
| default | `<include>include "<filename>inc.h</filename>"</include>`, then the file: `<file name="./inc.h">...</file>` |
| `-no-include`, `#include` line, preprocessor | `<include>#include "<filename>inc.h</filename>"</include>` |
| `-no-include`, `INCLUDE` line | `<include-stmt>`, as any statement |
| `-no-cpp`, `#include` line | `<cpp>#include "inc.h"</cpp>` |

## 3.6 Encoding

`-encoding` gives the encoding of the files:

| Value | Meaning |
|-------|---------|
| `latin-1` (default) | Latin-1 (`iso-8859-1` is accepted too) |
| `utf-8` | UTF-8; an error is raised if the file is not valid UTF-8 |
| `auto` | UTF-8 if the file is valid UTF-8, otherwise Latin-1. Each file is examined separately |

A file which begins with a byte order mark is always read as UTF-8. **A file in UTF-8 which is read with the default option is
parsed, but each accented character gives two wrong characters in the XML**: use `-encoding auto` if in doubt.

The XML contains only ASCII characters: the others are written `&#233;`, and an XML library gives the right character. When a
file is not pure ASCII, its encoding is written in the attribute `encoding` of `<file>` if `-encoding` is given or if the file
is in UTF-8: use it to write the file again in its original encoding.

In Perl and Python, the encoding of a string of characters is known, and nothing has to be given.

## 3.7 Recovering the source code

Take the text of the document, without the tags. For a DOM library, this is `textContent` (or `''.join (doc.itertext ())` with
`lxml`).

For a file which contains preprocessor lines, there are two solutions:

- parse it with `-no-cpp -no-include`: there is nothing else to do;
- or parse it with the preprocessor and `-no-include`, and remove the elements `<cpp ref="...">` with their content first (not
  `<cpp-section>` nor `<unseen>`).

The text is the same as the source code, with three exceptions: carriage returns are removed, a missing newline is added at the
end of the file, and characters which XML does not allow (control characters) are replaced by
`<unknown-char code="N">?</unknown-char>`. The options of [Changes of the text](#changes-of-the-text) also change it, of course.

A document which was modified gives the modified source code in the same way. The new text is not checked:

- replacing `B` by `N+1` in `A*B` gives `A*N+1`: add parentheses;
- lines may become longer than what the compiler accepts: add continuations.

## 3.8 Searching with XPath

Elements belong to the namespace `http://fxtran.net/#syntax`. In XPath, names thus need a prefix, which is declared in the
library (`f` in these examples). The functions `F` of the Perl and Python modules add it.

| Query | Result |
|-------|--------|
| `//f:call-stmt/f:procedure-designator` | Subroutines which are called |
| `//f:use-stmt/f:module-N` | Modules which are used |
| `//f:subroutine-stmt/f:subroutine-N` | Subroutines which are defined |
| `//f:program-unit[f:subroutine-stmt]` | The whole of these subroutines (`-construct-tag`) |
| `//f:do-construct[not(ancestor::f:do-construct)]` | Outermost loops (`-construct-tag`) |
| `//f:a-stmt/f:E-1/f:named-E/f:N` | Variables which are assigned |
| `//f:named-E[f:N/@n="A"]` | Uses of `a`, whatever the case (`-name-attr`) |
| `//f:T-decl-stmt[.//f:attribute-N="intent"]//f:EN-N` | Arguments declared with `intent` |
| `//f:broken-stmt` | Statements which are not recognised |

Comparisons depend on the case of the source code: `f:N="a"` does not find `A`. Use `-name-attr` or `-uppercase`, or compare
the names in the program.

## 3.9 Error messages

```
b.F90:4:5: Expected either an integer or an identifier

      | 0         1         2         3         4         5         6         7
    1 | subroutine s
    2 | integer :: i
    3 | foo bar baz
    4 | y = a + b * 1_+2
            ^
    5 | do i = 1, n
    6 |   z = i
    7 | enddo

At FXTRAN_EXPR.c:42
```

The first line gives the file, the line, the column (in characters) and the message. The file is the one which contains the
statement (an included file, for instance), and the position is the one of the macro when the error is in its expansion. The error
is at this position, or after it in the same statement. An error in the options, or for a file which cannot be read, has no
position. The last line is for the developers of fxtran.

There are three levels of problems:

| Problem | Default | With `-keep-going` |
|---------|---------|--------------------|
| Statement or directive which is not recognised (`foo bar baz`) | `<broken-stmt>`, `<broken-openmp>`, `<broken-openacc>`; no message | the same |
| Error in a statement which is recognised, wrong nesting | Message, no XML, status 1 | Message, `<broken-stmt>`, status 0 |
| File which cannot be read, string which is not terminated (free form) | Message, no XML, status 1 | the same |

**Always look for `broken-` elements**, since they are not reported otherwise. When the C, Perl or Python functions are used with
`-keep-going`, no error is raised and no message is printed: these elements are the only sign of a problem.

## 3.10 C

```c
#include "FXTRAN/RUN.h"

int FXTRAN_RUN (int argc, char * argv[], char * Text, char ** Xml, char ** Err);

int FXTRAN_RUN_error (int argc, char * argv[], char * Text, char ** Xml, FXTRAN_error *);
void FXTRAN_error_free (FXTRAN_error *);
```

| Argument | Meaning |
|----------|---------|
| `argc`, `argv` | As for the command; `argv[0]` is ignored |
| `Text` | Source code, or `NULL` to read the file given in `argv` |
| `Xml` | Where to return the XML, or `NULL` to write a file |
| `Err` | Where to return the text of the error, or `NULL` to print it |

Both functions return 0, or 1 after an error. The caller frees the strings with `free`, and the error with `FXTRAN_error_free`.
They can be called by several threads at the same time.

`FXTRAN_error` has the fields `file`, `line`, `column` (0 if they are unknown), `message` and `text` (the full text).

When `Text` is given:

- a file name is still needed in `argv`, as its extension gives the form of the source code;
- the preprocessor is not used, even with `.F90` or `-cpp`: lines which begin with `#` are kept, as with `-no-cpp`. To
  preprocess, write the text in a file;
- `INCLUDE` lines are processed, unless `-no-include` is given.

```c
#include <stdio.h>
#include <stdlib.h>
#include "FXTRAN/RUN.h"

int main (void)
{
  char * argv[] = { "fxtran", "-construct-tag", "-no-include", "-encoding", "utf-8", "text.F90" };
  char * xml = NULL;
  FXTRAN_error error;

  if (FXTRAN_RUN_error (6, argv, "x = a + b\nend\n", &xml, &error))
    {
      if (error.line)
        fprintf (stderr, "line %d, column %d: ", error.line, error.column);
      fprintf (stderr, "%s\n", error.message);
      FXTRAN_error_free (&error);
      return 1;
    }

  printf ("%s", xml);
  free (xml);
  return 0;
}
```

Compile it with `gcc -IPREFIX/include example.c -LPREFIX/lib -lfxtran`.

## 3.11 Perl

`fxtran::run (option, ..., text)` returns the XML, as a string:

```perl
use fxtran;

my $xml = eval { &fxtran::run ('-construct-tag', '-no-include', $text) };

if (my $err = $@)
  {
    die ($err) unless (ref ($err));
    printf ("%d:%d: %s\n", $err->line (), $err->column (), $err->message ());
  }
```

The preprocessor is not used, as with the C functions. An error is an object `fxtran::error`; used as a string, it is the full
text of the error.

The other functions return `XML::LibXML` nodes:

| Function | Result |
|----------|--------|
| `&parse (string => $text)` | Document. The text is written in a temporary file and parsed by the command `fxtran`, with the preprocessor |
| `&parse (location => $file)` | Document. The command `fxtran` writes `$file.xml`, in the same directory or in the one given by `dir => ...` |
| `&parse (program => $text)` | List of the nodes of a complete program |
| `&parse (fragment => $text)` | List of the nodes of a part of a program: subroutines, or statements (see below) |
| `&parse (statement => $text)`, `&s ($text)` | A statement |
| `&parse (expr => $text)`, `&e ($text)` | An expression |
| `&n ($xml)` | The nodes given as XML |
| `&t ($text)` | A text node |

`string` and `location` need the command `fxtran` in `PATH`.

The options are `-construct-tag -no-include` for the first four, and `-line-length 512` for statements and expressions. They
are changed for one call with `fopts => [...]`, or for all calls with `setOptions`:

```perl
&fxtran::setOptions ('Statement', '-canonic');            # add an option
&fxtran::setOptions ('Statement', '+canonic');            # remove it
&fxtran::setOptions ('Program', '-directive', 'foo');     # an option with a value
```

The first argument is `String`, `Location`, `Program`, `Fragment`, `Statement` or `Expression`; several of them may be given,
or `:all` for all of them.

`&parse (fragment => ...)` returns whole program units as `<program-unit>` elements. Other statements are returned directly, without
the `<program-unit>` which `-construct-tag` puts around them.

`fxtran::xpath` exports `F` and `f`, for XPath queries. `F` adds the namespace, `f` does not:

```perl
use fxtran;
use fxtran::xpath;

my $s = &s ('X = A + B * SIN (C)');

print join (' ', &F ('.//named-E/N', $s, 1)), "\n";       # X A B SIN C

for my $b (&F ('.//named-E[string(N)="?"]', 'B', $s))     # ? is replaced by B
  {
    $b->replaceNode (&e ('(N+1)'));
  }

print $s->textContent, "\n";                              # X = A + (N+1) * SIN (C)
```

- The arguments are the query, the values of the `?`, the node, and an optional number: 1 returns the text of the nodes in upper
  case without blanks, and 2 the text unchanged.
- `ANY-stmt` stands for all the elements whose name ends with `-stmt`; the same for `ANY-E`, `ANY-construct`...
- In a condition, `@NAME` stands for the name: `.//named-E[@NAME="A"]`.

`fxtran::stmt::isExecutable ($tag)` tells whether a type of statement is executable.

## 3.12 Python

`fxtran.run (option, ..., text)` needs no other module:

```python
import fxtran

try:
    xml = fxtran.run ('-construct-tag', '-no-include', text)
except fxtran.Error as err:
    print (err.line, err.column, err.message)      # str (err) is the full text
```

The result is a `str`. The preprocessor is not used, as with the C functions. The attributes `file`, `line` and `column` of an
error are `None` when they are unknown. Several threads can parse at the same time.

Any XML library can read the result. With `lxml`, this program renames a variable:

```python
import fxtran
from lxml import etree

xml = fxtran.run ('-construct-tag', '-no-include', source)
doc = etree.fromstring (xml.encode ())
ns  = {'f': 'http://fxtran.net/#syntax'}

for n in doc.xpath ('//f:named-E/f:N/f:n[text()="a"]', namespaces=ns):
    n.text = 'zz'

print (''.join (doc.itertext ()))                  # back to Fortran
```

(The names in declarations are in `EN-N`, not in `named-E`: they need another query.)

**DOM layer.** It has the same functions as the Perl module, with the same names, and returns nodes of
[python-libxml2](https://github.com/pmarguinaud/python-libxml2). `fxtran.xpath` also needs
[python-xpath_parser](https://github.com/pmarguinaud/python-xpath_parser).

```python
import fxtran
from fxtran.xpath import F

s = fxtran.s ('X = A + B')
names = F ('.//n', s, 1)                           # ['X', 'A', 'B']
```

`pip install fxtran` installs `run` and the command `fxtran`. The two modules of the DOM layer are not on PyPI (`xpath-parser`, which
is there, is another project), and are installed from their repositories:

```sh
pip install "git+https://github.com/pmarguinaud/python-libxml2@feature/parity"    # libxml2 is needed, with its headers
git clone https://github.com/pmarguinaud/python-xpath_parser                      # add this directory to PYTHONPATH
```

If a module is missing, an `ImportError` gives its name when the DOM layer is used, and `fxtran.run` still works.

## 3.13 Namelist files

```sh
fxtran -namelist -o - fort.4
```

```
&NAM1
 B(2)=3*0.5, ! c
/
```

gives (line breaks and indentation were added):

```xml
<namelist-block>&amp;<namelist-N><n>NAM1</n></namelist-N>
  <namelist-item>
    <E><named-E><N><n>B</n></N><R-LT><parens-R>(<element-LT><element><literal-E><l>2</l></literal-E></element></element-LT>)</parens-R></R-LT></named-E></E>
    <a>=</a>
    <namelist-value-LT>
      <namelist-value><repeat><literal-E><l>3</l></literal-E></repeat>*<literal-E><l>0.5</l></literal-E></namelist-value>,
    </namelist-value-LT>
  </namelist-item> <C>! c</C>
  <namelist-end-mark>/</namelist-end-mark>
</namelist-block>
```

The namespace is `http://fxtran.net/#namelist`. The extension of the file does not matter. With `-namelist-diff`, `X=-` marks a
value to delete (`<namelist-value-delete>`), and `-` before an item marks the item (`<namelist-delete>`); this is meant for files
which describe the changes of another namelist.

## 3.14 Display in a browser

`www/` holds a style sheet (`fxtran.xsl`), with its CSS and JavaScript files, which display the XML as colored source code.
Put these files beside the XML, and use `-xml-stylesheet fxtran.xsl`. Browsers usually refuse to apply a style sheet to local
files: use a web server, for instance `python3 -m http.server`.

## 3.15 Limits

- **No semantic analysis.** Types, visibility of names, calls and array elements are not resolved ([1.10](#110-expressions)), and
  wrong code is often accepted: fxtran is not a tool to check the validity of a program.
- **Order of operations.** Chains of `+`, `*`, `.EQV.` and `.NEQV.` are not nested as in the standard ([1.10](#110-expressions)).
- **Macros.** The macros of compilers are not defined; give them with `-D`. A macro which contains several statements or a part of a
  statement is understood only with the preprocessor.
- **Strings.** The preprocessor is not available for a source code given as a string ([3.10](#310-c)).
- **Nesting.** 1024 constructs and 1024 XML elements can be nested.
- **Memory.** The XML is written at the end, and is kept in memory until then.
