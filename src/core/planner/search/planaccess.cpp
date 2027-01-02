/**
 * Narrow accessor to Plan's search internals (core/planner/search/planaccess.hh).
 *
 * The only class that uses it is the DFS adapter; Plan friends this class so
 * the loop lives in search/dfs/dfssearch.cpp instead of plan.cpp.
 */
#include "core/planner/search/planaccess.hh"
#include "core/planner/plan.hh"
#include "core/planner/stacknode.hh"
#include <algorithm>

#ifdef USE_AC3
#include "core/constraints/tcnm-ac3.hh"
#endif

vector<StackNode *> & PlanSearchAccess::stack(Plan * plan)
{
    return plan->stack;
}

vector<StackNode *> & PlanSearchAccess::stackCopy(Plan * plan)
{
    return plan->stack_copy;
}

TaskNetwork * PlanSearchAccess::taskNetwork(Plan * plan)
{
    return plan->tasknetwork;
}

const Domain * PlanSearchAccess::domain(Plan * plan)
{
    return plan->domain;
}

STP * PlanSearchAccess::stp(Plan * plan)
{
    return plan->stp;
}

TPlan & PlanSearchAccess::currentPlan(Plan * plan)
{
    return plan->plan;
}


StackNode * PlanSearchAccess::expand(Plan * plan, StackNode * context)
{
    return plan->solve(context);
}

int & PlanSearchAccess::nodeCounter(Plan * plan)
{
    return plan->nodeCounter;
}

clock_t PlanSearchAccess::startTime(Plan * plan)
{
    return plan->TSTART;
}

void PlanSearchAccess::restart(Plan * plan)
{
    const Domain * domain = plan->domain;

    // Undo every active context from the deepest one back to the root, so the
    // shared domain/problem objects (variable bindings, cloned task networks,
    // causal links, state literals, temporal network) recover their initial
    // values before the structures are thrown away.
    while (!plan->stack.empty()) {
        StackNode * node = plan->stack.back();
        plan->stack.pop_back();
        if (plan->tasknetwork != 0) {
            if (!domain->isTimed())
                node->undo(plan->tasknetwork, &plan->plan);
            else
                node->undo(plan->tasknetwork, &plan->plan, plan->stp);
        }
        delete node;
    }
    plan->stack_copy.clear();
    plan->plan.clear();
    if (plan->tasknetwork) {
        delete plan->tasknetwork;
        plan->tasknetwork = 0;
    }
    if (plan->state) {
        delete plan->state;
        plan->state = 0;
    }
    if (plan->stp) {
        delete plan->stp;
        plan->stp = 0;
    }
    if (plan->schedule) {
        delete plan->schedule;
        plan->schedule = 0;
    }

    // Same initial structures Plan::init() and Plan::solve() build.
    plan->state = plan->problem->getInitialState()->clone();
    plan->stack.push_back(new StackNode(plan->getEngine()));
    // The decomposition tree copy starts with the root, as in DFS.
    plan->stack_copy.push_back(plan->stack.back());
    plan->tasknetwork = plan->problem->getInitialGoal()->clone();
    plan->rootOrder = plan->tasknetwork->printOrder();
    for (int j = 0; j < plan->tasknetwork->getNumOfNodes(); j++) {
        if (std::find(plan->rootOrder.begin(), plan->rootOrder.end(), j)
                == plan->rootOrder.end())
            plan->rootOrder.push_back(j);
    }
    plan->tasknetwork->initializeAgenda(&(plan->stack.front()->agenda), -1);

    if (domain->isTimed()) {
        plan->stp = new STP();
        plan->stp->InsertTPoint();
        plan->stp->InsertTPoint();
        plan->stp->AddTConstraint2(0, 1, 0, POS_INF);
    }
}
