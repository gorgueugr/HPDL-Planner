/**
 * BreadthFirstSearch: the BFS adapter of the search port
 * (core/planner/search/bfs/bfssearch.hh).
 *
 * The open list is a FIFO queue of paths from the root; a path is the vector
 * of child indices chosen at each level. To expand a queued node the plan is
 * restarted (PlanSearchAccess::restart) and the path is replayed by
 * re-expanding each ancestor and discarding the preceding siblings. The
 * children of the reached context are then enumerated in order, normalized
 * with prepareAgenda (same normalization as DFS) and queued; the first child
 * with an empty agenda is the shallowest solution.
 */
#include "core/planner/search/bfs/bfssearch.hh"
#include "core/planner/search/agendaprep.hh"
#include "core/planner/search/planaccess.hh"
#include "core/planner/plan.hh"
#include "core/planner/stacknode.hh"
#include "core/domain/domain.hh"
#include "core/htn/tasknetwork.hh"
#include "core/engine/engine.hh"
#include "core/common/termTable.hh"
#include "core/common/constants.hh"
#include "core/common/clock.hh"
#include <deque>
#include <vector>
#include <ctime>

using namespace std;

/** Undoes a generated context and frees it, as the DFS loop does on backtrack. */
static void releaseContext(Plan * plan, const Domain * domain, StackNode * node)
{
    TaskNetwork * tasknetwork = PlanSearchAccess::taskNetwork(plan);
    TPlan & currentPlan = PlanSearchAccess::currentPlan(plan);
    STP * stp = PlanSearchAccess::stp(plan);

    if ((int) (plan->getEngine()->getTermTable()->variables.size() - node->ttsize)
            > LIMIT_GARBAGE)
        plan->getEngine()->getTermTable()->performGarbageCollection(node->ttsize);
    if (!domain->isTimed()) {
        node->undo(tasknetwork, &currentPlan);
    } else {
        node->undo(tasknetwork, &currentPlan, stp);
    }
    delete node;
}

bool BreadthFirstSearch::search(Plan * plan)
{
    vector<StackNode *> & stack = PlanSearchAccess::stack(plan);
    vector<StackNode *> & stack_copy = PlanSearchAccess::stackCopy(plan);
    const Domain * domain = PlanSearchAccess::domain(plan);
    int & nodeCounter = PlanSearchAccess::nodeCounter(plan);

    const int FLAG_EXPANSIONS_LIMIT = plan->FLAG_EXPANSIONS_LIMIT;
    const int FLAG_TLIMIT = plan->FLAG_TLIMIT;
    const bool FLAG_TREE = plan->FLAG_TREE;
    const clock_t TSTART = PlanSearchAccess::startTime(plan);

    // Root task IDs, in the order the decomposition tree expands them
    if (FLAG_TREE) {
        *plan->errStream() << "Root:";
        const vector<int> & roots = plan->getRootOrder();
        for (size_t j = 0; j != roots.size(); j++) {
            *plan->errStream() << roots[j] << "-";
        }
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

    // FIFO open list of paths: the sequence of child indices from the root.
    deque<vector<int> > frontier;
    frontier.push_back(vector<int>());

    while (!frontier.empty()) {
        if (limitsHit())
            return false;

        vector<int> path = frontier.front();
        frontier.pop_front();

        // Rewind to the initial plan state and replay the path from the root.
        PlanSearchAccess::restart(plan);
        bool replayFailed = false;

        for (size_t depth = 0; depth < path.size() && !replayFailed; depth++) {
            StackNode * parent = stack.back();
            int want = path[depth];
            StackNode * target = 0;

            for (int k = 0; k <= want; k++) {
                if (limitsHit())
                    return false;
                target = PlanSearchAccess::expand(plan, parent);
                if (!target) {
                    // The stored path no longer matches the tree (should not
                    // happen on deterministic domains): drop this frontier node.
                    replayFailed = true;
                    break;
                }
                if (k < want) {
                    releaseContext(plan, domain, target);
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

        // Enumerate the children of the reached context and queue them.
        StackNode * parent = stack.back();
        int childIndex = 0;
        while (true) {
            if (limitsHit())
                return false;
            StackNode * child = PlanSearchAccess::expand(plan, parent);
            if (!child)
                break;

            stack.push_back(child);
            stack_copy.push_back(child);
            if (child->agenda.empty())
                return true;
            prepareAgenda(PlanSearchAccess::taskNetwork(plan), child);

            vector<int> childPath(path);
            childPath.push_back(childIndex++);
            frontier.push_back(childPath);

            // Undo the child so the next call expands the next sibling of
            // `parent`, exactly as the DFS loop does on backtracking.
            stack.pop_back();
            stack_copy.pop_back();
            releaseContext(plan, domain, child);
        }
    }
    return false;
}
