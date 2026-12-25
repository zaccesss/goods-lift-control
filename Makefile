MCU     := atmega328p
F_CPU   := 16000000UL
PORT    ?= /dev/ttyACM0

AVRCXX  ?= avr-g++
CXX     ?= g++
SOURCES := src/main.cpp src/lift.cpp src/lcd.cpp
HEADERS := $(wildcard src/*.hpp tests/*.hpp)
WARN    := -Wall -Wextra -Wshadow -Werror

# the Homebrew simavr leaves out libelf, which only the unused ELF reader needs
ifeq ($(shell uname),Darwin)
STRIP_UNUSED := -Wl,-dead_strip
endif

SIM_CFLAGS ?= $(shell pkg-config --cflags simavr 2>/dev/null || echo -I/usr/include/simavr)
SIM_LIBS   ?= $(shell pkg-config --libs-only-L simavr 2>/dev/null) -lsimavr $(STRIP_UNUSED)

.PHONY: all test test-rules test-board flash clean

all: build/firmware.hex

build:
	mkdir -p build

build/firmware.elf: $(SOURCES) $(HEADERS) | build
	$(AVRCXX) -mmcu=$(MCU) -DF_CPU=$(F_CPU) -std=gnu++14 -Os -flto $(WARN) \
		-fno-exceptions -fno-rtti -o $@ $(SOURCES)
	avr-size $@

build/firmware.hex: build/firmware.elf
	avr-objcopy -O ihex -R .eeprom $< $@

build/test_rules_%: tests/test_lift.cpp src/lift.cpp $(HEADERS) | build
	$(CXX) -std=c++17 -O1 -g -fsanitize=address,undefined $(WARN) -DLEVELS=$* -o $@ tests/test_lift.cpp src/lift.cpp

build/test_board: tests/test_board.cpp $(HEADERS) | build
	$(CXX) -std=c++17 -O2 -o $@ tests/test_board.cpp $(SIM_CFLAGS) $(SIM_LIBS)

test: test-rules test-board

test-rules: build/test_rules_2 build/test_rules_5
	./build/test_rules_2
	./build/test_rules_5

test-board: build/test_board build/firmware.hex
	./build/test_board build/firmware.hex

flash: build/firmware.hex
	avrdude -c arduino -p $(MCU) -P $(PORT) -b 115200 -D -U flash:w:$<:i

clean:
	rm -rf build
