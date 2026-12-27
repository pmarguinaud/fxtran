#!/usr/bin/perl -w

use strict;
use FileHandle;
use Data::Dumper;

my @x = qw[
  a                                                              ASSIGNMENT
  abstract                                                       ABSTRACT
  ac                                                             AC
  access                                                         ACCESS
  action                                                         ACTION
  all                                                            ALL
  allocatable                                                    ALLOCATABLE
  allocate                                                       ALLOCATE
  allocators                                                     ALLOCATORS
  alt                                                            ALT
  ambiguous                                                      AMBIGUOUS
  ancestor                                                       ANCESTOR
  arg                                                            ARG
  arithmetic                                                     ARITHMETIC
  array                                                          ARRAY
  assign                                                         ASSIGN
  assigned                                                       ASSIGNED
  associate                                                      ASSOCIATE
  association                                                    ASSOCIATION
  assumed                                                        ASSUMED
  assume                                                         ASSUME
  assumes                                                        ASSUMES
  asynchronous                                                   ASYNCHRONOUS
  atomic                                                         ATOMIC
  attribute                                                      ATTRIBUTE
  backspace                                                      BACKSPACE
  begin                                                          BEGIN
  bind                                                           BIND
  binding                                                        BINDING
  block                                                          BLOCK
  bound                                                          BOUND
  barrier                                                        BARRIER
  broken                                                         BROKEN
  cache                                                          CACHE
  call                                                           CALL
  cancel                                                         CANCEL
  cancellation                                                   CANCELLATION
  case                                                           CASE
  change                                                         CHANGE
  character                                                      CHARACTER
  char                                                           CHAR
  chunk                                                          CHUNK
  class                                                          CLASS
  clause                                                         CLAUSE
  close                                                          CLOSE
  coarray                                                        COARRAY
  cobound                                                        COBOUND
  codimension                                                    CODIMENSION
  combiner                                                       COMBINER
  conditional                                                    CONDITIONAL
  coshape                                                        COSHAPE
  code                                                           CODE
  collapse                                                       COLLAPSE
  common                                                         COMMON
  complex                                                        COMPLEX
  component                                                      COMPONENT
  computed                                                       COMPUTED
  condition                                                      CONDITION
  connect                                                        CONNECT
  constant                                                       CONSTANT
  construct                                                      CONSTRUCT
  constructor                                                    CONSTRUCTOR
  contained                                                      CONTAINED
  contains                                                       CONTAINS
  contiguous                                                     CONTIGUOUS
  continue                                                       CONTINUE
  control                                                        CONTROL
  cosection                                                      COSECTION
  cray                                                           CRAY
  critical                                                       CRITICAL
  cycle                                                          CYCLE
  data                                                           DATA
  deallocate                                                     DEALLOCATE
  declare                                                        DECLARE
  defaultmap                                                     DEFAULTMAP
  depobj                                                         DEPOBJ
  decl                                                           DECL
  deferred                                                       DEFERRED
  defined                                                        DEFINED
  definition                                                     DEFINITION
  delete                                                         DELETE
  depend                                                         DEPEND
  derived                                                        DERIVED
  designator                                                     DESIGNATOR
  device                                                         DEVICE
  DIM                                                            DIMENSION
  dispatch                                                       DISPATCH
  distribute                                                     DISTRIBUTE
  do                                                             DO
  doacross                                                       DOACROSS
  dtio                                                           DTIO
  dummy                                                          DUMMY
  E                                                              EXPR
  elemental                                                      ELEMENTAL
  element                                                        ELEMENT
  else                                                           ELSE
  end                                                            END
  EN                                                             ENTITY
  enter                                                          ENTER
  entry                                                          ENTRY
  enum                                                           ENUM
  enumerator                                                     ENUMERATOR
  equivalence                                                    EQUIVALENCE
  error                                                          ERROR
  event                                                          EVENT
  exit                                                           EXIT
  explicit                                                       EXPLICIT
  extends                                                        EXTENDS
  external                                                       EXTERNAL
  fail                                                           FAIL
  file                                                           FILE
  filename                                                       FILENAME
  final                                                          FINAL
  finalizer                                                      FINALIZER
  flush                                                          FLUSH
  forall                                                         FORALL
  form                                                           FORM
  format                                                         FORMAT
  from                                                           FROM
  function                                                       FUNCTION
  fuse                                                           FUSE
  generic                                                        GENERIC
  G                                                              GLOBAL
  goto                                                           GOTO
  group                                                          GROUP
  groupprivate                                                   GROUPPRIVATE
  holds                                                          HOLDS
  hollerith                                                      HOLLERITH
  host                                                           HOST
  identifier                                                     IDENTIFIER
  if                                                             IF
  image                                                          IMAGE
  images                                                         IMAGES
  implicit                                                       IMPLICIT
  import                                                         IMPORT
  include                                                        INCLUDE
  induction                                                      INDUCTION
  init                                                           INIT
  input                                                          INPUT
  inquire                                                        INQUIRE
  inquiry                                                        INQUIRY
  integer                                                        INTEGER
  intent                                                         INTENT
  interchange                                                    INTERCHANGE
  interface                                                      INTERFACE
  internal                                                       INTERNAL
  interop                                                        INTEROP
  intrinsic                                                      INTRINSIC
  io                                                             IO
  is                                                             IS
  item                                                           ITEM
  iteration                                                      ITERATION
  iterator                                                       ITERATOR
  kernels                                                        KERNELS
  K                                                              KIND
  label                                                          LABEL
  LC                                                             LOCAL
  len                                                            LEN
  letter                                                         LETTER
  literal                                                        LITERAL
  locality                                                       LOCALITY
  lock                                                           LOCK
  logical                                                        LOGICAL
  loop                                                           LOOP
  lower                                                          LOWER
  LT                                                             LIST
  map                                                            MAP
  mapper                                                         MAPPER
  mark                                                           MARK
  mask                                                           MASK
  masked                                                         MASKED
  master                                                         MASTER
  memory                                                         MEMORY
  metadirective                                                  METADIRECTIVE
  modifier                                                       MODIFIER
  module                                                         MODULE
  named                                                          NAMED
  namelist                                                       NAMELIST
  nature                                                         NATURE
  N                                                              NAME
  nil                                                            NIL
  none                                                           NONE
  non_overridable                                                NON_OVERRIDABLE
  nopass                                                         NOPASS
  nothing                                                        NOTHING
  nowait                                                         NOWAIT
  NS                                                             NAMESPACE
  nullify                                                        NULLIFY
  numeric                                                        NUMERIC
  obj                                                            OBJECT
  omp                                                            OMP
  openacc                                                        OPENACC
  openmp                                                         OPENMP
  open                                                           OPEN
  op                                                             OPERATOR
  optional                                                       OPTIONAL
  ordered                                                        ORDERED
  output                                                         OUTPUT
  parallel                                                       PARALLEL
  parameter                                                      PARAMETER
  parens                                                         PARENS
  parent                                                         PARENT
  pass                                                           PASS
  pause                                                          PAUSE
  point                                                          POINT
  pointee                                                        POINTEE
  pointer                                                        POINTER
  pos                                                            POS
  post                                                           POST
  prefix                                                         PREFIX
  print                                                          PRINT
  private                                                        PRIVATE
  procedure                                                      PROCEDURE
  proc                                                           PROC
  program                                                        PROGRAM
  protected                                                      PROTECTED
  public                                                         PUBLIC
  pure                                                           PURE
  range                                                          RANGE
  rank                                                           RANK
  read                                                           READ
  real                                                           REAL
  recursive                                                      RECURSIVE
  reduction                                                      REDUCTION
  rename                                                         RENAME
  repeat                                                         REPEAT
  result                                                         RESULT
  return                                                         RETURN
  requires                                                       REQUIRES
  reverse                                                        REVERSE
  rewind                                                         REWIND
  routine                                                        ROUTINE
  R                                                              REF
  saved                                                          SAVED
  save                                                           SAVE
  scan                                                           SCAN
  section                                                        SECTION
  sections                                                       SECTIONS
  scope                                                          SCOPE
  selectcase                                                     SELECTCASE
  selectrank                                                     SELECTRANK
  selector                                                       SELECTOR
  select                                                         SELECT
  selecttype                                                     SELECTTYPE
  sequence                                                       SEQUENCE
  serial                                                         SERIAL
  set                                                            SET
  shape                                                          SHAPE
  share                                                          SHARE
  shared                                                         SHARED
  shutdown                                                       SHUTDOWN
  simd                                                           SIMD
  single                                                         SINGLE
  size                                                           SIZE
  specific                                                       SPECIFIC
  spec                                                           SPEC
  split                                                          SPLIT
  stripe                                                         STRIPE
  S                                                              SYMBOL
  star                                                           STAR
  stat                                                           STAT
  status                                                         STATUS
  step                                                           STEP
  stmt                                                           STMT
  stop                                                           STOP
  stride                                                         STRIDE
  string                                                         STRING
  submodule                                                      SUBMODULE
  subroutine                                                     SUBROUTINE
  subscript                                                      SUBSCRIPT
  sync                                                           SYNC
  target                                                         TARGET
  task                                                           TASK
  taskgraph                                                      TASKGRAPH
  taskgroup                                                      TASKGROUP
  taskloop                                                       TASKLOOP
  taskwait                                                       TASKWAIT
  taskyield                                                      TASKYIELD
  team                                                           TEAM
  teams                                                          TEAMS
  test                                                           TEST
  then                                                           THEN
  thread                                                         THREAD
  tile                                                           TILE
  threadprivate                                                  THREADPRIVATE
  trait                                                          TRAIT
  triplet                                                        TRIPLET
  T                                                              TYPE
  unit                                                           UNIT
  unlock                                                         UNLOCK
  unknown                                                        UNKNOWN
  unroll                                                         UNROLL
  update                                                         UPDATE
  upper                                                          UPPER
  user                                                           USER
  use                                                            USE
  value                                                          VALUE
  variant                                                        VARIANT
  volatile                                                       VOLATILE
  V                                                              VARIABLE
  wait                                                           WAIT
  where                                                          WHERE
  work                                                           WORK
  workdistribute                                                 WORKDISTRIBUTE
  write                                                          WRITE
];


