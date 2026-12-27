# With make -k, all the tests are run even if some of them fail

DIRS = f77 f95 f03 f23 statements OpenMP OpenMPTarget OpenACC roundtrip robustness threads

.PHONY: all clean $(DIRS)

all: $(DIRS)

$(DIRS):
	$(MAKE) -C $@

clean:
	for d in $(DIRS); do $(MAKE) -C $$d clean || exit 1; done
