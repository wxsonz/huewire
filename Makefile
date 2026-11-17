# Makefile: a thin wrapper over CMake (DESK-9). Manager's file.
# make check = build with -Werror, every test, the sanitizer run, qmllint
# (when the GUI is built), the column and style checks and the size check.
JOBS ?= $(shell tests/lib/cpus)
# ctest starts no new test while the load average is above LOAD, so checks
# in several worktrees at once (the swarm) share the cores, not swamp them
LOAD ?= $(shell tests/lib/cpus)
GUI ?= OFF

.PHONY: build build-nogui test asan lint columns style check clean

build:
	cmake -S . -B build -DCMAKE_BUILD_TYPE=RelWithDebInfo -DWITH_GUI=$(GUI)
	cmake --build build -j $(JOBS)

build-nogui:
	cmake -S . -B build -DCMAKE_BUILD_TYPE=RelWithDebInfo -DWITH_GUI=OFF
	cmake --build build -j $(JOBS)

test: build
	ctest --test-dir build --output-on-failure -j $(JOBS) \
		--test-load $(LOAD)

asan:
	cmake -S . -B build-asan -DCMAKE_BUILD_TYPE=Debug -DHW_ASAN=ON \
		-DWITH_GUI=OFF
	cmake --build build-asan -j $(JOBS)
	ctest --test-dir build-asan --output-on-failure -j $(JOBS) \
		--test-load $(LOAD)

lint:
	@if [ -d gui/qml ] && [ "$(GUI)" = ON ]; then qmllint gui/qml/*.qml; \
	else echo "lint: no GUI built, nothing to lint"; fi

# STYLE-8: every line of our C at most 80 columns, a tab counted as 4
columns:
	@bad=$$(git ls-files 'core/*.[ch]' 'sys/*.[ch]' 'cli/*.[ch]' \
		'gui/bridge/*.cpp' 'gui/bridge/*.h' | while read -r f; do \
		expand -t4 "$$f" | awk -v f="$$f" 'length > 80 \
		{ print f ":" NR ": " length " columns" }'; done); \
	if [ -n "$$bad" ]; then echo "$$bad"; echo "columns: FAIL (STYLE-8)"; \
	exit 1; fi; echo "columns: pass"

# STYLE-6 and the other rules a script can check
style:
	@python3 -I tests/lib/style_check.py

check: test asan lint columns style
	tests/lib/sizes

clean:
	rm -rf build build-asan
