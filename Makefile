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

build/runtime_test: src/runtime/dispatch.c tests/runtime_test.c include/pq_runtime.h
	mkdir -p build
	$(CC) $(CFLAGS) -Iinclude src/runtime/dispatch.c tests/runtime_test.c -o $@
test: runtime-test
.PHONY: runtime-test
runtime-test: build/runtime_test
	./build/runtime_test

.PHONY: parity
parity:
	mkdir -p build
	$(CC) $(CFLAGS) -shared -fPIC -Iinclude src/runtime/dispatch.c -o build/runtime_parity.so
	$(PYTHON) tests/arm_leaf_parity.py build/runtime_parity.so

.PHONY: progress progress-check
progress:
	$(PYTHON) tools/progress.py
progress-check:
	$(PYTHON) tools/progress.py --check
