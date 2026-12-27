! Attributes given by a statement instead of a type declaration

subroutine attributes (a, b, c, p)

  use, intrinsic :: iso_c_binding, only : c_float

  integer, intent (inout) :: a, p
  real (c_float) h
  real b, c, d, e, f, g, o, q, r, t, zz

  allocatable :: d (:), g [:]
  asynchronous :: a
  bind (c) :: /blk/
  codimension :: e [*]
  intent (in) :: b
  optional :: b
  pointer :: r (:)
  save :: e, f
  target :: q
  value :: c
  volatile :: o, t
  dimension :: p (:)
  contiguous :: p
  pointer (ip, zz)

  common /blk/ h

  o = c + h

end subroutine attributes

module attributes_mod

  real :: x
  protected :: x

  type t
    sequence
    integer :: i
  end type t

end module attributes_mod
