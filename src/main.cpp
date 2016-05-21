#include <fstream>
#include <time.h>
#include <functional>
#include <string.h>
#include "graph.h"
#include "state.h"
#include "bk_state.h"
#include "util.h"

std::string data_path = "";
std::string query_path = "";
std::string output_path = "results.out";
std::string state_path = "states.bin";
std::string seed_path = "seeds.bin";
Query Q;
std::function<std::list<State*>(bool,bool,std::vector<vertex>&)> initialize= &BK_State::initialize;
bool load_state_table = false;
bool update_state_table = false;
bool print_metrics = false;


void usage(char* prog_name, const char* more)
{
    std::cerr << more;
    std::cerr << "usage: " << prog_name << " <data_path> [-o output_path] [-q query_path] [-a algo] [-l] [-v]\n" << std::endl;
    std::cerr << "-o path to output results" << std::endl;
    std::cerr << "-a algorithm: 'bk'" << std::endl;
    std::cerr << "-q query path" << std::endl;
    std::cerr << "-l this flag indicates whether to load the state table at states.bin" << std::endl;
    std::cerr << "-u this flag indicates whether to update the state table" << std::endl;
    std::cerr << "-v this flag indicates whether to print the metrics" << std::endl;
    exit(0);
}


void parse_args(int argc, char** argv)
{
    if (argc<1)
        usage(argv[0], "Incorrect number of arguments\n");
    
    for (int i=1; i<argc; i++) 
    {
        if(argv[i][0] == '-') 
        {
            switch(argv[i][1])
            {
                case 'q':
                    query_path = argv[++i];
                    break;
                case 'o':
                    output_path = argv[++i];
                    break;
                case 'a':
                    if (strcmp(argv[i+1],"bk") == 0)
                        initialize = &BK_State::initialize;
                    else
                        usage(argv[0], "Invalid algorithm selection\n");
                    i ++;
                    break;
                case 'v':
                    print_metrics = true;
                    break;
                case 'l':
                    load_state_table = true;
                    break;
                case 'u':
                    update_state_table = true;
                    break;
            }
        } 
        else 
        {
            if (data_path == "")
            {
                data_path = argv[i];
                if (data_path.back() == '/')    // if directory, remove the last /
                    data_path = data_path.substr(0, data_path.length()-1);
            }
            else
                usage(argv[0], "More than one filename\n");
        }
    }
    if (data_path == "")
        usage(argv[0], "No input file has been provided\n");
}





int main(int argc, char* argv[])
{
    // Handle arguments
    parse_args(argc, argv);
    if (query_path != "")
        util::load_query(query_path);
    
    // Initialize timers
    timespec start_total, end_total;
    timespec start_initialize, end_initialize;
    clock_gettime(CLOCK_REALTIME, &start_total);
    long unsigned num_visited = 0;

    // Initialize frontier
    clock_gettime(CLOCK_REALTIME, &start_initialize);
    std::vector<vertex>& new_seeds = Q.verts;
    if (load_state_table)
    {
        std::vector<vertex> prev_seeds = util::load_seeds(seed_path);
        new_seeds = util::difference(Q.verts, prev_seeds);
        if (update_state_table)
        {
            std::vector<vertex> seeds(prev_seeds.size()+new_seeds.size());
            std::merge(prev_seeds.begin(), prev_seeds.end(), new_seeds.begin(), new_seeds.end(), seeds.begin());

        }
    }
    for (vertex v : new_seeds)
        std::cout << " " << v;
    std::cout << std::endl;
    exit(0);
    std::list<State*> frontier = initialize(update_state_table, load_state_table, new_seeds);
    clock_gettime(CLOCK_REALTIME, &end_initialize);

    // Open output paths
    std::ofstream ofile;
    ofile.open(output_path);
    FILE* state_table = NULL;
    if (update_state_table)
    {
        if (load_state_table)   // we have already written some states
            state_table = fopen(state_path.c_str(), "ab");
        else
            state_table = fopen(state_path.c_str(), "wb");
    }
    
    // Generic graph search algorithm
    while (!frontier.empty()) 
    {
        num_visited ++;
        State* state = frontier.back();
        frontier.pop_back();
        if (state->is_goal())
        {
            state->output(ofile);
            if (update_state_table)
                state->serialize(state_table);
        }
        else 
        {
            for (State* child : state->successors())
            {
                if (!child->is_valid())
                {
                    if (update_state_table)
                        child->serialize(state_table);
                    delete child;
                }
                else
                    frontier.push_back(child);
            }
        }
        delete state;
    }
    
    // Close files
    if (update_state_table)
        fclose(state_table);   

    // Print metrics
    clock_gettime(CLOCK_REALTIME, &end_total);
    double total_time = (end_total.tv_sec-start_total.tv_sec)+
                        (double)(end_total.tv_nsec-start_total.tv_nsec)/1000000000;
    double initialize_time = 0.0;
    if (load_state_table)
        initialize_time = (end_initialize.tv_sec-start_initialize.tv_sec)+
                          (double)(end_initialize.tv_nsec-start_initialize.tv_nsec)/1000000000;
    
    std::cout.precision(3);
    if (print_metrics)
    {
        std::cout << "Total duration: " << std::fixed << total_time << std::endl;
        std::cout << "Initialize duration: " << std::fixed << initialize_time << std::endl;
        std::cout << "Num states visited: " << num_visited << std::endl;
    }

    return 0;
}
