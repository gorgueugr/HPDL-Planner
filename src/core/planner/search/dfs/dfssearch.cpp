/**
 * DepthFirstSearch: the historical Plan::mainLoop() extracted into a
 * SearchStrategy adapter.
 *
 * The loop itself lives in dfs/dfspass.cpp, shared with the IDS adapter: it is
 * the one Plan::mainLoop() used to run, with the Plan internals it touched
 * reached through PlanSearchAccess (the only friend of Plan declared for this
 * purpose). It was moved without changing the order of operations, the
 * messages, the counters or the undo discipline, so the plan and the stderr
 * trace are byte-identical to the pre-port planner.
 */
#include "core/planner/search/dfs/dfssearch.hh"
#include "core/planner/search/dfs/dfspass.hh"
#include "core/planner/search/planaccess.hh"
#include "core/planner/plan.hh"
#include "core/planner/treeprinter.hh"
#include "core/engine/engine.hh"

using namespace std;

bool DepthFirstSearch::search(Plan * plan)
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
