#include <stdio.h>
#include <iostream>
#include <string>
#include <vector>
#include <sstream>
#include <cstdlib>
#include <stdint.h>
#include <sys/time.h>
#include <algorithm>
#include <utility>
#include <queue>          // std::priority_queue
#include <list>
#include <limits>
#include <ctime>
#include <math.h>

#include "bitmap-interface.h"
#include "common.h"
#include "listfile.h"
#include "timer.h"

using namespace std;

uint64_t supercount = 0;
uint64_t leafcount = 0;
double tot_size = 0.0;
uint64_t states_indexed = 0;
double avg_degree = 0;

void print_list(vector<vertex> vals, const char *label, char ext)
{
	printf("%s:", label);
	for (unsigned int i = 0; i < vals.size(); ++i)
		printf(" %d", vals[i]);
	printf("%c", ext);
}



void print_table(vector<vector<vertex> > &table)
{
    printf("table:\n");
	for (unsigned int i = 0; i < table.size(); ++i)
	{
		vertex len = table[i][0];
		bool triple = (len & 0x1) > 0;
		len >>= 1;
        printf("R: ");
		for (unsigned int j = 0; j < len; ++j)
			printf(" %d", table[i][j + 1]);
		if (triple)
		{
            printf("\nP: ");
			vertex len2 = table[i][len + 1];
			for (unsigned int j = 0; j < len2; ++j)
				printf(" %d", table[i][j + len + 2]);
            
            printf("\nX: ");
			vertex len3 = table[i][len + len2 + 2];
			for (unsigned int j = 0; j < len3; ++j)
				printf(" %d", table[i][j + len + len2 + 3]);
		}
        printf("\n\n");
	}
}


vertex find_max(vector<vector<vertex> > &adj_list,
                vector<vertex> &S)
{
	vertex ret = S[0];
	unsigned int max_deg = adj_list[ret].size();
	for (unsigned int i = 1; i < S.size(); ++i)
	{
		vertex v = S[i];
		unsigned int cur_deg = adj_list[v].size();
		if (cur_deg > max_deg)
		{
			max_deg = cur_deg;
			ret = v;
		}
	}
	return ret;
}

pair<uint64_t, double> max_avg_degree(vector<vector<vertex> > &adj_list,
                vector<vertex> &S)
{
    uint64_t curr_degree;
	uint64_t max_degree = adj_list[S[0]].size();
    vertex max_vert = S[0];
    double avg = S[0];
    vertex v;
	for (unsigned int i = 1; i < S.size(); ++i)
	{
		v = S[i];
		curr_degree = adj_list[v].size();
        avg += (double)curr_degree;
		if (curr_degree > max_degree)
		{
			max_degree = curr_degree;
            max_vert = v;
		}
	}
	return pair<int,double>(max_degree, avg);
}


typedef struct{
    vector<vertex> R;
    vector<vertex> P;
    vector<vertex> X;
    double fv;
    double fs;
    int depth;
} state;


void print_state(state S)
{
    printf("R: ");
	for (unsigned int i=0; i<S.R.size(); i++)
		printf(" %d", S.R[i]);
    printf("\n");

    printf("P: ");
	for (unsigned int i=0; i<S.P.size(); i++)
		printf(" %d", S.P[i]);
    printf("\n");
    
    printf("X: ");
	for (unsigned int i=0; i<S.X.size(); i++)
		printf(" %d", S.X[i]);
    printf("\n\n");
}


list<state> get_children(state S, vector<vector<vertex> > &adj_list){
    list<state> states;   // holds generated states
    state child_state;

    vector<vertex> PX; // preallocate memory
    PX.reserve(S.P.size()+S.X.size());
    PX.insert(PX.end(), S.P.begin(), S.P.end());
    PX.insert(PX.end(), S.X.begin(), S.X.end());
    vertex u = find_max(adj_list, PX);  // select pivot
	
    vector<vertex> diff(S.P.size());
	vector<vertex>::iterator iv;
    
	iv = set_difference(S.P.begin(), S.P.end(),
	                    adj_list[u].begin(), adj_list[u].end(),
	                    diff.begin());
	diff.resize(iv - diff.begin());
    
    
    child_state.R = S.R;
    for (unsigned int i = 0; i < diff.size(); ++i)
	{
		vertex v = diff[i];
        
        child_state.P = vector<vertex>(S.P.size());
        child_state.X = vector<vertex>(S.X.size());
		
		child_state.R.push_back(v);
		iv = set_intersection(S.P.begin(), S.P.end(),
		                      adj_list[v].begin(), adj_list[v].end(),
		                      child_state.P.begin());
		child_state.P.resize(iv - child_state.P.begin());
		iv = set_intersection(S.X.begin(), S.X.end(),
		                      adj_list[v].begin(), adj_list[v].end(),
		                      child_state.X.begin());
		child_state.X.resize(iv - child_state.X.begin());

        states.push_back(child_state);
		
        child_state.R.pop_back();
        S.P.erase(find(S.P.begin(), S.P.end(), v));
        S.X.push_back(v);
		sort(S.X.begin(), S.X.end());
	}

    return states;
}


