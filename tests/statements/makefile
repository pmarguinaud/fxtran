# Statements which are not in the other directories; check that each type of statement of fxtran is
# in the references of at least one directory

SOURCES = $(wildcard *.F90)

OPTIONS = -construct-tag -cray-pointer

include ../compare.mk

# Types of the table FXTRAN_statement_list which are not Fortran statements: they are never recognised
NOT_FORTRAN = class-stmt end-class-stmt

.PHONY: types

all: types

types:
	@FXTRAN="$(FXTRAN)" ./types.sh $(NOT_FORTRAN)
