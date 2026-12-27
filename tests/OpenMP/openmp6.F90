! Directives and clauses of OpenMP 5 and 6; tests/OpenMPTarget uses this file too
MODULE M
  USE OMP_LIB
  TYPE T
    REAL :: X, Y
    REAL, POINTER :: PTR (:)
  END TYPE
  REAL, SAVE :: G1, G2, G3
  COMMON /C1/ A1, A2

!$omp requires unified_shared_memory, reverse_offload, atomic_default_mem_order (seq_cst)
!$omp requires self_maps device_safesync
!$omp groupprivate (G1, G2) device_type (nohost)
!$omp threadprivate (/C1/, G3)
!$omp assumes no_openmp no_openmp_routines, no_openmp_constructs no_parallelism
!$omp assumes absent (target teams, task) contains (parallel do) holds (N > 0)

!$omp declare reduction (MERGE1 : T : OMP_OUT = ADD (OMP_OUT, OMP_IN)) initializer (OMP_PRIV = T (0., 0.))
!$omp declare reduction (+ : TYPE (T), REAL (KIND=8), INTEGER : SUB (OMP_OUT, OMP_IN)) &
!$omp &  initializer (INIT (OMP_PRIV, OMP_ORIG))
!$omp declare_reduction (.OP. : T) combiner (OMP_OUT = OMP_OUT .OP. OMP_IN)
!$omp declare_induction (NEXT : T) inductor (OMP_VAR = NEXT (OMP_VAR, OMP_STEP)) collector (OMP_STEP * OMP_IDX)
!$omp declare mapper (T :: V) map (V, V%PTR (:N))
!$omp declare mapper (DEEP : TYPE (T) :: V) map (tofrom : V%X)
!$omp declare_mapper (default : T :: V) map (V%Y)

CONTAINS

SUBROUTINE S (A, B, N, P)
  REAL :: A (N), B (N)
!$omp declare target
!$omp declare target (S, /C1/)
!$omp declare target enter (S) link (G1), device_type (any) indirect
!$omp declare_target local (G2) indirect (.TRUE.)
!$omp declare simd (S) uniform (N) linear (P) simdlen (8) inbranch
!$omp declare_simd notinbranch
!$omp declare variant (V1) match (construct={teams, parallel, do, simd (simdlen (8), uniform (N))})
!$omp declare variant (S : V2) match (device={kind (gpu), isa ("avx512f", sse)}, &
!$omp &  implementation={vendor (score (10) : llvm), extension (match_any)}, user={condition (N > 10)})
!$omp declare_variant (V3) match (target_device={device_num (1), arch ("nvptx")}) &
!$omp &  adjust_args (need_device_ptr : A, B) append_args (interop (target, targetsync))
!$omp allocate (A, B) allocator (OMP_HIGH_BW_MEM_ALLOC) align (64)
!$omp allocate

!$omp barrier

!$omp parallel, private (I), shared (A), allocate (allocator (OMP_DEFAULT_MEM_ALLOC), align (64) : I) proc_bind (spread)
!$omp cancel parallel
!$omp cancel do if (cancel : N > 10)
!$omp cancellation point do
!$omp cancellation_point taskgroup
!$omp end parallel
!$omp parallel num_threads (strict : 4, 2) severity (warning) message ("Threads") default (private) safesync (2)
!$omp end parallel

!$omp do collapse (2) ordered (2) order (reproducible : concurrent) schedule (monotonic, simd : dynamic, 4) &
!$omp & lastprivate (conditional : X) reduction (inscan, + : X, B (1:N)) allocate (X)
!$omp scan inclusive (X)
!$omp scan init_complete
!$omp ordered doacross (sink : I-1, J) threads
!$omp end ordered
!$omp ordered depend (source)
!$omp end do nowait
!$omp do simd safelen (4) nontemporal (A) aligned (A, B : 64) reduction (original (shared), .AND. : L)
!$omp end do simd
!$omp do induction (step (2), * : X)
!$omp simd simdlen (4) if (simd : N > 4) order (concurrent)
!$omp end simd
!$omp loop bind (thread)
!$omp end loop

!$omp sections
!$omp section
!$omp end sections nowait
!$omp single copyprivate (X)
!$omp end single
!$omp scope reduction (+ : X)
!$omp end scope nowait
!$omp masked filter (1)
!$omp end masked
!$omp master
!$omp end master
!$omp critical (NAME) hint (OMP_SYNC_HINT_CONTENDED)
!$omp end critical (NAME)

!$omp atomic compare capture fail (relaxed) weak
!$omp end atomic
!$omp atomic read seq_cst
!$omp atomic write, release hint (0)
!$omp atomic update acq_rel memscope (device)
!$omp flush
!$omp flush (A, /C1/)
!$omp flush acq_rel
!$omp flush release (A, B)

!$omp task depend (iterator (I = 1:N), in : A (I)) affinity (iterator (I = 1:N) : A (I)) detach (EVT) untied mergeable &
!$omp & final (N < 2) priority (2) threadset (omp_pool) transparent (omp_impex) replayable
!$omp end task
!$omp task affinity (A) depend (out : /C1/, B) depend (depobj : O)
!$omp end task
!$omp taskloop grainsize (strict : 4) nogroup in_reduction (+ : X)
!$omp task_iteration affinity (A)
!$omp end taskloop
!$omp taskloop simd num_tasks (strict : 4)
!$omp end taskloop simd
!$omp taskgroup task_reduction (+ : X) allocate (A)
!$omp end taskgroup
!$omp taskwait depend (in : A) nowait
!$omp taskyield
!$omp taskgraph graph_id (3) graph_reset (.TRUE.)
!$omp end taskgraph
!$omp depobj (O) depend (inout : A)
!$omp depobj (O) update (in)
!$omp depobj (O) destroy
!$omp parallel master taskloop
!$omp end parallel master taskloop
!$omp parallel master taskloop simd
!$omp end parallel master taskloop simd

!$omp target map (mapper (DEEP), always, tofrom : A, B (1:N)) map (iterator (I = 1:N), to : B (I)) map (/C1/) &
!$omp & has_device_addr (A (:)) is_device_ptr (P) uses_allocators (traits (TR), memspace (MS) : AL) defaultmap (none : scalar) &
!$omp & device (ancestor : 1) dyn_groupprivate (fallback (abort) : 1024) nowait
!$omp teams num_teams (4 : 2*N) thread_limit (8)
!$omp distribute dist_schedule (static, 4)
!$omp end distribute
!$omp end teams
!$omp end target
!$omp target uses_allocators (AL, AM (TR))
!$omp end target
!$omp target data use_device_addr (A) use_device_ptr (P)
!$omp end target data
!$omp target_data map (to : A)
!$omp end target_data
!$omp target enter data map (to : A)
!$omp target_enter_data map (to : A)
!$omp target exit data map (release : A)
!$omp target_exit_data map (delete : A)
!$omp target update to (present, mapper (DEEP) : A) from (iterator (I = 1:N) : B (I))
!$omp target_update to (A)
!$omp target loop
!$omp end target loop
!$omp target teams workdistribute
!$omp end target teams workdistribute
!$omp teams workdistribute
!$omp end teams workdistribute
!$omp workdistribute
!$omp end workdistribute

!$omp interop init (prefer_type ("cuda", 3), targetsync : OBJ) device (0) depend (inout : A) nowait
!$omp interop use (OBJ), destroy (OBJ)
!$omp dispatch novariants (N < 10) nocontext (.TRUE.) interop (OBJ) device (1)
!$omp end dispatch nowait

!$omp metadirective when (device={arch ("nvptx")}, user={condition (N > 10)} : target teams distribute parallel do map (A)) &
!$omp &             when (implementation={requires (unified_address)} : ) &
!$omp &             otherwise (parallel do default (none) shared (A, B))
!$omp begin metadirective when (user={condition (dynamic)} : parallel) default (nothing)
!$omp end metadirective
!$omp nothing
!$omp error at (execution) severity (fatal) message ("Error")
!$omp assume holds (N > 0)
!$omp end assume

!$omp tile sizes (4, 8) apply (grid : parallel do, nothing) apply (unroll partial (2), reverse)
!$omp end tile
!$omp stripe sizes (4)
!$omp end stripe
!$omp unroll full
!$omp unroll partial
!$omp end unroll
!$omp interchange permutation (2, 1)
!$omp end interchange
!$omp reverse
!$omp end reverse
!$omp split counts (4, OMP_FILL, 4)
!$omp end split
!$omp fuse looprange (1, 2)
!$omp end fuse

!$omp allocators allocate (allocator (AL), align (64) : C) allocate (AL : D) allocate (E, F)
!$omp end allocators

! Combined directives

!$omp distribute parallel do private (I)
!$omp end distribute parallel do
!$omp distribute parallel do simd private (I)
!$omp end distribute parallel do simd
!$omp distribute simd private (I)
!$omp end distribute simd
!$omp master taskloop private (I)
!$omp end master taskloop
!$omp master taskloop simd private (I)
!$omp end master taskloop simd
!$omp parallel do simd private (I)
!$omp end parallel do simd
!$omp parallel loop private (I)
!$omp end parallel loop
!$omp parallel workshare private (I)
!$omp end parallel workshare
!$omp target parallel do simd private (I)
!$omp end target parallel do simd
!$omp target parallel loop private (I)
!$omp end target parallel loop
!$omp target simd private (I)
!$omp end target simd
!$omp target teams distribute private (I)
!$omp end target teams distribute
!$omp target teams distribute parallel do private (I)
!$omp end target teams distribute parallel do
!$omp target teams distribute parallel do simd private (I)
!$omp end target teams distribute parallel do simd
!$omp target teams distribute simd private (I)
!$omp end target teams distribute simd
!$omp target teams loop private (I)
!$omp end target teams loop
!$omp teams distribute private (I)
!$omp end teams distribute
!$omp teams distribute parallel do private (I)
!$omp end teams distribute parallel do
!$omp teams distribute parallel do simd private (I)
!$omp end teams distribute parallel do simd
!$omp teams distribute simd private (I)
!$omp end teams distribute simd
!$omp teams loop private (I)
!$omp end teams loop
END SUBROUTINE

END MODULE
