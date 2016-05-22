#include "graph.h"

#pragma once


class Query
{
    public:
        std::vector<vertex> verts;
        vertex eta;
};


namespace util
{
    std::vector<vertex> load_seeds();
    void write_seeds(std::vector<vertex>&);
    void load_query(std::string filename);
    
    inline std::vector<vertex> intersection(std::vector<vertex> &S1, std::vector<vertex> &S2)
    {
        std::vector<vertex> inter(S1.size());
        auto it = set_intersection(S1.begin(), S1.end(),
                                   S2.begin(), S2.end(), inter.begin());
        inter.resize(it - inter.begin());
        return inter;
    }
    
    
    inline std::vector<vertex> difference(std::vector<vertex> &S1, std::vector<vertex> &S2)
    {
        std::vector<vertex> diff(S1.size());
        auto it = set_difference(S1.begin(), S1.end(),
                                 S2.begin(), S2.end(), diff.begin());
        diff.resize(it - diff.begin());
        return diff;
    }
}
