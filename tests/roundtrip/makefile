# Check that the source is recovered from the XML, with several sets of options. No reference is needed, so
# any Fortran file may be used:
#
#   make FILES="FILE|DIRECTORY ..."
#
# With -keep-going, statements which are not supported are kept too, so no file is excluded.
# #include lines are not processed, because many headers are missing, except in the test include.

FXTRAN ?= ../../build/bin/fxtran

FILES = ../f77 ../f95 ../f03 ../f23 ../statements ../OpenMP ../OpenMPTarget ../OpenACC src

# Not valid without the preprocessor
CPP_FILES = $(if $(filter src,$(FILES)),cpp/macros.F90)

OPTIONS = -no-include -keep-going

OPTIONS_cpp          =
OPTIONS_cpp-openacc  = -openacc -construct-tag
OPTIONS_openmp       = -no-cpp -openmp -openacc -construct-tag
OPTIONS_openmptarget = -no-cpp -openmp-target
OPTIONS_tags         = -no-cpp -encoding auto -code-tag -name-attr -show-lines -flat-expr -cray-pointer

TESTS = cpp cpp-openacc openmp openmptarget tags include

.PHONY: all clean $(TESTS)

all: $(TESTS)

include: OPTIONS = -keep-going -I include
include: FILES = $(wildcard include/*.F90 include/*.F)
include: CPP_FILES =

$(TESTS):
	@./roundtrip.pl --fxtran $(FXTRAN) --name $@ --options "$(OPTIONS) $(OPTIONS_$@)" \
	  $(FILES) $(if $(filter -no-cpp,$(OPTIONS_$@)),,$(CPP_FILES))

clean:
