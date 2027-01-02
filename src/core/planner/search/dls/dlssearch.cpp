/**
 * DepthLimitedSearch: single depth-limited pass (core/planner/search/dls/dlssearch.hh).
 */
#include "core/planner/search/dls/dlssearch.hh"
#include "core/planner/search/dfs/dfspass.hh"
#include "core/planner/search/planaccess.hh"
#include "core/planner/plan.hh"
#include "core/planner/treeprinter.hh"
#include "core/engine/engine.hh"

using namespace std;

bool DepthLimitedSearch::search(Plan * plan)
{
    PlanSearchAccess::searchMetrics(plan).iterations = 1;

    // Root task IDs, in the order the decomposition tree expands them (a
    // linearization of the ordering of the initial task network)
    if (plan->FLAG_TREE) {
        TreePrinter * treeprinter = plan->getEngine()
            ? plan->getEngine()->getTreePrinter() : 0;
        if (treeprinter)
            treeprinter->printRoot(plan->errStream(), plan->getRootOrder());
    }
    return runDepthFirstPass(plan, true) == DFS_PASS_SOLUTION;
}
