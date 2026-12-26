
FXTRAN ?= ../../bin/fxtran

SOURCES = \
  f23_01_events.f90 \
  f23_02_do_concurrent.f90 \
  f23_03_conditional_expr.f90

XMLS = $(SOURCES:.f90=.f90.xml)

all: $(XMLS)

%.f90.xml: %.f90
	$(FXTRAN) $< -o $@
	@sed 's/ fxtran-version="[^"]*"//' $@ | diff - xml/$@

clean:
	\rm -f $(XMLS)
