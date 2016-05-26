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
    
    
    void write_seeds(std::unordered_set<vertex>& seeds)
    {
        std::vector<vertex> vec(seeds.begin(), seeds.end());
        FILE* fp = fopen(seed_path.c_str(), "wb");
        fwrite(&vec[0], sizeof(vec[0]), vec.size(), fp);
        fclose(fp);
    }
    
    
    std::unordered_set<vertex> load_seeds()
    {
        FILE* fp = fopen(seed_path.c_str(), "rb");
        
        // obtain number of vertices in file 
        fseek(fp, 0 , SEEK_END);
        vertex size = ftell(fp)/sizeof(vertex);
        rewind(fp);
        
        std::vector<vertex> vec(size);
        if (fread(&vec[0], sizeof(vec[0]), size, fp) != size)
            exit(EXIT_FAILURE);
        
        std::unordered_set<vertex> seeds(vec.begin(), vec.end());
        return seeds;
    }

}
