# Makefile: a thin wrapper over CMake (DESK-9). Manager's file.
# make check = build with -Werror, every test, the sanitizer run, qmllint
# (when the GUI is built), and the size check.
JOBS ?= $(shell nproc)
GUI ?= OFF

.PHONY: build build-nogui test asan lint check clean

build:
	cmake -S . -B build -DCMAKE_BUILD_TYPE=RelWithDebInfo -DWITH_GUI=$(GUI)
	cmake --build build -j $(JOBS)

build-nogui:
	cmake -S . -B build -DCMAKE_BUILD_TYPE=RelWithDebInfo -DWITH_GUI=OFF
	cmake --build build -j $(JOBS)

test: build
	ctest --test-dir build --output-on-failure -j $(JOBS)

asan:
	cmake -S . -B build-asan -DCMAKE_BUILD_TYPE=Debug -DHW_ASAN=ON \
		-DWITH_GUI=OFF
	cmake --build build-asan -j $(JOBS)
	ctest --test-dir build-asan --output-on-failure -j $(JOBS)

lint:
	@if [ -d gui/qml ] && [ "$(GUI)" = ON ]; then qmllint gui/qml/*.qml; \
	else echo "lint: no GUI built, nothing to lint"; fi

check: test asan lint
	team/bin/sizes

clean:
	rm -rf build build-asan
