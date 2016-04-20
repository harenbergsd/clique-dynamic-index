#include <string>

typedef unsigned long ulong;


class Graph {
    public:
        int nverts;
        int nedges;
        
        Graph();
        Graph(std::string filename);
                       
        void display();
};
