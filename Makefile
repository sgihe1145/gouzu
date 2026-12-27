CXX ?= g++
PKGS := gtk+-3.0 pangocairo fontconfig libpulse-simple libpulse
CXXFLAGS := -std=c++17 -O2 -I src $(shell pkg-config --cflags $(PKGS))
LDLIBS := $(shell pkg-config --libs $(PKGS)) -lm
SRCS := src/main.cpp src/game.cpp src/data.cpp src/sequel_data.cpp src/sequel_part2.cpp src/sequel_part3.cpp src/render.cpp src/audio.cpp
all: gouzu
gouzu: $(SRCS) src/core.h src/chimes.h src/encounters.h $(wildcard src/pixel*.h)
	$(CXX) $(CXXFLAGS) $(SRCS) -o gouzu $(LDLIBS)
shots: gouzu
	./gouzu --shots screenshots
selftest: gouzu
	./gouzu --selftest
clean:
	rm -f gouzu
.PHONY: all shots selftest clean
