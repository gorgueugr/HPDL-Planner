/**
 * Heuristic adapters (core/planner/search/heuristic.hh).
 *
 *  - ZeroHeuristic       : always 0 (default, no guidance)
 *  - AgendaSizeHeuristic : pending tasks (agenda + explored) of the context
 *  - GoalCountHeuristic  : non-inline pending task headers/tasks (remaining goals)
 *  - PlanCostHeuristic   : size of the partial plan (actions chosen so far)
 *
 * They read only the public Plan/StackNode API, so they work for any strategy
 * (BreadthFirstSearch orders its generated children by the heuristic score).
 */
#include "core/planner/search/heuristic.hh"
#include "core/planner/plan.hh"
#include "core/planner/stacknode.hh"
#include "core/htn/tasknetwork.hh"
#include "core/htn/task.hh"
#include "core/htn/taskheader.hh"
#include "core/htn/primitivetask.hh"

using namespace std;

double ZeroHeuristic::evaluate(const Plan * plan, const StackNode * context) const
{
    (void) plan;
    (void) context;
    return 0.0;
}

double AgendaSizeHeuristic::evaluate(const Plan * plan, const StackNode * context) const
{
    (void) plan;
    if (!context)
        return 0.0;
    return (double) (context->agenda.size() + context->explored.size());
}

static bool isPendingNonInline(const TaskNetwork * tn, int taskid)
{
    if (!tn || taskid < 0 || taskid >= tn->getNumOfNodes())
        return false;
    const Task * t = tn->getTask(taskid);
    if (!t)
        return false;
    if (t->isTaskHeader())
        return !((const TaskHeader *) t)->isInlineTask();
    if (t->isPrimitiveTask())
        return !((const PrimitiveTask *) t)->isInline();
    return false;
}

double GoalCountHeuristic::evaluate(const Plan * plan, const StackNode * context) const
{
    if (!plan || !context)
        return 0.0;
    const TaskNetwork * tn = plan->getTaskNetwork();
    int count = 0;
    for (VAgenda::const_iterator it = context->agenda.begin();
            it != context->agenda.end(); ++it)
        if (isPendingNonInline(tn, it->first))
            count++;
    for (VAgenda::const_iterator it = context->explored.begin();
            it != context->explored.end(); ++it)
        if (isPendingNonInline(tn, it->first))
            count++;
    return (double) count;
}

double PlanCostHeuristic::evaluate(const Plan * plan, const StackNode * context) const
{
    (void) context;
    if (!plan)
        return 0.0;
    const TPlan * p = plan->getPlan();
    return p ? (double) p->size() : 0.0;
}

Heuristic * Heuristics::create(const string & name)
{
    if (name == "zero")
        return new ZeroHeuristic();
    if (name == "goal_count")
        return new GoalCountHeuristic();
    if (name == "agenda_size")
        return new AgendaSizeHeuristic();
    if (name == "plan_cost")
        return new PlanCostHeuristic();
    return 0;
}

vector<string> Heuristics::names(void)
{
    vector<string> out;
    out.push_back("zero");
    out.push_back("goal_count");
    out.push_back("agenda_size");
    out.push_back("plan_cost");
    return out;
}
