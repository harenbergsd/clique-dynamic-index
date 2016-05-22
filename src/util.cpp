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
            Q.verts.push_back(v);
        }
        std::sort(Q.verts.begin(), Q.verts.end());  // needs to be sorted for set operations
    }
    
    
    void write_seeds(std::vector<vertex>& seeds)
    {
        FILE* fp = fopen(seed_path.c_str(), "wb");
        fwrite(&seeds[0], sizeof(seeds[0]), seeds.size(), fp);
        fclose(fp);
    }
    
    
    std::vector<vertex> load_seeds()
    {
        FILE* fp = fopen(seed_path.c_str(), "rb");
        
        // obtain number of vertices in file 
        fseek(fp, 0 , SEEK_END);
        vertex size = ftell(fp)/sizeof(vertex);
        rewind(fp);
        
        std::vector<vertex> seeds(size);
        if (fread(&seeds[0], sizeof(seeds[0]), size, fp) != size)
            exit(EXIT_FAILURE);
    
        return seeds;
    }

}
