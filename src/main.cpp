#include <fstream>
#include <time.h>
#include <functional>
#include <string.h>
#include <math.h>
#include "graph.h"
#include "bk_state.h"
#include "util.h"
#include "query.h"


// Global variables
Graph graph;
std::string data_path   = "";
std::string query_path  = "";
bool print_metrics      = false;
long unsigned state_counter = 0;


void usage(char* prog_name, const char* more)
{
    std::cerr << more;
    std::cerr << "usage: " << prog_name << " <data_path> [-q query_path] [-v]\n" << std::endl;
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
            delete state;
        }
    }
    ofile.close();
    return finished;
}
    

void print_index(std::unordered_map<vertex,std::unordered_set<BK_State*> >& inv_index)
{
    std::vector<vertex> keys;
    for (auto kv : inv_index)
        keys.push_back(kv.first);
    std::sort(keys.begin(), keys.end());
    
    for (vertex v : keys)
    {
        std::cout << v << ": ";
        for (BK_State* state : inv_index[v])
            std::cout << " " << state;
        std::cout << std::endl;
    }
}


int main(int argc, char* argv[])
{
    // Handle arguments
    parse_args(argc, argv);

    // Initialization of key data structures
    graph = Graph(data_path);
    std::unordered_map<vertex,std::unordered_set<BK_State*> > inv_index;
    std::vector<Query> queries = util::load_queries(query_path);
    std::unordered_set<vertex> seeds;
    
    // Initialize timers
    timespec start_query, end_query;
    timespec start_initialize, end_initialize;
    timespec start_index, end_index;

    int i=0;
    int ndigits = queries.size()<=1 ? 1 : (int)log10(queries.size()-1)+1;
    for (Query Q : queries)
    {
        // Initialize frontier
        clock_gettime(CLOCK_REALTIME, &start_initialize);
        std::list<BK_State*> frontier = BK_State::initialize(Q, inv_index, seeds);
        clock_gettime(CLOCK_REALTIME, &end_initialize);
        
        // Perform query
        clock_gettime(CLOCK_REALTIME, &start_query);
        state_counter = 0;    // reset state counter before each query
        std::string istr = std::to_string(i++);
        std::string output_filename = std::string(ndigits-istr.length(),'0') + istr + ".cliques";
        std::list<BK_State*> states = search(Q, frontier, output_filename);
        clock_gettime(CLOCK_REALTIME, &end_query);
        
        // Update index
        clock_gettime(CLOCK_REALTIME, &start_index);
        for (BK_State* state : states)
        {
            for (vertex v : state->R)
                inv_index[v].insert(state);
            for (vertex v : state->P)
                inv_index[v].insert(state);
        }
        clock_gettime(CLOCK_REALTIME, &end_index);
        
        // Print metrics
        std::cout.precision(3);
        if (print_metrics)
        {
            std::cout << std::fixed 
                      << util::elapsed_time(start_initialize, end_initialize) << ","
                      << util::elapsed_time(start_query, end_query) << ","
                      << util::elapsed_time(start_index, end_index) << ","
                      << state_counter << std::endl;
        }
    }
}
