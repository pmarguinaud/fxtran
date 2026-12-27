! What the preprocessor replaces, removes or skips must stay in the XML
#define NAME value
#define EMPTY
#define ADD(a,b) ((a)+(b))
#define LONG first_name_which_is_longer_than_the_macro + second_name_which_is_longer_than_the_macro
#define CHECK(x) IF (x /= 0) CALL ABORT (__FILE__, __LINE__)

EMPTY SUBROUTINE s (NAME, n)
IMPLICIT NONE
INTEGER, INTENT (IN) :: n /* C comment */
REAL, INTENT (OUT) :: NAME (n)
CHARACTER (LEN=80) :: c
! This comment ends with a backslash \
INTEGER :: i, ierr   ; EMPTY

DO i = 1, n ; NAME (i) = ADD (REAL (i), &
  &  ADD (1., 2.)) ; END DO

x = LONG ; y = LONG + LONG   ! LONG in a comment
c = 'NAME "ADD(1,2)" <&>' // "it's"
CHECK (ierr)

#ifdef NOT_DEFINED
this is not Fortran & ' " <tag>
#  if NAME
nested
#  endif
#elif defined (NAME) && \
  ! defined (OTHER)
PRINT *, "kept",   &
#ifdef OTHER
       & "skipped", &
#endif
       & NAME (1)
#else
skipped too
#endif
#undef NAME
NAME = 1
END SUBROUTINE s
