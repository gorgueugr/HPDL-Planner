/**
 * BreadthFirstSearch: the BFS adapter of the search port
 * (core/planner/search/bfs/bfssearch.hh).
 *
 * The open list is a queue of paths from the root; a path is the vector of
 * child indices chosen at each level. To expand a queued node the plan is
 * restarted (PlanSearchAccess::restart) and the path is replayed by
 * re-expanding each ancestor and discarding the preceding siblings. The
 * children of the reached context are then enumerated in order, normalized
 * with prepareAgenda (same normalization as DFS) and queued; the first child
 * with an empty agenda is the shallowest solution.
 *
 * Configuration consumed:
 *  - Plan::frontier ("fifo" default from main, or "lifo"): open-list order.
 *  - Plan::heuristic: generated children are ordered by heuristic score
 *    (stable; with the zero heuristic the historical order is preserved).
 *  - Closed list: configuration fingerprints already visited are pruned.
 *  - Session RNG state is restored before every replay so :random tasks and
 *    the random_methods selector produce the same children on replay.
 *  - Replay regenerations do not increment nodeCounter (real metrics only).
 */
#include "core/planner/search/bfs/bfssearch.hh"
#include "core/planner/search/agendaprep.hh"
#include "core/planner/search/planaccess.hh"
#include "core/planner/search/frontier.hh"
#include "core/planner/search/heuristic.hh"
#include "core/planner/search/statefingerprint.hh"
#include "core/planner/plan.hh"
#include "core/planner/treeprinter.hh"
#include "core/planner/stacknode.hh"
#include "core/domain/domain.hh"
#include "core/htn/tasknetwork.hh"
#include "core/engine/engine.hh"
#include "core/common/termTable.hh"
#include "core/common/constants.hh"
#include "core/common/clock.hh"
#include <algorithm>
#include <deque>
#include <string>
#include <unordered_set>
#include <vector>
#include <ctime>

using namespace std;

