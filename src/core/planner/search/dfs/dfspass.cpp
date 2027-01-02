/**
 * The historical depth-first loop, shared by DepthFirstSearch and
 * IterativeDeepeningSearch (core/planner/search/dfs/dfspass.hh).
 *
 * The loop body is the one Plan::mainLoop() used to run, with the Plan
 * internals it touched reached through PlanSearchAccess (the only friend of
 * Plan declared for this purpose): same order of operations, messages,
 * counters and undo discipline. The only addition is the result value: it
 * tells the caller whether the pass found a solution, exhausted the tree, was
 * cut by FLAG_DEPTH_LIMIT (so IDS should deepen) or stopped by a search limit.
 *
 * Choice about Frontier: this loop keeps using Plan::stack (a vector) as its
 * open list instead of a LifoFrontier. Plan::stack is not just the open list:
 * getContext()/getCurrentAgenda() read it during expansion and it is the
 * context chain that has to stay in step with tasknetwork and stp, so
 * swapping it for an opaque frontier would duplicate that state. The Frontier
 * port exists (frontier.hh) with a LifoFrontier adapter for future
 * algorithms.
 */
#include "core/planner/search/dfs/dfspass.hh"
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

using namespace std;

DepthFirstPassResult runDepthFirstPass(Plan * plan, bool announceEmpty)
{
    vector<StackNode *> & stack = PlanSearchAccess::stack(plan);
    vector<StackNode *> & stack_copy = PlanSearchAccess::stackCopy(plan);
    TaskNetwork * tasknetwork = PlanSearchAccess::taskNetwork(plan);
    const Domain * domain = PlanSearchAccess::domain(plan);
    STP * stp = PlanSearchAccess::stp(plan);
    int & nodeCounter = PlanSearchAccess::nodeCounter(plan);

    const int FLAG_EXPANSIONS_LIMIT = plan->FLAG_EXPANSIONS_LIMIT;
    const int FLAG_DEPTH_LIMIT = plan->FLAG_DEPTH_LIMIT;
    const int FLAG_TLIMIT = plan->FLAG_TLIMIT;
    const clock_t TSTART = PlanSearchAccess::startTime(plan);

    StackNode * next;
    bool cut = false;

    stack_copy = stack;

    while (!stack.empty()) {
        if (FLAG_EXPANSIONS_LIMIT > 0 && nodeCounter >= FLAG_EXPANSIONS_LIMIT) {
            *plan->errStream() << "Limit number of expansions reached: "
                << FLAG_EXPANSIONS_LIMIT << "/" << nodeCounter << endl;
            return DFS_PASS_STOPPED;
        }
        if (FLAG_TLIMIT > 0 && FLAG_TLIMIT < ((clock() - TSTART) * 1.0)
                / (CLOCKS_PER_SEC * 1.0)) {
            *plan->errStream() << "Timeout: Maximun amount of time consumed: "
                << FLAG_TLIMIT << endl;
            return DFS_PASS_STOPPED;
        }
        // Plan::solve refuses to expand a context at the depth bound; remember
        // that so IDS knows there are deeper nodes to try in the next pass.
        if (FLAG_DEPTH_LIMIT > 0 && (int) stack.size() >= FLAG_DEPTH_LIMIT)
            cut = true;
        if (!(next = PlanSearchAccess::expand(plan, stack.back()))) {
            // if null is returned, there is nothing more to do in this
            // context. The changes are undone, and we go back to the previous
            // context.
            next = stack.back();
            // For the decomposition tree
            (void)stack_copy.back();

            stack.pop_back();
            // For the decomposition tree
            stack_copy.pop_back();

            if (stack.empty()) {
                if (announceEmpty)
                    *plan->errStream() << "\n[Error]: Empty stack\n";
                TaskNetwork * tn = PlanSearchAccess::taskNetwork(plan);
                TPlan & current = PlanSearchAccess::currentPlan(plan);
                if ((int) (plan->getEngine()->getTermTable()->variables.size()
                            - next->ttsize) > LIMIT_GARBAGE)
                    plan->getEngine()->getTermTable()
                        ->performGarbageCollection(next->ttsize);
                if (!domain->isTimed())
                    next->undo(tn, &current);
                else
                    next->undo(tn, &current, PlanSearchAccess::stp(plan));
                delete next;
                current.clear();
                return cut ? DFS_PASS_CUT : DFS_PASS_EXHAUSTED;
            }
            if ((int) (plan->getEngine()->getTermTable()->variables.size() - next->ttsize)
                    > LIMIT_GARBAGE)
                plan->getEngine()->getTermTable()->performGarbageCollection(next->ttsize);
            if (!domain->isTimed()) {
                next->undo(tasknetwork, &PlanSearchAccess::currentPlan(plan));
            }
            else {
                next->undo(tasknetwork, &PlanSearchAccess::currentPlan(plan), stp);
            }
            delete next;
        } else {
            // Otherwise a new context has been generated
            stack.push_back(next);
            // For the decomposition tree
            stack_copy.push_back(next);
            // If in the next context there are no pending tasks
            // it means we have reached the end condition
            if (next->agenda.empty()) {
                return DFS_PASS_SOLUTION;
            }

            // Drop duplicate agenda entries and apply the :inmediate /
            // join-point ordering restrictions (shared with the BFS adapter).
            prepareAgenda(tasknetwork, next);
        }
    }
    return cut ? DFS_PASS_CUT : DFS_PASS_EXHAUSTED;
}
