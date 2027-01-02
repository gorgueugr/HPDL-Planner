/**
 * Search strategy registry (core/planner/search/searchstrategy.hh).
 *
 * Add an algorithm by implementing SearchStrategy and adding it to the list
 * in SearchStrategies::create() (and its name to SearchStrategies::names()).
 */
#include "core/planner/search/searchstrategy.hh"
#include "core/planner/search/dfs/dfssearch.hh"
#include "core/planner/search/bfs/bfssearch.hh"
#include "core/planner/search/ids/idssearch.hh"
#include "core/planner/search/dls/dlssearch.hh"

using namespace std;

SearchStrategy * SearchStrategies::create(const string & name)
{
    if (name == "dfs")
        return new DepthFirstSearch();
    if (name == "bfs")
        return new BreadthFirstSearch();
    if (name == "ids")
        return new IterativeDeepeningSearch();
    if (name == "dls")
        return new DepthLimitedSearch();
    return 0;
}

vector<string> SearchStrategies::names(void)
{
    vector<string> out;
    out.push_back("dfs");
    out.push_back("bfs");
    out.push_back("ids");
    out.push_back("dls");
    return out;
}
