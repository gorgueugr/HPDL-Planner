#ifndef HPDL_SEARCH_DLS_SEARCH_HH
#define HPDL_SEARCH_DLS_SEARCH_HH

#include "core/planner/search/searchstrategy.hh"

/**
 * Depth-limited search ("dls").
 *
 * A single depth-first pass over the shared DFS loop (dfs/dfspass.cpp) with
 * the caller's FLAG_DEPTH_LIMIT (--depth_limit) as the depth bound. With no
 * limit it behaves like the historical DFS; with a limit it never expands a
 * context at the bound.
 */
class DepthLimitedSearch : public SearchStrategy {
    public:
        virtual const char * name(void) const { return "dls"; }
        virtual bool search(Plan * plan);
};

#endif
