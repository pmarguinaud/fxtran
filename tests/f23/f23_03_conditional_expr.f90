subroutine conditional (a, b, c, n, x, s)
  implicit none
  real, intent (inout) :: a, b, c
  integer, intent (in) :: n
  real, intent (inout) :: x(n)
  character (len=*), intent (out) :: s
  real :: w((n > 10 ? n : 10))

  a = (a > b ? a : b)
  a = 1. + (n == 1 ? 1. : n == 2 ? sum (x(1:2)) : x(n)) * 2.
  if ((a > b ? n : 2) > 3) b = -(c < 0. ? c : -c)
  x((n > 2 ? 2 : 1):n) = 0.
  s = (a > 0. ? "yes ? :" : "no")
  w(1) = ((a > 0. ? a : b) > 1. ? (a) : (b > 0. ? b : c))
  call sub ((a > 0. ? a : .nil.), n, y=(n > 1 ? b : c))
  print *, (n > 0 ? n : 0), max (n, (n > 1 ? 1 : 2))
end subroutine conditional
