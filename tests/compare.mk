# Compare the output of fxtran with the references of the directory xml/ ; to be included after
#
#   SOURCES  : files to parse
#   REJECTED : files among SOURCES which fxtran does not support, or which are not valid Fortran;
#              fxtran must stop with an error; they have no reference
#   OPTIONS  : options of fxtran
#
#   make            : compare; the output is kept (file.xml) when it differs from the reference
#   make -k         : the same, do not stop at the first failure
#   make reference  : write the references again; look at the result with git diff

FXTRAN ?= ../../build/bin/fxtran

XMLS = $(addsuffix .xml,$(filter-out $(REJECTED),$(SOURCES)))
ERRS = $(addsuffix .rejected,$(REJECTED))
REFS = $(addprefix xml/,$(XMLS))

NOVERSION = sed 's/ fxtran-version="[^"]*"//'

# References whose source file is missing
ORPHANS = $(filter-out $(REFS),$(wildcard xml/*.xml xml/*/*.xml))

# Always run the tests, as fxtran may have changed
.PHONY: all reference clean orphans $(XMLS) $(ERRS) $(REFS)

all: $(XMLS) $(ERRS) orphans
	@echo "ok     : $(notdir $(CURDIR)), $(words $(XMLS)) files compared, $(words $(ERRS)) rejected as expected"

$(XMLS): %.xml: %
	@$(FXTRAN) $(OPTIONS) -o $@ $< && $(NOVERSION) $@ | diff xml/$@ - && rm -f $@ \
	  || { echo "FAILED : $<"; exit 1; }

$(ERRS): %.rejected: %
	@$(FXTRAN) $(OPTIONS) -o /dev/null $< > /dev/null 2>&1; rc=$$?; case $$rc in \
	  1) ;; \
	  0) echo "FAILED : $< : parsed now, remove it from REJECTED and add a reference"; exit 1;; \
	  *) echo "FAILED : $< : status $$rc instead of an error"; exit 1;; \
	esac

orphans:
	@[ -z "$(ORPHANS)" ] || { echo "FAILED : no source file for $(ORPHANS)"; exit 1; }

reference: $(REFS)

$(REFS): xml/%.xml: %
	@mkdir -p $(@D)
	@$(FXTRAN) $(OPTIONS) -o $@.new $< && $(NOVERSION) $@.new > $@ && rm -f $@.new

clean:
	\rm -f $(XMLS)
