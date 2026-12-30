CXX ?= g++
PKGS := gtk+-3.0 pangocairo fontconfig libpulse-simple libpulse sdl2
CXXFLAGS := -std=c++17 -O2 -I src $(shell pkg-config --cflags $(PKGS))
LDLIBS := $(shell pkg-config --libs $(PKGS)) -lm
SRCS := src/main.cpp src/game.cpp src/data.cpp src/sequel_data.cpp src/sequel_part2.cpp src/sequel_part3.cpp src/render.cpp src/audio.cpp
all: gouzu
gouzu: $(SRCS) $(wildcard src/*.h)
	$(CXX) $(CXXFLAGS) $(SRCS) -o gouzu $(LDLIBS)
shots: gouzu
	./gouzu --shots screenshots
selftest: gouzu
	./gouzu --selftest
balance-sweep: tools/balance_sweep.cpp $(filter-out src/main.cpp,$(SRCS)) $(wildcard src/*.h)
	mkdir -p .build
	$(CXX) $(CXXFLAGS) $(filter %.cpp,$^) -o .build/balance-sweep $(LDLIBS)
	.build/balance-sweep $(BALANCE_ARGS)
clean:
	rm -f gouzu .build/balance-sweep .build/hero-sweep
.PHONY: all shots selftest balance-sweep clean

hero-sweep: tools/hero_sweep.cpp $(filter-out src/main.cpp,$(SRCS)) $(wildcard src/*.h)
	mkdir -p .build
	$(CXX) $(CXXFLAGS) $(filter %.cpp,$^) -o .build/hero-sweep $(LDLIBS)
	.build/hero-sweep
.PHONY: hero-sweep
