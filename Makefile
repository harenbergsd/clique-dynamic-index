DIR=./src/
CXX=g++
CXXFLAGS= -O3 -Wall -std=c++11 -g
OBJS= ${DIR}graph.o
HEADS= ${DIR}state.h ${DIR}bk_state.h ${DIR}graph.h


all: search convert

search: ${DIR}main.cpp ${OBJS} ${HEADS}
	g++ -std=c++11 -O3 -o $@ $< ${OBJS} ${CXXFLAGS}

convert: ${DIR}convert.cpp ${DIR}graph.o ${DIR}graph.h
	g++ -std=c++11 -O3 -o $@ $< ${DIR}graph.o ${CXXFLAGS}

%.o: %.cpp %.h
	$(CXX) -o $@ -c $< $(CXXFLAGS)

clean:
	rm -f ${DIR}*.o search
