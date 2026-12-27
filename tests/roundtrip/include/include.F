#include "macros.h"
#define A aa
      PROGRAM P
      INCLUDE 'fortran.h'
#define B bb
      A = B +
#define C cc
     &  SQUARE (C)
#include "code.h"
C     Comment
#define D dd
      D = INSIDE
      END
