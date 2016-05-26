#include "graph.h"

#pragma once


class Query
{
    public:
        std::unordered_set<vertex> verts;
        vertex eta;
};


namespace util
{
    std::unordered_set<vertex> load_seeds();
    void write_seeds(std::unordered_set<vertex>&);
    void load_query(std::string filename);
    

    inline std::unordered_set<vertex>
    intersection(const std::unordered_set<vertex>& S1, const std::unordered_set<vertex>& S2)
    {
        if (S2.size() < S1.size())
            return intersection(S2, S1);
        
        std::unordered_set<vertex> inter(S1.size());
        for (vertex v : S1)
            if (S2.find(v) != S2.end())
                inter.insert(v);
        return inter;
    }
    

    inline std::unordered_set<vertex>
    difference(std::unordered_set<vertex>& S1, std::unordered_set<vertex>& S2)
    {
        std::unordered_set<vertex> diff(S1);
        if (S1.size() <= S2.size())
        {
            for (vertex v : S1)
                if (S2.find(v) != S2.end())
                    diff.erase(v);
        }
        else // S2.size() < S1.size()
        {
            for (vertex v : S2)
                if (diff.find(v) != diff.end())
                    diff.erase(v);
        }
        return diff;
    }
}
