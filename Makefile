CXX = clang++
CXXFLAGS = -O0 -Wall

scheduler: src/*.cpp
	$(CXX) $(CXXFLAGS) src/*.cpp -o mmu

clean:
	rm -f mmu