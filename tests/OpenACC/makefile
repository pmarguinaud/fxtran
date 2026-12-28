SOURCES = $(wildcard *.F90 */*.F90)

OPTIONS = -no-include -openacc

# Names which begin with an underscore
REJECTED = \
  Tests/kernels_loop.F90 \
  versiontest.F90

include ../compare.mk
