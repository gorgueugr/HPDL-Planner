#ifndef HPDL_SEARCH_IDS_SEARCH_HH
#define HPDL_SEARCH_IDS_SEARCH_HH

#include "core/planner/search/searchstrategy.hh"

/**
 * Iterative deepening depth-first search ("ids").
 *
 * It runs depth-first passes with an increasing depth bound (1, 2, 3, ...)
 * using the shared DFS loop in dfs/dfspass.cpp, restarting the plan between
 * passes. The first solution is therefore the shallowest one, like BFS, with
 * the memory footprint of DFS. A pass that exhausts the tree without any
 * context cut by the depth bound proves there is no solution and stops the
 * iteration; FLAG_DEPTH_LIMIT, when set by the caller, caps the deepest bound
 * tried. The DFS messages, -v trace, -t decomposition tree and the
 * FLAG_EXPANSIONS_LIMIT / FLAG_TLIMIT counters keep their meaning.
 */
class IterativeDeepeningSearch : public SearchStrategy {
    public:
        virtual const char * name(void) const { return "ids"; }
        virtual bool search(Plan * plan);
};

#endif
