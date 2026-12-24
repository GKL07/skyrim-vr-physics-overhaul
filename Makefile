ZIG ?= zig
FLAGS = -std=c11 -Wall -Wextra -Werror -O2
.PHONY: test package
test:
	mkdir -p build
	$(CC) $(FLAGS) -Itests tests/simulation.c -o build/test
	./build/test
	$(CC) $(FLAGS) tests/startup.c -o build/test-startup
	./build/test-startup
	$(CC) $(FLAGS) -Itests tests/grip.c -o build/test-grip
	./build/test-grip
	$(CC) $(FLAGS) -Itests tests/wheel.c -lm -o build/test-wheel
	./build/test-wheel
build/SVRPhysics.dll: src/plugin.c src/skse.h src/higgs.h src/vr.h src/platform.h src/compat.h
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

.PHONY: grip
build/grip/SVRPhysics.dll: src/grip.c src/higgs.h src/skse.h src/platform.h
	mkdir -p build/grip
	$(ZIG) cc -target x86_64-windows-gnu $(FLAGS) -shared -s $< -lkernel32 -luser32 -o $@
grip: test build/grip/SVRPhysics.dll
	python3 installer/grip.py

.PHONY: wheel
build/wheel/SVRPhysics.dll: src/wheel.c src/guide.h src/damage.h src/tip.h src/feedback.h src/enchant.h src/strike.h src/combat.h src/vr.h src/higgs.h src/skse.h src/platform.h
	mkdir -p build/wheel
	$(ZIG) cc -target x86_64-windows-gnu $(FLAGS) -shared -s $< -lkernel32 -luser32 -o $@
wheel: test build/wheel/SVRPhysics.dll
	python3 installer/wheel.py