double state_size(state &S){
    if (S.P.size()==0 && S.X.size()!=0){ // dead state will be thrown away
        return 0.0;
    }
    return 4.0*(2*S.R.size()+1 + 2*S.P.size()+1 + S.X.size()+1)+4;
}


double space_cost(state &S, vector<vector<vertex> > &adj_list){
    if (S.P.size() == 0){
        return 0;
    }
    list<state> children = get_children(S, adj_list);
    double fs = -1*state_size(S);
    for (list<state>::iterator it=children.begin(); it!=children.end(); ++it)
    {
        fs += state_size(*it);
    }
    return fs;
}


void get_values(state &S, vector<vector<vertex> > &adj_list){
    if (S.P.size() == 0){
        S.fs = 0;
        S.fv = numeric_limits<double>::infinity();
        return;
    }
    
    S.fs = -1*state_size(S);
    list<state> children = get_children(S, adj_list);
    for (list<state>::iterator it=children.begin(); it!=children.end(); ++it)
    {
        S.fs += state_size(*it);
    }

    if (S.R.size()==0 && S.X.size()==0){ // root state
        S.fv = numeric_limits<double>::infinity();
    }
    else{
        if (S.fs < 0){
            S.fv = numeric_limits<double>::infinity();
            return;
        }
        double xavg=0, ravg=0;
        vector<int> xsizes, rsizes;
        for (list<state>::iterator it=children.begin(); it!=children.end(); ++it)
        {
            xavg += (*it).X.size();
            ravg += (*it).R.size();
            xsizes.push_back((*it).X.size());
            rsizes.push_back((*it).R.size());
        }
        xavg = xavg/children.size();
        ravg = ravg/children.size();
        
        sort(xsizes.begin(), xsizes.end());
        sort(rsizes.begin(), rsizes.end());
        double xmedian = xsizes[xsizes.size()/2];
        double rmedian = rsizes[rsizes.size()/2];
        //S.fv = S.P.size()*(2*S.X.size()+S.R.size())/S.fs; 
        //S.fv = xavg/S.P.size()/S.fs;
        //S.fv = children.size()*(xavg+ravg)/S.fs;
        S.fv = S.depth*xmedian/S.fs;
        //S.fv = (S.P.size()+S.R.size())/S.fs;
        //S.fv = children.size()/S.fs;
    }
}

//void get_values(state &S, vector<vector<vertex> > &adj_list){
//    S.fs = space_cost(S, adj_list);
//    if (S.P.size() == 0){
//        S.fv = numeric_limits<double>::infinity();
//    }
//    else if (S.R.size()==0 && S.X.size()==0){ // root state
//        S.fv = numeric_limits<double>::infinity();
//    }
//    else{
//        if (S.fs < 0){
//            S.fv = numeric_limits<double>::infinity();
//            return;
//        }
//        
//        //int ft = S.P.size()*(S.X.size()+S.R.size()); good
//        //int ft = S.P.size()*(2*S.X.size()+S.R.size()); best
//        //int ft = (S.X.size()+S.R.size()); ok
//        //int ft = (S.X.size()+S.R.size())/S.P.size(); bad
//        
//        
//        S.fv = (ft)/(S.fs);
//        //S.fv = (ft)/((0*S.depth+1)*S.fs));
//    }
//}

/* return index of max state */ 
int get_best_state(vector<state> &states){
    double max = states[0].fv;
    int index = 0;
    for (int i=1; i<states.size(); i++){
        if (states[i].fv > max){
            max = states[i].fv;
            index = i;
        }
    }
    return index;
}

bool state_compare(state &S1, state &S2){
    return S1.fv > S2.fv;
}


