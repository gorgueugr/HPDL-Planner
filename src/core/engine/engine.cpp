#include "core/engine/engine.hh"
#include <sstream>
#include <iostream>
#include "core/engine/sessionobject.hh"
#include "core/common/constants.hh"
#include "core/engine/modelparser.hh"
#include "core/domain/domain.hh"
#include "core/domain/problem.hh"
#include "core/common/termTable.hh"
#include "core/planner/plan.hh"

using namespace std;

Engine::Engine(void)
    : parser(0), evaluator(0), tree_printer(0), domain(0), problem(0), termtable(0), plan(0), current(0),
      err_stream(&cerr), next_id(0)
{
    // The term table and the model belong to the session; the parsing
    // adapter (installed by main.cpp) works on them and only lends the
    // pointers. It is created with the shared term table.
    termtable = new TermTable(this);
}

void Engine::setParser(ModelParserPort * p)
{
    parser = p;
    if (parser)
        parser->setEngine(this);
}

Engine::~Engine(void)
{
    current = 0;

    // The model is destroyed before the term table: the destructors
    // of literals and parameters (ParameterContainer) resolve the termtable
    // through the session of the object itself (SessionObject).
    if (problem) {
        delete problem;
        problem = 0;
    }
    if (domain) {
        delete domain;
        domain = 0;
    }
    if (parser) {
        ModelParserPort * p = parser;
        parser = 0;
        p->setEngine(0);
        delete p;
    }
    // The Plan is not freed here: its destructor (StackNode -> Task ->
    // ParameterContainer) touches variables that the search already collected in the
    // term table. Before F1 it was not freed either (the binary exited without
    // deleting it); freeing the plan requires fixing that dangling use first.
    plan = 0;
    if (termtable) {
        delete termtable;
        termtable = 0;
    }
    err_stream = &cerr;
}

PAPI * Engine::getAPI(void) const
{
    return parser ? parser->api() : 0;
}

Domain * Engine::getDomain(void) const {
    Domain * parsed = parser ? parser->parsedDomain() : 0;
    return parsed ? parsed : domain;
}

Problem * Engine::getProblem(void) const {
    Problem * parsed = parser ? parser->parsedProblem() : 0;
    return parsed ? parsed : problem;
}

TermTable * Engine::getTermTable(void) const {
    TermTable * lent = parser ? parser->parsedTermTable() : 0;
    return termtable ? termtable : lent;
}



bool Engine::parse(const char * domainfile, const char * problemfile, bool fast)
{
    if (!parser)
        return false;
    bool r = parser->parse(domainfile, problemfile, fast);
    adopt();
    return r;
}

void Engine::adopt(void)
{
    if (!parser)
        return;
    domain = parser->parsedDomain();
    problem = parser->parsedProblem();
    TermTable * lent = parser->parsedTermTable();
    if (lent)
        termtable = lent;
}

bool Engine::hasErrors(void) const
{
    return parser && parser->hasErrors();
}

void Engine::setErrorStream(ostream * os)
{
    err_stream = os ? os : &cerr;
}

int Engine::recordSource(const std::string & name)
{
    sources.push_back(name);
    return (int) sources.size() - 1;
}

const std::string & Engine::sourceName(int id) const
{
    static const std::string none;
    if (id < 0 || id >= (int) sources.size())
        return none;
    return sources[id];
}

Plan * Engine::createPlan(void)
{
    // One Plan per session; if it already exists it is returned (the previous one is not freed
    // for the same reason as in ~Engine: its destructor touches variables already
    // collected from the term table).
    if (!plan && domain && problem) {
        plan = new Plan(this, domain, problem);
        plan->setTermTable(termtable);
    }
    return plan;
}
