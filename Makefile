CXX      ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -O2
INC      = -Iinclude

bookshop: src/main.cpp $(wildcard include/*.h)
	$(CXX) $(CXXFLAGS) $(INC) src/main.cpp -o bookshop

run: bookshop
	./bookshop

clean:
	rm -f bookshop

.PHONY: run clean
