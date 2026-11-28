CXXFLAGS ?= -O2 -Wall
LDLIBS ?= -lncursesw

# Asciiverse: the game is built from the readable source, which carries
# our changes (PATCHES.md); tinytetris.cpp stays as Conor wrote it.
all: tinytetris

tinytetris: tinytetris-commented.cpp
	$(CXX) $(CXXFLAGS) -std=c++11 $(CPPFLAGS) $(LDFLAGS) -o $@ $< $(LDLIBS)

clean:
	rm -f tinytetris tinytetris-commented
