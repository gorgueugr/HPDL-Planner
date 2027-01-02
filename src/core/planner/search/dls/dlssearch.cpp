/**
 * DepthLimitedSearch: single depth-limited pass (core/planner/search/dls/dlssearch.hh).
 */
#include "core/planner/search/dls/dlssearch.hh"
#include "core/planner/search/dfs/dfspass.hh"
#include "core/planner/search/planaccess.hh"
#include "core/planner/plan.hh"
#include <vector>

using namespace std;

bool DepthLimitedSearch::search(Plan * plan)
{
    PlanSearchAccess::searchMetrics(plan).iterations = 1;

    // Root task IDs, in the order the decomposition tree expands them (a
    // linearization of the ordering of the initial task network)
    if (plan->FLAG_TREE) {
        *plan->errStream() << "Root:";
        const vector<int> & roots = plan->getRootOrder();
        for (size_t j = 0; j != roots.size(); j++) {
            *plan->errStream() << roots[j] << "-";
        }
    }
    return runDepthFirstPass(plan, true) == DFS_PASS_SOLUTION;
}
