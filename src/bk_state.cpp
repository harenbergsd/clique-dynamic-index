#include "bk_state.h"

static Graph graph;             // global data used by 
extern std::vector<vertex> Q;   // query set
extern vertex eta;              // bias parameter eta 


/* The initial (root) state of the BK algorithm */
BK_State::BK_State(std::string data_path, std::string query_path)
{
    graph = Graph(data_path);
    P = graph.get_verts();
}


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
    if (Q.size()==0 || eta<=0)
        return true;
    
    vertex count = intersection(Q, P).size();
    if (count >= eta)
        return true;
    
    for (vertex v : R)
    {
        count += std::binary_search(Q.begin(), Q.end(), v);
        if (count >= eta)
            return true;
    }
    return count >= eta;
}


vertex BK_State::select_pivot()
{
    // Combine P and X sets
    std::vector<vertex> PX(P);
    PX.insert(PX.begin(), X.begin(), X.end());
    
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
        

inline std::vector<vertex> intersection(std::vector<vertex> &S1, std::vector<vertex> &S2)
{
    std::vector<vertex> inter(S1.size());
    auto iv = set_intersection(S1.begin(), S1.end(),
                        S2.begin(), S2.end(), inter.begin());
    inter.resize(iv - inter.begin());
    return inter;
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
    std::vector<vertex> diff(P.size());
    auto it = set_difference(P.begin(), P.end(),
                             nbs.begin(), nbs.end(), diff.begin());
    diff.resize(it - diff.begin());

    // Generate all the child states
    for (vertex v : diff)
    {
        nbs = graph.neighbors(v);
        
        // Build the new R, P, and X sets
        R.push_back(v);
        std::vector<vertex> Pnew = intersection(P, nbs);
        std::vector<vertex> Xnew = intersection(X, nbs);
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


std::list<State*> BK_State::initialize(std::string data_path)
{
    graph = Graph(data_path);

    std::list<State*> states;
    if (Q.size() == 0)
    {
        std::vector<vertex> R, X;
        std::vector<vertex> P = graph.get_verts();
        states.push_back(new BK_State(R,P,X));
        return states;
    }
    
    std::vector<vertex> X;
    for (vertex v : Q)
    {
        std::vector<vertex> R = {v};
        std::vector<vertex> nbs = graph.neighbors(v);
        
        // P = n(v) \ X
        std::vector<vertex> P(nbs.size());
        auto it = std::set_difference(nbs.begin(), nbs.end(), X.begin(), X.end(), P.begin());
        P.resize(it - P.begin());
        
        std::vector<vertex> Xnew = intersection(nbs, X);
        states.push_back(new BK_State(R,P,Xnew));
        X.push_back(v);
    }
    return states;
}


std::list<State*> BK_State::deserialize(std::string data_path, std::string filename, bool update_state_table)
{
    FILE* state_table = fopen(filename.c_str(), "rb");
    FILE* new_state_table = NULL;
    std::string tmp_filename = filename+".tmp";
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
        std::ifstream src(tmp_filename, std::ios::binary);
        std::ofstream dst(filename, std::ios::binary);
        dst << src.rdbuf();
        std::remove(tmp_filename.c_str());  // delete tmp file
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
