#include "bk_state.h"

static Graph graph;             // global data used by 
extern Query Q;   // query set
extern std::string data_path;
extern std::string state_path;


/* A non-root states of the BK algorithm */
BK_State::BK_State(std::unordered_set<vertex> &R, 
                   std::unordered_set<vertex> &P, 
                   std::unordered_set<vertex> &X)
{
    this->R = R;
    this->P = P;
    this->X = X;
}


BK_State::~BK_State(){}   // destructor doesn't need anything special


bool BK_State::is_valid()
{
    if (Q.verts.size()==0 || Q.eta<=0)
        return true;
    
    vertex count = util::intersection(Q.verts, P).size();
    if (count >= Q.eta)
        return true;
    
    count += util::intersection(R, Q.verts).size();
    return count >= Q.eta;
}


vertex BK_State::select_pivot(std::unordered_set<vertex>& P, std::unordered_set<vertex>& X)
{
    // Combine P and X sets
    std::unordered_set<vertex> PX(P);
    PX.insert(X.begin(), X.end());
    
    vertex curr_pivot = 0;
    vertex curr_degree = 0;
    for (vertex v : PX) 
    {
        vertex degree = util::intersection(graph.neighbors(v),P).size();
        if (degree >= curr_degree) 
        {
            curr_pivot = v;
            curr_degree = degree;
        }
    }
    return curr_pivot;
}
        

bool BK_State::is_goal()
{
    if (P.size()==0 && X.size()==0)
        return true;
    return false;
}
        

std::list<State*> BK_State::successors()
{
    std::list<State*> children;   // holds the child states
    
    if (P.size() == 0)              // no more candidate vertices to add
        return children;

    // Perform P \ N(u), where u is the pivot vertex
    vertex u = select_pivot(P, X);
    std::unordered_set<vertex>& nbs = graph.neighbors(u);
    std::unordered_set<vertex> diff = util::difference(P, nbs);
    
    // Generate all the child states
    for (vertex v : diff)
    {
        std::unordered_set<vertex>& nbs = graph.neighbors(v);
        
        // Build the new R, P, and X sets
        R.insert(v);
        std::unordered_set<vertex> Pnew = util::intersection(nbs, P);
        std::unordered_set<vertex> Xnew = util::intersection(nbs, X);
        children.push_back(new BK_State(R, Pnew, Xnew));

        R.erase(v);   // we will reuse this set, so remove recently pushed v
        P.erase(v);
        X.insert(v);
    }
    
    return children;
}


void BK_State::output(std::ofstream &file)
{
    vertex count = 0;
    for (vertex v : R)
    {
        count ++;
        file << v;
        if (count != R.size())
            file << " ";
    }
    file << std::endl;
}


void BK_State::serialize(FILE* fp)
{
    std::vector<vertex> combined(R.size()+P.size()+X.size()+3);
    
    int i = 0;
    combined[i++] = R.size();
    for (vertex v : R)
        combined[i++] = v;
    
    combined[i++] = P.size();
    for (vertex v : P)
        combined[i++] = v;
     
    combined[i++] = X.size();
    for (vertex v : X)
        combined[i++] = v;
    
    fwrite(&combined[0], sizeof(vertex), combined.size(), fp);
}


std::list<State*> BK_State::roots_for_seeds(std::unordered_set<vertex>& verts, std::unordered_set<vertex> X)
{
    // If |X| > 0 then we must insert into X to keep it ordered
    bool insert = false;
    if (X.size() > 0)
        insert = true;
    
    std::list<State*> states;
    for (vertex v : verts)
    {
        std::unordered_set<vertex> R = {v};
        std::unordered_set<vertex>& nbs = graph.neighbors(v);
        
        std::unordered_set<vertex> P = util::difference(nbs, X);
        std::unordered_set<vertex> Xnew = util::intersection(nbs, X);
        states.push_back(new BK_State(R,P,Xnew));
        if (insert)
            X.insert(std::lower_bound(X.begin(),X.end(),v), v);
        else
            X.insert(v);
    }
    return states;
}


std::list<State*> BK_State::initialize(bool update_state_table, bool load_state_table)
{
    if (!load_state_table)
    {
        graph = Graph(data_path);
        if (Q.verts.size()==0 || Q.verts.size()==graph.nverts)
        {
            std::unordered_set<vertex> R, X;
            std::unordered_set<vertex> P = graph.get_verts();
            if (update_state_table)
                util::write_seeds(P);
            return {new BK_State(R,P,X)};
        }
        else
        {
            if (update_state_table)
                util::write_seeds(Q.verts);
            return roots_for_seeds(Q.verts);
        }
    }
    else    // load the saved states
    {
        std::unordered_set<vertex> prev_seeds = util::load_seeds();
        std::unordered_set<vertex> new_seeds = util::difference(Q.verts, prev_seeds);
        if (update_state_table)
        {
            std::unordered_set<vertex> seeds(prev_seeds.begin(), prev_seeds.end());
            seeds.insert(new_seeds.begin(), new_seeds.end());
            util::write_seeds(seeds);
        }
        std::list<State*> states = deserialize(update_state_table);
        if (new_seeds.size() > 0)
        {
            graph = Graph(data_path);
            states.splice(states.end(), roots_for_seeds(new_seeds, prev_seeds));
        }
        return states;
    }
}


std::list<State*> BK_State::deserialize(bool update_state_table)
{
    FILE* state_table = fopen(state_path.c_str(), "rb");
    FILE* new_state_table = NULL;
    std::string tmp_filename = state_path+".tmp";
    if (update_state_table)
        new_state_table = fopen(tmp_filename.c_str(), "wb");
    
    vertex size;
    std::list<State*> states;
    std::vector<vertex> R, P, X;
    while (fread(&size, sizeof(size), 1, state_table) == 1)
    {
        R.resize(size);
        if (fread(&R[0], sizeof(R[0]), size, state_table) != size)
            exit(EXIT_FAILURE);
        
        if (fread(&size, sizeof(size), 1, state_table) != 1)
            exit(EXIT_FAILURE);
        P.resize(size);
        if (fread(&P[0], sizeof(P[0]), size, state_table) != size)
            exit(EXIT_FAILURE);
        
        if (fread(&size, sizeof(size), 1, state_table) != 1)
            exit(EXIT_FAILURE);
        X.resize(size);
        if (fread(&X[0], sizeof(X[0]), size, state_table) != size)
            exit(EXIT_FAILURE);
        
        std::unordered_set<vertex> Rset(R.begin(), R.end());
        std::unordered_set<vertex> Pset(P.begin(), P.end());
        std::unordered_set<vertex> Xset(X.begin(), X.end());
        State* state = new BK_State(Rset, Pset, Xset);
        if (state->is_valid())
            states.push_back(state);
        else    // this state will not be examined further
        {
            if (update_state_table) 
                state->serialize(new_state_table);
            delete state;
        }
    }
    fclose(state_table);

    if (update_state_table)
    {
        fclose(new_state_table);
        
        // Replace old state table with the new one
        std::remove(state_path.c_str());
        std::rename(tmp_filename.c_str(), state_path.c_str());
    }
    return states;
}


void BK_State::display()
{
    std::cout << "R:";
    for (vertex v : R)
        std::cout << " " << v;
    std::cout << "\nP:";
    for (vertex v : P)
        std::cout << " " << v;
    std::cout << "\nX:";
    for (vertex v : X)
        std::cout << " " << v;
    std::cout << std::endl;
}
