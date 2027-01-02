# Short commands for CMakeLists.txt

BUILD = build
JOBS ?= $(shell nproc 2>/dev/null || sysctl -n hw.ncpu)

stuntcarracer: FORCE
	@cmake -S . -B $(BUILD) -DCMAKE_BUILD_TYPE=Release > $(BUILD).log 2>&1 || { cat $(BUILD).log; exit 1; }
	@MAKEFLAGS=--no-print-directory cmake --build $(BUILD) -j$(JOBS)

test: stuntcarracer
	@ctest --test-dir $(BUILD) -j$(JOBS) --output-on-failure

install: stuntcarracer
	cmake --install $(BUILD)

clean:
	rm -rf $(BUILD) $(BUILD).log

FORCE:
.PHONY: test install clean FORCE
