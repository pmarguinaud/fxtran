program events
  use, intrinsic :: iso_fortran_env, only : event_type
  implicit none
  type (event_type) :: ev[*], ea(3)[*]
  integer :: st, eventpost(2)
  character (len=80) :: msg

  if (this_image () == 1) then
    event post (ev[2])
    event post (ea(1)[2], stat=st, errmsg=msg)
  else if (this_image () == 2) then
    event wait (ev)
    event wait (ea(1), until_count=1, stat=st)
  end if

  if (st /= 0) event post (ev[1])
  eventpost(1) = 2
  if (st == 5) fail image
  fail image
end program events
