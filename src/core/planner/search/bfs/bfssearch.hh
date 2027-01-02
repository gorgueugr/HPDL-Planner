#ifndef HPDL_SEARCH_BFS_SEARCH_HH
#define HPDL_SEARCH_BFS_SEARCH_HH

#include "core/planner/search/searchstrategy.hh"

/**
 * Breadth-first strategy ("bfs").
 *
 * It explores the search tree level by level: the shallowest solution (fewest
 * expansions from the root) is the one returned. The engine keeps a single
 * mutable context chain (Plan::stack) whose undo lists record the delta of
 * every context over its parent, so sibling contexts cannot be kept alive at
 * the same time. The open list therefore holds paths (the child index chosen
 * at each depth) and each path is replayed from the root through
 * PlanSearchAccess::restart(); the children of the reached context are then
 * generated in order and appended to the queue (FIFO discipline), while the
 * undo discipline is the same one the DFS adapter uses on backtracking.
 *
 * Limits (FLAG_EXPANSIONS_LIMIT, FLAG_TLIMIT), depth limit, verbose trace and
 * the decomposition tree of -t (Plan::stack_copy) keep their meaning; the
 * node/expansion counters accumulate across replays, so they cover the whole
 * breadth-first search.
 */
class BreadthFirstSearch : public SearchStrategy {
    public:
        virtual const char * name(void) const { return "bfs"; }
        virtual bool search(Plan * plan);
};

#endif
