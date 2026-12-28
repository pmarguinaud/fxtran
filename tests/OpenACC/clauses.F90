! Forms of the arguments of clauses
MODULE M
  COMMON /C1/ X1, X2
  COMMON /C2/ X3
!$acc declare create (/C1/) link (/C2/)
CONTAINS
SUBROUTINE S (A, B, C, N)
!$acc routine gang (dim : 2)
  REAL :: A (N), B (N), C (N)

!$acc parallel loop num_gangs (4, N, MIN (N, 8)) gang (dim : 2) num_workers (2)
!$acc loop gang (num : 4, static : *) worker (num : 2) vector (length : 8)
!$acc loop gang (dim : 1, static : N/2)
!$acc loop gang (N, static : 4)
!$acc loop gang (static : *) collapse (force : 2)
!$acc loop collapse (2)

!$acc parallel self (N > 4) num_gangs (4)
!$acc serial self
!$acc update self (A)
!$acc update self (A, B (1:N), /C1/) if (N > 0)
!$acc update host (A, B) device (C, /C2/)

!$acc data copy (A) pcopy (B) present_or_copy (C)
!$acc data pcopyin (A) pcopyout (B) pcreate (C)
!$acc data present_or_copyin (A) present_or_copyout (B) present_or_create (C)
!$acc data copy (always, alwaysin : A, B) copyin (always, readonly : C) copyout (zero : /C1/)
!$acc end data
END SUBROUTINE
END MODULE
