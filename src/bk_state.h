#include <algorithm>
#include "graph.h"
#include "state.h"
#include "util.h"

#pragma once

class BK_State : public State
{
    private:
        vertex select_pivot();
        
    public:
        std::vector<vertex> R;   // current clique that is being built up
        std::vector<vertex> P;   // candidate vertices that can be added to R
        std::vector<vertex> X;   // vertices adjacent to R that have enumerated previously 

        /* The initial (root) state of the BK algorithm */
        BK_State(std::string data_path, std::string query_path);
        
        /* A non-root states of the BK algorithm */
        BK_State(std::vector<vertex> &R, std::vector<vertex> &P, std::vector<vertex> &X);

        ~BK_State();
        
        // The required methods of a State subclass
        bool is_goal();
        bool is_valid();
        std::list<State*> successors();
        void display();
        void output(std::ofstream &file);
        
        void serialize(FILE*);
        static std::list<State*> initialize(bool load_state_table, bool update_state_table);
        static std::list<State*>   deserialize(bool update_state_table);
        static std::list<State*> roots_for_seeds(std::vector<vertex>&, std::vector<vertex> X={});
};