void insert_states_value(list<state> &states, list<state> &L){
    if (states.size() == 0){
        return;
    }
    states.sort(state_compare);
    timer_start("findstate");
    L.merge(states, state_compare);
    timer_stop("findstate");
}


void insert_states_dfs(list<state> &states, list<state> &L){
    L.insert(L.begin(), states.begin(), states.end());
}

void insert_states_rdfs(list<state> &states, list<state> &L){
    list<state> states_reverse(states);
    states_reverse.reverse();
    L.insert(L.begin(), states_reverse.begin(), states_reverse.end());
}

void insert_states_bfs(list<state> &states, list<state> &L){
    L.insert(L.end(), states.begin(), states.end());
}

int myrandom (int i) { return std::rand()%i;} 

void newBK( vector<vector<vertex> > &adj_list,
            vector<vector<vertex> > &table,
            int verts,
            double space_threshold)
{
    state S, Stmp;
    state root;
    bool state_found;
	root.R = vector<vertex>(0);
	root.X = vector<vertex>(0);
	root.P = vector<vertex>(verts);
	for (vertex i = 0; i < verts; ++i)
		root.P[i] = i;
    get_values(root, adj_list);    //unnecessary
    root.depth = 0;
    tot_size = state_size(root);
    
    //priority_queue<int, vector<state>, my_compare> frontier;
    list<state> frontier;
    frontier.push_front(root);
	
    while(true){
        state_found = false;
        for (list<state>::iterator it=frontier.begin(); it!=frontier.end(); ++it){
            if (tot_size + (*it).fs <= space_threshold){
                S = *it;
                frontier.erase(it);
                state_found = true;
                break;
            }
        }
        if (!state_found){   // no state can be expanded
            break;
        }
        //print_state(S);
        //printf("tot_size=%f fs=%f\n", tot_size, S.fs);
        
        /* check if maximal clique */
        if (S.P.size() == 0)
	    {
	    	if (S.X.size() == 0)
	    	{
	    		table.push_back(vector<vertex>());
	    		vertex len = S.R.size() << 1;
		        table.back().push_back(len);
		        for (unsigned int i=0; i<S.R.size(); ++i)
			        table.back().push_back(S.R[i]);
                states_indexed ++;
	    	}
            else{   // trash state is thrown away, reduce tot_size
                tot_size -= state_size(S);
            }
	    }
        else{   /* it is not a maximal clique so expand*/
            tot_size += S.fs;
            
            list<state> children = get_children(S, adj_list);
            
            for (list<state>::iterator it=children.begin(); it!=children.end(); ++it)
            {
                (*it).depth = S.depth + 1;
                get_values(*it, adj_list);
            }
            insert_states_value(children, frontier);
	    }
    }
    vector<state> states_to_write(frontier.size());
    vector<vertex> R, P, X;
    int index = 0;
    for (list<state>::iterator it=frontier.begin(); it!=frontier.end(); ++it){
        states_to_write[index] = *it;
        index ++;
    }
    //srand(unsigned(time(0)));
    //std::random_shuffle(states_to_write.begin(), states_to_write.end(), myrandom);
    printf("indexed: cliques=%d states=%d total=%d\n", states_indexed, states_to_write.size(), states_indexed+states_to_write.size());
    for (int i=0; i<states_to_write.size(); i++){
        Stmp = states_to_write[i];
        R=Stmp.R; P=Stmp.P; X=Stmp.X;
		
		unsigned int total = R.size() + P.size() + X.size();
		table.push_back(vector<vertex>());
		vertex len;
		len = (R.size() << 1) + 1;
		table.back().push_back(len);
		for (unsigned int i = 0; i < R.size(); ++i)
			table.back().push_back(R[i]);
		len = P.size();
		table.back().push_back(len);
		for (unsigned int i = 0; i < P.size(); ++i)
			table.back().push_back(P[i]);
		len = X.size();
		table.back().push_back(len);
		for (unsigned int i = 0; i < X.size(); ++i)
			table.back().push_back(X[i]);
    }
}


