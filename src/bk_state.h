#include "graph.h"
#include "state.h"
#include <algorithm>


Graph graph;            // global data used by 
std::vector<vertex> Q;  // query set
vertex eta;             // bias parameter eta 

class BK_State : public State
{
    private:
        std::vector<vertex> R;   // current clique that is being built up
        std::vector<vertex> P;   // candidate vertices that can be added to R
        std::vector<vertex> X;   // vertices adjacent to R that have enumerated previously 

        vertex select_pivot();
        std::vector<vertex> intersection(std::vector<vertex>&, std::vector<vertex>&);
        void load_query(std::string);
        
    public:
        /* The initial (root) state of the BK algorithm */
        BK_State(std::string data_path, std::string query_path)
        {
            graph = Graph(data_path);
            if (query_path != "")
                load_query(query_path);
            P = graph.get_verts();
        }
        
        /* A non-root states of the BK algorithm */
        BK_State(std::vector<vertex> &R, std::vector<vertex> &P, std::vector<vertex> &X)
        {
            this->R = R;
            this->P = P;
            this->X = X;
        }

        ~BK_State(){}   // destructor doesn't need anything special
        
        // The required methods of a State subclass
        bool is_goal();
        bool is_valid();
        std::vector<State*> successors();
        void display();
        void output(std::ofstream &file);
};
      

bool BK_State::is_valid()
{
    if (Q.size()==0 || eta<=0)
        return true;
    vertex count = 0;
    for (vertex v : Q)
    {
        count += std::find(R.begin(), R.end(), v) != R.end();
        count += std::find(P.begin(), P.end(), v) != P.end();
    }
    return count >= eta;
}


void BK_State::load_query(std::string filename)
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


vertex BK_State::select_pivot()
{
    // Combine P and X sets
    std::vector<vertex> PX(P.size()+X.size());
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
        

inline std::vector<vertex> BK_State::intersection(std::vector<vertex> &S1, std::vector<vertex> &S2)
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
        

std::vector<State*> BK_State::successors()
{
    std::vector<State*> children;   // holds the child states
    
    if (P.size() == 0)              // no more candidate vertices to add
        return children;

    // Perform P \ N(u), where u is the pivot vertex
    vertex u = select_pivot();
    std::vector<vertex> nbs = graph.neighbors(u);
    std::vector<vertex> diff(P.size());
    auto iv = set_difference(P.begin(), P.end(),
                             nbs.begin(), nbs.end(), diff.begin());
    diff.resize(iv - diff.begin());

    // Generate all the child states
    for (vertex v : diff)
    {
        nbs = graph.neighbors(v);
        
        // Build the new R, P, and X sets
        R.push_back(v);
        std::vector<vertex> new_P = intersection(P, nbs);
        std::vector<vertex> new_X = intersection(X, nbs);
        children.push_back(new BK_State(R, new_P, new_X));
        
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
