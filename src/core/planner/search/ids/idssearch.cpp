/**
 * IterativeDeepeningSearch: the IDS adapter of the search port
 * (core/planner/search/ids/idssearch.hh).
 *
 * Each iteration is the ordinary depth-first pass of dfspass.cpp with
 * Plan::FLAG_DEPTH_LIMIT set to the current bound. When the pass reports
 * DFS_PASS_CUT some context was cut by the bound, so the tree may still hold a
 * solution deeper: rewind with PlanSearchAccess::restart() and deepen.
 * DFS_PASS_EXHAUSTED means every reachable node was explored without any cut,
 * so the problem has no plan. On a solution the bound is restored to the value
 * the caller had set and the plan is left in place as DFS leaves it.
 */
#include "core/planner/search/ids/idssearch.hh"
#include "core/planner/search/dfs/dfspass.hh"
#include "core/planner/search/planaccess.hh"
#include "core/planner/plan.hh"
#include <vector>

using namespace std;

bool IterativeDeepeningSearch::search(Plan * plan)
{
    const int originalDepthLimit = plan->FLAG_DEPTH_LIMIT;
    const int maxLimit = originalDepthLimit > 0 ? originalDepthLimit : -1;

    // Root task IDs, in the order the decomposition tree expands them (a
    // linearization of the ordering of the initial task network)
    if (plan->FLAG_TREE) {
        *plan->errStream() << "Root:";
        const vector<int> & roots = plan->getRootOrder();
        for (size_t j = 0; j != roots.size(); j++) {
            *plan->errStream() << roots[j] << "-";
        }
    }

    for (int limit = 1; maxLimit < 0 || limit <= maxLimit; limit++) {
        if (plan->FLAG_VERBOSE)
            *plan->errStream() << "(***) Iterative deepening: depth limit "
                << limit << endl;

        plan->FLAG_DEPTH_LIMIT = limit;
        DepthFirstPassResult result = runDepthFirstPass(plan, false);
        plan->FLAG_DEPTH_LIMIT = originalDepthLimit;

        if (result == DFS_PASS_SOLUTION)
            return true;
        if (result == DFS_PASS_STOPPED || result == DFS_PASS_EXHAUSTED)
            return false;

        // DFS_PASS_CUT: there are deeper contexts, deepen on a fresh plan.
        PlanSearchAccess::restart(plan);
    }
    return false;
}
