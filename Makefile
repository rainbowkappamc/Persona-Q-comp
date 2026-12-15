CC ?= cc
PYTHON ?= python3
CFLAGS ?= -std=c99 -O2 -Wall -Wextra -Werror
ROM ?= baserom/personaq.cci
.PHONY: all test inspect index reference clean
all: test
build/startup_test: src/runtime/startup.c tests/startup_test.c include/pq_startup.h
	mkdir -p build
	$(CC) $(CFLAGS) -Iinclude src/runtime/startup.c tests/startup_test.c -o $@
test: build/startup_test
	./build/startup_test
inspect:
	$(PYTHON) tools/inspect_cci.py "$(ROM)"
index:
	$(PYTHON) tools/index_code.py
reference:
	$(PYTHON) tools/make_reference.py
clean:
	rm -rf build
