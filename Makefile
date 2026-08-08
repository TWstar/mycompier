CXX ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -pedantic

mycompiler: lex.cpp syntax.cpp semantic.cpp lex.h
	$(CXX) $(CXXFLAGS) lex.cpp syntax.cpp semantic.cpp -o mycompiler

.PHONY: clean test

test: mycompiler
	./mycompiler examples/factorial.c factorial.s
	$(CC) -no-pie factorial.s -o factorial
	./factorial; test $$? -eq 120

clean:
	rm -f mycompiler factorial factorial.s
