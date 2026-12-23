ZIG ?= zig
FLAGS = -std=c11 -Wall -Wextra -Werror -O2
.PHONY: test package
test:
	mkdir -p build
	$(CC) $(FLAGS) -Itests tests/simulation.c -o build/test
	./build/test
	$(CC) $(FLAGS) tests/startup.c -o build/test-startup
	./build/test-startup
build/SVRPhysics.dll: src/plugin.c src/skse.h src/vr.h src/platform.h src/compat.h
	mkdir -p build
	$(ZIG) cc -target x86_64-windows-gnu $(FLAGS) -shared -s $< -lkernel32 -o $@
package: test build/SVRPhysics.dll
	python3 installer/package.py

.PHONY: diagnostic
build/startup/SVRPhysics.dll: src/startup.c src/skse.h
	mkdir -p build/startup
	$(ZIG) cc -target x86_64-windows-gnu $(FLAGS) -shared -s $< -lkernel32 -o $@
diagnostic: test build/startup/SVRPhysics.dll
	python3 installer/diagnostic.py