int main(int argc, char **argv)
{
	char *prefix = argv[1];
	double alpha = 0.5;
	if (argc > 2)
		alpha = atof(argv[2]);

	/* initialize the timers */
	timer_init();

	char graph_filename[80];
	char qcs_filename[80];
	sprintf(graph_filename, "%s.graph", prefix);
	sprintf(qcs_filename, "%s.qcs", prefix);

	timer_start("input");

	FILE *graph_file;
	if ((graph_file = fopen(graph_filename, "r")) == NULL)
	{
		fprintf(stderr, "Error: Could not open %s for reading\n",
		        graph_filename);
		exit(1);
	}

	int verts, edges;
	fscanf(graph_file, "%d %d", &verts, &edges);

	/* build adjacency lists */

	vector<vector<vertex> > adj_list(verts);
	int u, v;
	while (fscanf(graph_file, "%d %d", &u, &v) > 0)
	{
		adj_list[u].push_back(v);
		adj_list[v].push_back(u);
	}
	fclose(graph_file);

	timer_stop("input");

	timer_start("cpu");
	for (unsigned int i = 0; i < adj_list.size(); ++i){
		sort(adj_list[i].begin(), adj_list[i].end());
        avg_degree += adj_list[i].size();
    }
    avg_degree = avg_degree/adj_list.size();
	timer_stop("cpu");

	timer_start("output");
	ListFile<vertex> adj_file;
	char adj_filename[80];
	sprintf(adj_filename, "%s.adj", prefix);
	adj_file.open(adj_filename, "w");
	adj_file.write(adj_list);
	adj_file.close();
	timer_stop("output");



	/* do the partial bk */
	timer_start("cpu");
	//supercount = 1;
    leafcount = 1;

	vector<vertex> R;
	vector<vertex> P(verts);
	vector<vertex> X;
	for (vertex i = 0; i < verts; ++i)
		P[i] = i;
	
	vector<vector<vertex> > table;

	//BK(adj_list, verts, R, P, X, table, alpha, 0, raw_file);
	newBK(adj_list, table, verts, alpha);
    //print_table(table);
    printf("total size = %f\n", tot_size);

	timer_stop("cpu");

	timer_start("output");
	ListFile<vertex> p_file;
	char p_filename[80];
	sprintf(p_filename, "%s.p", prefix);
	p_file.open(p_filename, "w");
	p_file.write(table);
	p_file.close();

	timer_stop("output");

	//p_file.list_to_ascii(p_filename, "blah.txt", table.size());


	vector<vector<uint64_t> > cliques(verts);
	vector<vertex> vals;

	timer_start("output");
	for (unsigned int i = 0; i < table.size(); ++i)
	{
		vals.clear();
		vertex len = table[i][0];
		bool triple = (len & 0x1) > 0;
		len >>= 1;
		for (unsigned int j = 0; j < len; ++j)
			vals.push_back(table[i][j + 1]);
		if (triple)
		{
			vertex len2 = table[i][len + 1];
			for (unsigned int j = 0; j < len2; ++j)
				vals.push_back(table[i][j + len + 2]);
            
            vertex len3 = table[i][len + len2 + 2];
			for (unsigned int j = 0; j < len3; ++j)
	            vals.push_back(table[i][j + len + len2 + 3]);
		}

		for (unsigned int j = 0; j < vals.size(); ++j)
			cliques[vals[j]].push_back(i);
	}
	timer_stop("output");
	

	/* build bitmap index */
	bitmap_index<COMPRESS> my_index(prefix, verts, table.size(), "w");

	for (int v = 0; v < verts; ++v)
	{
		timer_start("cpu");
		sort(cliques[v].begin(), cliques[v].end());
		my_index.encode_index_for_id(v, cliques[v]);
		timer_stop("cpu");
		timer_start("output");
		my_index.write_index_for_id(v);
		timer_stop("output");
		my_index.clear_index_for_id(v);
		/*
		printf("Wrote vertex %d!\n", v);
		fflush(stdout);
		*/
	}

	timer_start("output");
	my_index.write_header();
	timer_stop("output");

	/*
	FILE *file = fopen(p_filename, "r");
	int val;
	int pos = 0;
	while (fread(&val, sizeof(int), 1, file) > 0)
		printf("%2d: %d\n", pos++, val);
	fclose(file);
	*/

	//printf("supercount = %d\n", supercount);
	
	char time_filename[80];
	sprintf(time_filename, "%s.qtime", prefix);
	FILE *time_file = fopen(time_filename, "w");
	float input  = timer_get_total_interval("input");
	float cpu    = timer_get_total_interval("cpu");
	float output = timer_get_total_interval("output");
	float findstate = timer_get_total_interval("findstate");
    //printf("findstate time = %f\n", findstate); 
	float total = input + cpu + output;
	fprintf(time_file, "%f %f %f %f\n", input, cpu, output, total);
	fclose(time_file);
	
	return 0;
}
