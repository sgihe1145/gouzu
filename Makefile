CXX ?= g++
PKGS := gtk+-3.0 pangocairo fontconfig libpulse-simple libpulse sdl2
CXXFLAGS := -std=c++17 -O2 -I src $(shell pkg-config --cflags $(PKGS))
LDLIBS := $(shell pkg-config --libs $(PKGS)) -lm
SRCS := src/main.cpp src/game.cpp src/data.cpp src/sequel_data.cpp src/sequel_part2.cpp src/sequel_part3.cpp src/render.cpp src/audio.cpp
NET=.build/net/linux
CXXFLAGS += -DGOUZU_RAID -DJUICE_STATIC -DSODIUM_STATIC -I$(NET)/include
LDLIBS += $(NET)/lib/libjuice.a $(NET)/lib/libsodium.a -pthread -lcurl
all: gouzu
$(NET)/ok:
	bash raid/deps.sh linux
gouzu hero-sweep balance-sweep raid-test: $(wildcard p2p/*.h raid/*.h) | $(NET)/ok
raid-test: raid/test.cpp $(filter-out src/main.cpp src/render.cpp src/audio.cpp src/game.cpp,$(SRCS))
	$(CXX) $(CXXFLAGS) $(filter %.cpp,$^) -o .build/check-raid $(LDLIBS)
	.build/check-raid
.PHONY: raid-test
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

raid-nat-test: raid-test
	python3 -B raid/nat_test.py .build/check-raid
TURN_FLAGS=-iquote $(NET)/libjuice-1.7.6/src -Wl,--wrap=conn_send,--wrap=agent_conn_recv
TURN_LIBS=.build/net/turn/libjuice.a $(NET)/lib/libsodium.a -pthread
.build/net/turn/libjuice.a: $(NET)/ok
	cmake -S $(NET)/libjuice-1.7.6 -B .build/net/turn -DBUILD_SHARED_LIBS=OFF -DNO_TESTS=ON -DNO_SERVER=OFF
	cmake --build .build/net/turn -j2
raid-relay-test: .build/net/turn/libjuice.a
	$(CXX) $(CXXFLAGS) $(TURN_FLAGS) raid/relay_test.cpp -o .build/relay-test $(TURN_LIBS)
	.build/relay-test
.PHONY: raid-nat-test raid-relay-test

MUSIC_DATA=src/data.cpp src/sequel_data.cpp src/sequel_part2.cpp src/sequel_part3.cpp
music-test: $(NET)/ok
	$(CXX) $(CXXFLAGS) tools/test_music.cpp $(MUSIC_DATA) -o .build/check-music $(LDLIBS)
	.build/check-music
score:
	mkdir -p .build/score
	$(CXX) -std=c++17 -O3 -I src tools/render_score.cpp -o .build/render-score
	.build/render-score .build/score > .build/score/tracks.tsv
.PHONY: music-test score

# Standalone TURN experiment. Building and local tests do not use a paid account.
turn-trial: .build/net/turn/libjuice.a
	$(CXX) $(CXXFLAGS) $(TURN_FLAGS) raid/turn_trial.cpp $(MUSIC_DATA) -Wl,--wrap=juice_send -o .build/turn-trial $(TURN_LIBS)
.PHONY: turn-trial

# Opt in only on a relay you administer. Opens five seats and simulates two handovers.
.PHONY: raid-stream-test raid-story-test
RAID_SIM = src/game.cpp raid/test_audio.cpp $(MUSIC_DATA)
raid-story-test: raid/story_test.cpp $(RAID_SIM) $(wildcard p2p/*.h raid/*.h src/*.h) | $(NET)/ok
	$(CXX) $(CXXFLAGS) $(filter %.cpp,$^) -o .build/check-story $(LDLIBS)
	.build/check-story
	.build/check-story --no-dodge

raid-stream-test: raid/stream_test.cpp $(RAID_SIM) $(wildcard p2p/*.h raid/*.h) | $(NET)/ok
	@test -n "$(RELAY_ORIGIN)" || { echo 'Set RELAY_ORIGIN to your relay HTTPS origin'; exit 2; }
	$(CXX) $(CXXFLAGS) -DGOUZU_TEST_UDP_LOSS $(filter %.cpp,$^) -Wl,--wrap=juice_send -o .build/check-stream $(LDLIBS)
	.build/check-stream "$(RELAY_ORIGIN)"

.PHONY: growth-sweep
growth-sweep: tools/growth_sweep.cpp $(filter-out src/main.cpp,$(SRCS)) $(wildcard src/*.h raid/*.h) | $(NET)/ok
	$(CXX) $(CXXFLAGS) $(filter %.cpp,$^) -o .build/growth-sweep $(LDLIBS)
	.build/growth-sweep
