      SUBROUTINE S (N, T)
!$    USE OMP_LIB, ONLY : OMP_GET_THREAD_NUM,
!$   & OMP_GET_MAX_THREADS
      REAL T (N)
!$OMP PARALLEL DO DEFAULT (NONE)
!$OMP&SHARED (N, T)
C     COMMENT
!$OMP+PRIVATE (I)
      DO I = 1, N
!$    T (I) = 1.
      ENDDO
!$OMP0END PARALLEL DO
      X = 1
!$OMPX IS A COMMENT
!$omp threadprivate(/c1/, x)
      END
