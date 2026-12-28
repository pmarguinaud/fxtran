SOURCES = $(wildcard */*.f */*.f90)

OPTIONS = -no-include -openmp-target

# Not valid (IF without a statement)
REJECTED = \
  program_control/standalone.1.f90

include ../compare.mk
