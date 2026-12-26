SOURCES = $(wildcard *.F90 */*.F90)

OPTIONS = -no-include -openacc

# gang(dim:) is not supported; the others use names which begin with an underscore
REJECTED = \
  Tests/gang_dimensions.F90 \
  Tests/kernels_loop.F90 \
  versiontest.F90

include ../compare.mk
