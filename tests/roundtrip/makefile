# Check that the source is recovered from the XML, with several sets of options. No reference is needed, so
# any Fortran file may be used:
#
#   make FILES="FILE|DIRECTORY ..."
#
# With -keep-going, statements which are not supported are kept too, so no file is excluded.
# #include lines are not processed, because many headers are missing.

FXTRAN ?= ../../bin/fxtran

FILES = ../f77 ../f95 ../f03 ../f23 ../statements ../OpenMP ../OpenMPTarget ../OpenACC src

# Not valid without the preprocessor
CPP_FILES = $(if $(filter src,$(FILES)),cpp/macros.F90)

OPTIONS = -no-include -keep-going

OPTIONS_cpp          =
OPTIONS_cpp-openacc  = -openacc -construct-tag
OPTIONS_openmp       = -no-cpp -openmp -openacc -construct-tag
OPTIONS_openmptarget = -no-cpp -openmp-target
OPTIONS_tags         = -no-cpp -encoding auto -code-tag -name-attr -show-lines -flat-expr -cray-pointer

TESTS = cpp cpp-openacc openmp openmptarget tags

.PHONY: all clean $(TESTS)

all: $(TESTS)

$(TESTS):
	@./roundtrip.pl --fxtran $(FXTRAN) --name $@ --options "$(OPTIONS) $(OPTIONS_$@)" \
	  $(FILES) $(if $(filter -no-cpp,$(OPTIONS_$@)),,$(CPP_FILES))

clean:
