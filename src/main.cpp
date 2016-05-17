#include <fstream>
#include <time.h>
#include <functional>
#include <string.h>
#include "graph.h"
#include "state.h"
#include "bk_state.h"

std::string data_path = "";
std::string query_path = "";
std::string output_path = "results.out";
std::string state_path = "states.bin";
std::vector<vertex> Q;   // query set
vertex eta;              // bias parameter eta 
std::function<std::list<State*>(std::string)> initialize = &BK_State::initialize;
std::function<std::list<State*>(std::string,std::string,bool)> deserialize = &BK_State::deserialize;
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
                    {
                        deserialize = &BK_State::deserialize;
                        initialize = &BK_State::initialize;
                    }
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


void load_query(std::string filename)
{
    std::string line;
    std::ifstream file(filename);

    std::getline(file, line);       // eta value is listed first
    eta = strtoul(line.c_str(), NULL, 10);
    
    // Load the subsequent query vertices
    while (std::getline(file, line))
    {
        vertex v = strtoul(line.c_str(), NULL, 10);
        Q.push_back(v);
    }
    std::sort(Q.begin(), Q.end());  // needs to be sorted for intersections
}


int main(int argc, char* argv[])
{
    // Handle arguments
    parse_args(argc, argv);
    if (query_path != "")
        load_query(query_path);
    
    // Initialize timers
    timespec start_total, end_total;
    timespec start_deserialize, end_deserialize;
    clock_gettime(CLOCK_REALTIME, &start_total);
    long unsigned num_visited = 0;

    // Initialize frontier
    std::list<State*> frontier;
    if (!load_state_table)  // start at root node
    {
        frontier = initialize(data_path);
        //State* root = new BK_State(data_path, query_path);
        //frontier.push_back(root);
    }
    else                    // load the frontier saved from a previous run
    { 
        clock_gettime(CLOCK_REALTIME, &start_deserialize);
        frontier = deserialize(data_path, state_path, update_state_table);
        clock_gettime(CLOCK_REALTIME, &end_deserialize);
    }

    // Open output paths
    std::ofstream ofile;
    ofile.open(output_path);
    FILE* state_table = NULL;
    if (update_state_table)
        state_table = fopen(state_path.c_str(), "wb");
    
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
    double deserialize_time = 0.0;
    if (load_state_table)
        deserialize_time = (end_deserialize.tv_sec-start_deserialize.tv_sec)+
                           (double)(end_deserialize.tv_nsec-start_deserialize.tv_nsec)/1000000000;
    
    std::cout.precision(3);
    if (print_metrics)
    {
        std::cout << "Total duration: " << std::fixed << total_time << std::endl;
        std::cout << "Deserialize duration: " << std::fixed << deserialize_time << std::endl;
        std::cout << "Num states visited: " << num_visited << std::endl;
    }

    return 0;
}
