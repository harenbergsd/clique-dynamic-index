#include <fstream>
#include <time.h>
#include <functional>
#include <string.h>
#include "graph.h"
#include "bk_state.h"
#include "util.h"
#include "query.h"


// Global variables
Graph graph;
std::string data_path   = "";
std::string query_path  = "";
std::string output_prefix = "results";
bool print_metrics      = false;
long unsigned state_counter = 0;


void usage(char* prog_name, const char* more)
{
    std::cerr << more;
    std::cerr << "usage: " << prog_name << " <data_path> [-o output_prefix] [-q query_path] [-v]\n" << std::endl;
    std::cerr << "-o path to output results" << std::endl;
    std::cerr << "-q query path" << std::endl;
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
                    output_prefix = argv[++i];
                    break;
                case 'v':
                    print_metrics = true;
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


/* Generic graph search algorithm */
std::list<BK_State*> search(Query& Q, std::list<BK_State*>& frontier, std::string output_path)
{
    // Open output path
    std::ofstream ofile;
    ofile.open(output_path);
    
    std::list<BK_State*> finished;
    while (!frontier.empty()) 
    {
        state_counter ++;
        BK_State* state = frontier.back();
        frontier.pop_back();
        
        if (state->is_goal())
        {
            state->output(ofile);
            finished.push_back(state);
        }
        else 
        {
            for (BK_State* child : state->successors())
            {
                if (! child->is_valid(Q))
                    finished.push_back(child);
                else
                    frontier.push_back(child);
            }
        }
        delete state;
    }
    ofile.close();
    return finished;
}


int main(int argc, char* argv[])
{
    // Handle arguments
    parse_args(argc, argv);

    // Initialization of key data structures
    graph = Graph(data_path);
    std::unordered_map<vertex,std::vector<BK_State*> > inv_index;
    std::list<BK_State*> frontier;
    std::vector<Query> queries = util::load_queries(query_path);
    std::unordered_set<vertex> seeds;
    
    // Initialize timers
    timespec start_query, end_query;
    timespec start_initialize, end_initialize;
    timespec start_index, end_index;

    int i=0;
    for (Query Q : queries)
    {
        // Initialize frontier
        clock_gettime(CLOCK_REALTIME, &start_initialize);
        std::list<BK_State*> relevant_frontier = BK_State::initialize(Q, frontier, inv_index, seeds);
        clock_gettime(CLOCK_REALTIME, &end_initialize);
        
        // Perform query
        clock_gettime(CLOCK_REALTIME, &start_query);
        state_counter = 0;    // reset state counter before each query
        std::string output_filename = output_prefix+"."+std::to_string(i++)+".out";
        std::list<BK_State*> states = search(Q, relevant_frontier, output_filename);
        clock_gettime(CLOCK_REALTIME, &end_query);
        
        // Update index
        clock_gettime(CLOCK_REALTIME, &start_index);
        for (BK_State* state : states)
        {
            for (vertex v : state->R)
                inv_index[v].push_back(state);
            for (vertex v : state->P)
                inv_index[v].push_back(state);
        }
        frontier.splice(frontier.end(), states);
        clock_gettime(CLOCK_REALTIME, &end_index);
        
        // Print metrics
        std::cout.precision(3);
        if (print_metrics)
        {
            std::cout << "Initialize duration: " << std::fixed 
                      << util::elapsed_time(start_initialize, end_initialize) << std::endl;
            std::cout << "Query duration: " << std::fixed 
                      << util::elapsed_time(start_query, end_query) << std::endl;
            std::cout << "Index duration: " << std::fixed 
                      << util::elapsed_time(start_index, end_index) << std::endl;
            std::cout << "Num states visited: " << state_counter << std::endl;
        }
    }
}
