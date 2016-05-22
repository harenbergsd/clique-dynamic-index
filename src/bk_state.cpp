#include "bk_state.h"

static Graph graph;             // global data used by 
extern Query Q;   // query set
extern std::string data_path;
extern std::string state_path;


/* A non-root states of the BK algorithm */
BK_State::BK_State(std::vector<vertex> &R, std::vector<vertex> &P, std::vector<vertex> &X)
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
    
    for (vertex v : R)
    {
        count += std::binary_search(Q.verts.begin(), Q.verts.end(), v);
        if (count >= Q.eta)
            return true;
    }
    return count >= Q.eta;
}


vertex BK_State::select_pivot()
{
    // Combine P and X sets
    std::vector<vertex> PX;
    PX.reserve(P.size()+X.size());
    PX.insert(PX.end(), P.begin(), P.end());
    PX.insert(PX.end(), X.begin(), X.end());
    
    vertex curr_pivot = P[0];
    vertex curr_degree = 0;
    for (auto v : PX) 
    {
        vertex degree = graph.degree(v);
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
    vertex u = select_pivot();
    std::vector<vertex> nbs = graph.neighbors(u);
    std::vector<vertex> diff = util::difference(P, nbs);

    // Generate all the child states
    for (vertex v : diff)
    {
        nbs = graph.neighbors(v);
        
        // Build the new R, P, and X sets
        R.push_back(v);
        std::vector<vertex> Pnew = util::intersection(P, nbs);
        std::vector<vertex> Xnew = util::intersection(X, nbs);
        children.push_back(new BK_State(R, Pnew, Xnew));
        
        R.pop_back();   // we will reuse this set, so remove recently pushed v
        P.erase(find(P.begin(), P.end(), v));
        X.insert(std::lower_bound(X.begin(), X.end(), v), v);
    }
    return children;
}


void BK_State::output(std::ofstream &file)
{
    for (vertex i=0; i<(vertex)R.size()-1; i++)
        file << R[i] << " ";
    file << R[R.size()-1] << std::endl;
}


void BK_State::serialize(FILE* fp)
{
    std::vector<vertex> combined(R.size()+P.size()+X.size()+3);
    
    combined[0] = R.size();
    for (unsigned i=0; i<R.size(); i++)
        combined[1+i] = R[i];
    
    combined[1+R.size()] = P.size();
    for (unsigned i=0; i<P.size(); i++)
        combined[2+R.size()] = P[i];
     
    combined[2+R.size()+P.size()] = X.size();
    for (unsigned i=0; i<X.size(); i++)
        combined[3+R.size()+P.size()] = X[i];
    
    fwrite(&combined[0], sizeof(vertex), combined.size(), fp);
}


std::list<State*> BK_State::roots_for_seeds(std::vector<vertex>& verts, std::vector<vertex> X)
{
    // If |X| > 0 then we must insert into X to keep it ordered
    bool insert = false;
    if (X.size() > 0)
        insert = true;
    
    std::list<State*> states;
    for (vertex v : verts)
    {
        std::vector<vertex> R = {v};
        std::vector<vertex> nbs = graph.neighbors(v);
        
        std::vector<vertex> P = util::difference(nbs, X);
        std::vector<vertex> Xnew = util::intersection(nbs, X);
        states.push_back(new BK_State(R,P,Xnew));
        if (insert)
            X.insert(std::lower_bound(X.begin(),X.end(),v), v);
        else
            X.push_back(v);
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
            std::vector<vertex> R, X;
            std::vector<vertex> P = graph.get_verts();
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
        std::vector<vertex> prev_seeds = util::load_seeds();
        std::vector<vertex> new_seeds = util::difference(Q.verts, prev_seeds);
        if (update_state_table)
        {
            std::vector<vertex> seeds(prev_seeds.size()+new_seeds.size());
            std::merge(prev_seeds.begin(), prev_seeds.end(), new_seeds.begin(), new_seeds.end(), seeds.begin());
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
        
        State* state = new BK_State(R, P, X);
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