bool BreadthFirstSearch::search(Plan * plan)
{
    vector<StackNode *> & stack = PlanSearchAccess::stack(plan);
    vector<StackNode *> & stack_copy = PlanSearchAccess::stackCopy(plan);
    int & nodeCounter = PlanSearchAccess::nodeCounter(plan);
    SearchMetrics & metrics = PlanSearchAccess::searchMetrics(plan);
    const Frontier * frontierPort = PlanSearchAccess::frontier(plan);
    const Heuristic * heuristic = PlanSearchAccess::heuristic(plan);
    const bool lifo = frontierPort && string(frontierPort->name()) == "lifo";

    const int FLAG_EXPANSIONS_LIMIT = plan->FLAG_EXPANSIONS_LIMIT;
    const int FLAG_TLIMIT = plan->FLAG_TLIMIT;
    const bool FLAG_TREE = plan->FLAG_TREE;
    const clock_t TSTART = PlanSearchAccess::startTime(plan);
    const PlannerRngState initialRng = PlanSearchAccess::randomState(plan);

    metrics.iterations = 1;

    // Root task IDs, in the order the decomposition tree expands them
    if (FLAG_TREE) {
        TreePrinter * treeprinter = plan->getEngine()
            ? plan->getEngine()->getTreePrinter() : 0;
        if (treeprinter)
            treeprinter->printRoot(plan->errStream(), plan->getRootOrder());
    }

    // True when a search limit is reached; the same messages as the DFS loop.
    auto limitsHit = [&]() -> bool {
        if (FLAG_EXPANSIONS_LIMIT > 0 && nodeCounter >= FLAG_EXPANSIONS_LIMIT) {
            *plan->errStream() << "Limit number of expansions reached: "
                << FLAG_EXPANSIONS_LIMIT << "/" << nodeCounter << endl;
            return true;
        }
        if (FLAG_TLIMIT > 0 && FLAG_TLIMIT < ((clock() - TSTART) * 1.0)
                / (CLOCKS_PER_SEC * 1.0)) {
            *plan->errStream() << "Timeout: Maximun amount of time consumed: "
                << FLAG_TLIMIT << endl;
            return true;
        }
        return false;
    };

    // Expands a context during replay: regenerated nodes are not real search
    // work, so nodeCounter is restored (limits and stats stay replay-free).
    auto replayExpand = [&](StackNode * parent) -> StackNode * {
        int saved = nodeCounter;
        StackNode * child = PlanSearchAccess::expand(plan, parent);
        nodeCounter = saved;
        return child;
    };

    // Open list of paths: the sequence of child indices from the root.
    deque<vector<int> > frontier;
    frontier.push_back(vector<int>());
    unordered_set<unsigned long long> visited;
    visited.insert(configurationFingerprint(plan));
    metrics.closed = (int) visited.size();
    metrics.frontier_peak = 1;

    while (!frontier.empty()) {
        if (limitsHit())
            return false;

        vector<int> path;
        if (lifo) {
            path = frontier.back();
            frontier.pop_back();
        } else {
            path = frontier.front();
            frontier.pop_front();
        }
        metrics.expanded++;

        // Rewind to the initial plan state, restore the RNG state and replay
        // the path from the root.
        PlanSearchAccess::restart(plan);
        PlanSearchAccess::setRandomState(plan, initialRng);
        bool replayFailed = false;

        for (size_t depth = 0; depth < path.size() && !replayFailed; depth++) {
            StackNode * parent = stack.back();
            int want = path[depth];
            StackNode * target = 0;

            for (int k = 0; k <= want; k++) {
                if (limitsHit())
                    return false;
                target = replayExpand(parent);
                if (!target) {
                    // The stored path no longer matches the tree (should not
                    // happen on deterministic domains): drop this frontier node.
                    replayFailed = true;
                    break;
                }
                if (k < want) {
                    PlanSearchAccess::releaseContext(plan, target);
                    target = 0;
                }
            }

            if (replayFailed)
                break;

            stack.push_back(target);
            stack_copy.push_back(target);
            if (target->agenda.empty())
                return true;
            prepareAgenda(PlanSearchAccess::taskNetwork(plan), target);
        }

        if (replayFailed)
            continue;

        // Enumerate the children of the reached context, score them with the
        // heuristic and queue the new configurations in frontier order.
        StackNode * parent = stack.back();
        struct ScoredChild {
            int index;
            double score;
        };
        vector<ScoredChild> children;
        int childIndex = 0;
        while (true) {
            if (limitsHit())
                return false;
            StackNode * child = PlanSearchAccess::expand(plan, parent);
            if (!child)
                break;
            metrics.generated++;

            stack.push_back(child);
            stack_copy.push_back(child);
            if (child->agenda.empty())
                return true;
            prepareAgenda(PlanSearchAccess::taskNetwork(plan), child);

            int index = childIndex++;
            unsigned long long fp = configurationFingerprint(plan);
            if (visited.find(fp) != visited.end()) {
                metrics.pruned++;
            } else {
                visited.insert(fp);
                metrics.closed = (int) visited.size();
                double score = heuristic ? heuristic->evaluate(plan, child) : 0.0;
                ScoredChild sc;
                sc.index = index;
                sc.score = score;
                children.push_back(sc);
            }

            // Undo the child so the next call expands the next sibling of
            // `parent`, exactly as the DFS loop does on backtracking.
            stack.pop_back();
            stack_copy.pop_back();
            PlanSearchAccess::releaseContext(plan, child);
        }

        // Stable heuristic ordering of the generated children. For LIFO the
        // lowest score must end at the back to be popped next.
        stable_sort(children.begin(), children.end(),
                [](const ScoredChild & a, const ScoredChild & b) {
                    return a.score < b.score;
                });
        if (lifo) {
            for (vector<ScoredChild>::reverse_iterator it = children.rbegin();
                    it != children.rend(); ++it) {
                vector<int> childPath(path);
                childPath.push_back(it->index);
                frontier.push_back(childPath);
                metrics.frontier_peak = max(metrics.frontier_peak,
                        (int) frontier.size());
            }
        } else {
            for (vector<ScoredChild>::const_iterator it = children.begin();
                    it != children.end(); ++it) {
                vector<int> childPath(path);
                childPath.push_back(it->index);
                frontier.push_back(childPath);
                metrics.frontier_peak = max(metrics.frontier_peak,
                        (int) frontier.size());
            }
        }
    }
    return false;
}
