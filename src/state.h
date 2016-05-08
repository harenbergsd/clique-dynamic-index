#include <list>

#pragma once

class State
{
    public:
        virtual ~State() = 0;
        virtual bool is_goal() = 0;
        virtual bool is_valid() = 0;
        virtual std::list<State*> successors() = 0;
        virtual void display() = 0;
        virtual void output(std::ofstream &file) = 0;
        virtual void serialize(FILE*) = 0;
};

inline State::~State(){}
