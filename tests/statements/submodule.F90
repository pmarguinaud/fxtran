! Submodules, SELECT RANK

module parent

  interface
    module subroutine mp (a)
      real, intent (inout) :: a (..)
    end subroutine mp
  end interface

end module parent

submodule (parent) child

contains

  module procedure mp

    select rank (a)
      rank (0)
        a = 1.
      rank (1)
        a (1) = 1.
      rank default
        stop 1
    end select

  end procedure mp

end submodule child

submodule (parent : child) grandchild
end submodule grandchild