{
  my $fhp = 'FileHandle'->new ('>../perl5/lib/fxtran/alpha.pm');
  $fhp->print (<< 'EOF');
package fxtran::alpha;

use strict;

EOF


  my %a2f = @x;
  for (values (%a2f))
    {
      $_ = lc ($_);
    }
  for my $k (keys (%a2f))
    {
      delete $a2f{$k} if ($k eq $a2f{$k});
    }
  my %f2a = reverse (%a2f);

  local $Data::Dumper::Terse = 1;
  local $Data::Dumper::Sortkeys = 1;
  $fhp->print ("my %U2S = %{");
  $fhp->print (&Dumper (\%f2a));
  $fhp->print ("};\n");
  $fhp->print ("my %S2U = %{");
  $fhp->print (&Dumper (\%a2f));
  $fhp->print ("};\n");
  $fhp->print (<< 'EOF');

sub lookupU2S
{
  my $x = shift;
  unless (exists ($U2S{$x}))
    {
      my @x = split (m/-/o, $x);
      $_ = $U2S{$_} || $_ for (@x);
      $U2S{$x} = join ('-', @x);
      $S2U{$U2S{$x}} = $x;
    }
  return $U2S{$x};
}

sub lookupS2U
{
  my $x = shift;
  unless (exists ($S2U{$x}))
    {
      my @x = split (m/-/o, $x);
      $_ = $S2U{$_} || $_ for (@x);
      $S2U{$x} = join ('-', @x);
      $U2S{$S2U{$x}} = $x;
    }
  return $S2U{$x};
}

1;
EOF
}


{
  my $fhh = 'FileHandle'->new ('>FXTRAN_ALPHA.h');

  $fhh->print (<< 'EOF');
#ifndef _FXTRAN_ALPHA_H
#define _FXTRAN_ALPHA_H


#define _S(x) FXTRAN_STRING_##x
#define H "-"
#define _T(x) x

EOF

  while (my ($str, $key) = splice (@x, 0, 2))
    {
      $fhh->printf ("#define FXTRAN_STRING_%-30s \"%s\"\n", $key, $str);
    }

  $fhh->print ("#endif\n");

}
