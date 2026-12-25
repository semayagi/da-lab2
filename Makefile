filename=report
CXX ?= g++
CXXFLAGS ?= -std=c++23 -O2 -Wall -Wextra -Wpedantic -Werror
PROGRAM = suffix_tree

.PHONY: pdf clean program

program: $(PROGRAM)

$(PROGRAM): inc/suffix_tree.cpp
	$(CXX) $(CXXFLAGS) $< -o $@

pdf:
	pdflatex -interaction=nonstopmode ${filename}.tex
	pdflatex -interaction=nonstopmode ${filename}.tex

clean:
	rm -f ${filename}.{pdf,log,aux,out}
	rm -f $(PROGRAM)
