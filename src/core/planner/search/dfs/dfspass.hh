#ifndef HPDL_SEARCH_DFS_PASS_HH
#define HPDL_SEARCH_DFS_PASS_HH

#include <unordered_map>

class Plan;

/** Outcome of one depth-first pass (see dfs/dfspass.cpp). */
enum DepthFirstPassResult {
    /** A plan was found: Plan holds it and stack_copy holds the branch. */
    DFS_PASS_SOLUTION,
    /** No solution and the whole reachable tree was explored. */
    DFS_PASS_EXHAUSTED,
    /** No solution within the depth bound; some context was cut by it. */
    DFS_PASS_CUT,
    /** Stopped by FLAG_EXPANSIONS_LIMIT or FLAG_TLIMIT. */
    DFS_PASS_STOPPED
};

/**
 * One depth-first pass over `plan` (the historical loop, shared by the DFS and
 * IDS adapters). It honours Plan::FLAG_DEPTH_LIMIT as the depth bound and
 * cleans up the active contexts when it finishes without a solution, so the
 * caller can restart the plan (PlanSearchAccess::restart) for another pass.
 *
 * `announceEmpty` keeps the historical "\n[Error]: Empty stack\n" message of
 * the plain DFS adapter when the tree is exhausted; IDS passes false because
 * ending a bounded pass at the depth bound is expected, not an error.
 *
 * `closed`, when non-null, is the per-pass transposition table of IDS:
 * configuration fingerprint -> smallest depth reached. A generated non-leaf
 * context already recorded at a depth <= its own is pruned (metrics.pruned).
 */
DepthFirstPassResult runDepthFirstPass(Plan * plan, bool announceEmpty,
        std::unordered_map<unsigned long long, int> * closed = 0);

#endif
