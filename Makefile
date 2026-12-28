SRC  = $(wildcard drivers/*.c)
WARN = -std=c11 -Wall -Wextra -Wconversion -Werror
RENODE_TEST ?= renode-test

all: build/firmware.elf

build/firmware.elf: $(SRC) app/*.c drivers/*.h app/*.h app/link.ld
	@mkdir -p build
	arm-none-eabi-gcc -mcpu=cortex-m4 -mthumb -Os -g $(WARN) -ffunction-sections -Wl,--gc-sections --specs=nano.specs \
	  -nostartfiles -Wl,--no-warn-rwx-segments -T app/link.ld -o $@ $(SRC) app/*.c
	arm-none-eabi-size $@

test-host: build/test_drivers
	./build/test_drivers > build/host.txt; r=$$?; cat build/host.txt; exit $$r

build/test_drivers: $(SRC) app/si7021.c tests/host/test_drivers.c drivers/*.h
	@mkdir -p build
	gcc -g -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined -o $@ $(SRC) app/si7021.c tests/host/test_drivers.c

test-renode: build/firmware.elf
	$(RENODE_TEST) -r build tests/renode/drivers.robot

report:
	python3 tools/report.py

clean:
	rm -rf build
.PHONY: all test-host test-renode report clean
