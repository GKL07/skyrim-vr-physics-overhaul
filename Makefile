ZIG ?= zig
FLAGS = -std=c11 -Wall -Wextra -Werror -O2
.PHONY: test package
test:
	mkdir -p build
	$(CC) $(FLAGS) -Itests tests/simulation.c -o build/test
	./build/test
build/SVRPhysics.dll: src/plugin.c src/vr.h src/platform.h src/compat.h
	mkdir -p build
	$(ZIG) cc -target x86_64-windows-gnu $(FLAGS) -shared -s $< -lkernel32 -o $@
package: test build/SVRPhysics.dll
	python3 installer/package.py
