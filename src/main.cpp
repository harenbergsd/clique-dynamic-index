#include "graph.h"
#include "state.h"
#include "bk_state.h"
#include <fstream>
#include <list>
#include <time.h>

std::string data_path = "";
std::string query_path = "";
std::string output_path = "results.out";
bool print_metrics = false;

void usage(char *prog_name, const char *more)
{
    std::cerr << more;
    std::cerr << "usage: " << prog_name << " <data_path> [-o output_path] [-q query_path] [-v]\n" << std::endl;
    std::cerr << "-o path to output results" << std::endl;
    std::cerr << "-q query path" << std::endl;
    std::cerr << "-v this flag indicates whether to print the metrics" << std::endl;
    exit(0);
}


void parse_args(int argc, char **argv)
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


int main(int argc, char* argv[])
{
    // Handle arguments
    parse_args(argc, argv);
    std::ofstream ofile;
    ofile.open(output_path);
    
    // Start timer
    timespec start, end;
    clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &start);

    // Generic graph search algorithm
    State *root = new BK_State(data_path, query_path);
    std::list<State*> frontier;
    frontier.push_front(root);
    while (!frontier.empty())
    {
        State *state = frontier.front();
        frontier.pop_front();
        if (!state->is_valid())
            continue;
        else if (state->is_goal())
            state->output(ofile);
        else 
            for (State* child : state->successors())
                frontier.push_front(child);
        delete state;
    }
    
    //Print metrics
    clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &end);
    double elapsed = (end.tv_sec-start.tv_sec)+(double)(end.tv_nsec-start.tv_nsec)/1000000000;
    std::cout.precision(2);
    if (print_metrics)
        std::cout << "Total duration: " << std::fixed << elapsed << std::endl;

    return 0;
}
