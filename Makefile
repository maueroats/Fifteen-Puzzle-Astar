CXXFLAGS=-O3

.PHONY: all clean
all: puzzle

puzzle: puzzle.o
	$(CXX) $(CXXFLAGS) -o $@ $< -lncurses

clean:
	rm -f *.o puzzle
