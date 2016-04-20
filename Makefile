DIR=./src/
CXX=g++
CXXFLAGS= -O3 -Wall -std=c++11

all: search 

search: ${DIR}graph.o ${DIR}main.cpp
	g++ -std=c++11 -O3 ${DIR}main.cpp -o search

%.o: %.cpp %.h
	$(CXX) -o $@ -c $< $(CXXFLAGS)

clean:
	rm -f ${DIR}*.o search
