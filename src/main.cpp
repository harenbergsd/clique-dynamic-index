#include "graph.h"
#include "state.h"
#include "bk_state.h"
#include <fstream>
#include <list>

std::string ifile;
std::ofstream ofile;

int main(int argc, char* argv[])
{
    std::string ifile = argv[1];
    State *root = new BK_State(ifile);
    ofile.open("blah.out");
    
    std::list<State*> frontier;
    frontier.push_front(root);
    while (frontier.size() != 0)
    {
        State *state = frontier.front();
        frontier.pop_front();
        if (state->is_goal())
        {
            state->output(ofile);
        }
        else 
            for (State* child : state->successors())
                frontier.push_front(child);
        delete state;
    }
    return 0;
}
