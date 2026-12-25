subroutine locality (n, a, b, s, m)
  implicit none
  integer, intent (in) :: n
  real, intent (inout) :: a(n), b(n), s
  integer, intent (inout) :: m
  integer :: i, j
  real :: x, y
  logical :: l

  do concurrent (i = 1:n)
    a(i) = b(i)
  end do

  do concurrent (i = 1:n) local (x) shared (a, b)
    x = a(i)
    b(i) = x
  end do

  y = 1.
  do concurrent (i = 1:n, j = 1:2, a(i) > 0.) default (none) &
    & local (x) local_init (y) &
    & shared (a, b, n)
    x = a(i) + y
    b(i) = x
  end do

  l = .true.
  do concurrent (integer :: k = 1:n) reduce (+:s) reduce (max:m) reduce (.and.:l)
    s = s + a(k)
    m = max (m, k)
    l = l .and. (a(k) > 0.)
  end do
end subroutine locality
