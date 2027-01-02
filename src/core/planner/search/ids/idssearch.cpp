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
 *
 * Every pass starts from the same session RNG state (so :random domains and
 * the random_methods selector replay identically across iterations) and uses
 * a per-pass transposition table (configuration fingerprint -> smallest
 * depth) to prune already visited configurations.
 */
#include "core/planner/search/ids/idssearch.hh"
#include "core/planner/search/dfs/dfspass.hh"
#include "core/planner/search/planaccess.hh"
#include "core/planner/search/statefingerprint.hh"
#include "core/planner/plan.hh"
#include "core/planner/treeprinter.hh"
#include "core/engine/engine.hh"
#include <algorithm>
#include <unordered_map>
#include <vector>

using namespace std;

bool IterativeDeepeningSearch::search(Plan * plan)
{
    const int originalDepthLimit = plan->FLAG_DEPTH_LIMIT;
    const int maxLimit = originalDepthLimit > 0 ? originalDepthLimit : -1;
    SearchMetrics & metrics = PlanSearchAccess::searchMetrics(plan);
    const PlannerRngState initialRng = PlanSearchAccess::randomState(plan);

    // Root task IDs, in the order the decomposition tree expands them (a
    // linearization of the ordering of the initial task network)
    if (plan->FLAG_TREE) {
        TreePrinter * treeprinter = plan->getEngine()
            ? plan->getEngine()->getTreePrinter() : 0;
        if (treeprinter)
            treeprinter->printRoot(plan->errStream(), plan->getRootOrder());
    }

    for (int limit = 1; maxLimit < 0 || limit <= maxLimit; limit++) {
        PlanSearchAccess::setRandomState(plan, initialRng);
        metrics.iterations++;

        // One transposition table per pass: configuration -> minimum depth.
        unordered_map<unsigned long long, int> closed;
        closed[configurationFingerprint(plan)] = (int) PlanSearchAccess::stack(plan).size();

        int generatedBefore = metrics.generated;
        int expandedBefore = metrics.expanded;
        int prunedBefore = metrics.pruned;

        plan->FLAG_DEPTH_LIMIT = limit;
        DepthFirstPassResult result = runDepthFirstPass(plan, false, &closed);
        plan->FLAG_DEPTH_LIMIT = originalDepthLimit;

        metrics.closed = max(metrics.closed, (int) closed.size());
        if (plan->FLAG_VERBOSE) {
            *plan->errStream() << "(***) Iterative deepening: depth limit "
                << limit
                << ", generated " << (metrics.generated - generatedBefore)
                << ", expanded " << (metrics.expanded - expandedBefore)
                << ", closed " << closed.size()
                << ", pruned " << (metrics.pruned - prunedBefore)
                << endl;
        }

        if (result == DFS_PASS_SOLUTION)
            return true;
        if (result == DFS_PASS_STOPPED || result == DFS_PASS_EXHAUSTED)
            return false;

        // DFS_PASS_CUT: there are deeper contexts, deepen on a fresh plan.
        if (maxLimit < 0 || limit < maxLimit)
            PlanSearchAccess::restart(plan);
    }
    return false;
}
