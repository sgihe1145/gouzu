# Optional lab. Invoke from the repository root with make -f p2p/Makefile.
OUT := .build/p2p
CXX ?= g++
GTK := gtk+-3.0 pangocairo fontconfig
ICE_FLAGS ?= $(shell pkg-config --cflags libsodium)
ICE_LIBS ?= -ljuice $(shell pkg-config --libs libsodium)
CPPFLAGS += -DGOUZU_P2P -I src $(shell pkg-config --cflags $(GTK)) $(ICE_FLAGS)
CXXFLAGS += -std=c++17 -O2 -MMD -MP -pthread
LDLIBS += $(ICE_LIBS) $(shell pkg-config --libs $(GTK)) -pthread
OBJ := $(addprefix $(OUT)/,game.o render.o data.o sequel_data.o sequel_part2.o sequel_part3.o audio_stub.o lab.o)
vpath %.cpp p2p src
$(OUT)/lab: $(OBJ)
	$(CXX) $^ -o $@ $(LDLIBS)
$(OUT)/%.o: %.cpp
	@mkdir -p $(OUT)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@
-include $(OBJ:.o=.d)
.PHONY: test
test: $(OUT)/lab
	python3 -B p2p/pair_test.py $<
	python3 -B p2p/pair_test.py $< --nat
