#include <algorithm>
#include "graph.h"
#include "state.h"
#include "util.h"

#pragma once

class BK_State : public State
{
    public:
        std::unordered_set<vertex> R;   // current clique that is being built up
        std::unordered_set<vertex> P;   // candidate vertices that can be added to R
        std::unordered_set<vertex> X;   // vertices adjacent to R that have enumerated previously 

        /* The initial (root) state of the BK algorithm */
        BK_State(std::string data_path, std::string query_path);
        
        /* A non-root states of the BK algorithm */
        BK_State(std::unordered_set<vertex> &R, std::unordered_set<vertex> &P, std::unordered_set<vertex> &X);
        BK_State(const std::vector<vertex> &R, const std::vector<vertex> &P, const std::vector<vertex> &X);

        ~BK_State();
        
        // The required methods of a State subclass
        inline bool is_goal();
        inline bool is_valid();
        std::list<State*> successors();
        void display();
        void output(std::ofstream &file);
        
        void serialize(FILE*);
        static std::list<State*> initialize(bool load_state_table, bool update_state_table);
        static std::list<State*> deserialize(bool update_state_table);
        static std::list<State*> roots_for_seeds(std::unordered_set<vertex>&, std::unordered_set<vertex>&);
        static vertex select_pivot(std::unordered_set<vertex>&, std::unordered_set<vertex>&);
};
