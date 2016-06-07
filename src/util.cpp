#include "util.h"

extern Query Q;
extern std::string seed_path;

namespace util
{
    void load_query(std::string filename)
    {
        std::string line;
        std::ifstream file(filename);
    
        std::getline(file, line);       // eta value is listed first
        Q.eta = strtoul(line.c_str(), NULL, 10);
        
        // Load the subsequent query vertices
        while (std::getline(file, line))
        {
            vertex v = strtoul(line.c_str(), NULL, 10);
            Q.verts.insert(v);
        }
    }
}
