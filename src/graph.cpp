#include "graph.h"

Graph::Graph() 
{
    nverts = 0;
    nedges = 0;
}


Graph::Graph(std::string filename)
{
    nverts = 0;
    nedges = 0;

    std::string line;
    std::ifstream file(filename);
    while (std::getline(file, line))
    {
        if (line[0] == '#') 
            continue;
        
        char* targetptr;
        vertex u = strtoul(line.c_str(), &targetptr, 10);
        vertex v = strtoul(targetptr, NULL, 10);
        
        add_edge(u,v);
    }

    for (auto &kv : adj_list)
        std::sort(kv.second.begin(), kv.second.end());
}


void Graph::add_edge(vertex u, vertex v)
{
    if (u == v) // disregard self links
        return;
    nedges ++;
    
    // Check if the vertex is already in the adjacency list
    if (adj_list.count(u) == 0) 
    {
        adj_list.insert({u,std::vector<vertex>()});
        nverts ++;
    }
    if (adj_list.count(v) == 0) 
    {
        adj_list.insert({v,std::vector<vertex>()});
        nverts ++;
    }
    
    adj_list[u].push_back(v);
    adj_list[v].push_back(u);
}

std::vector<vertex> Graph::verts()
{
    int index = 0;
    std::vector<vertex> verts(nverts);
    for (auto kv : adj_list)
    {
        verts[index++] = kv.first;
    }
    std::sort(verts.begin(), verts.end());
    return verts;
}


/* Simply prints the adjacency list to console (useful for debugging) */
void Graph::display()
{
    for (auto kv : adj_list)
    {
        std::cout << kv.first;
        for (auto v : kv.second)
            std::cout << " " << v;
        std::cout << std::endl;
    }
}
