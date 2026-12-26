TOP = ../..

FILES = $(wildcard ../f77/*.f ../f77/*.F ../f95/*.f90 ../f03/*.f90 ../f23/*.F90 ../OpenACC/Tests/*.F90)

all: threads.x
	LD_LIBRARY_PATH=$(TOP)/lib:$$LD_LIBRARY_PATH ./threads.x $(FILES)

threads.x: threads.c
	$(CC) -g -Wall $(CFLAGS) -I$(TOP)/include -o threads.x threads.c -L$(TOP)/lib -lfxtran -lpthread

clean:
	rm -f threads.x
