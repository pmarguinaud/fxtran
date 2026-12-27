! Lines without code before, after and inside included files
#include "macros.h"
#define A aa
PROGRAM P
  INCLUDE 'fortran.h'

#define B bb
#ifdef NOTDEFINED
  X = 1
#endif
  A = B + SQUARE (A) ! Comment
#include "code.h"
#undef B
#define B b2
  A = B
#include "code.h"
  A = INSIDE + B
#include "code.h"
#include "code.h"
  A = B; INCLUDE_ME = A
  include "fortran.h" ! Comment
  B = A &
#define C cc
    & + C
END PROGRAM
#undef A
