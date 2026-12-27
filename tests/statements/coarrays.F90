! Teams, locks and synchronisation of images

subroutine coarrays

  use, intrinsic :: iso_fortran_env, only : team_type, lock_type

  implicit none

  type (team_type) :: team
  type (lock_type), save :: l [*]
  integer, save :: i [*]
  integer :: istat

  form team (1, team)

  change team (team)
    i = 1
  end team

  critical
    i [1] = i [1] + 1
  end critical

  lock (l [1])
  i = 2
  unlock (l [1], stat = istat)

  sync all
  sync all (stat = istat)
  sync images (*)
  sync images ([1, 2], stat = istat)
  sync memory
  sync team (team)

end subroutine coarrays
