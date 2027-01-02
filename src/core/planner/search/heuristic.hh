#ifndef HPDL_SEARCH_HEURISTIC_HH
#define HPDL_SEARCH_HEURISTIC_HH

#include <string>
#include <vector>

class Plan;
class StackNode;

/**
 * Node-evaluation port for search strategies.
 *
 * A heuristic scores the current context: estimated cost-to-go from the
 * partial plan to a solution, 0 meaning "no guidance". BreadthFirstSearch
 * orders its generated children by the score; the other strategies currently
 * ignore it. CLI: --heuristic <name>.
 *
 * Adapters:
 *  - ZeroHeuristic       : always 0 (default, no guidance)
 *  - GoalCountHeuristic  : non-inline pending tasks (remaining goals)
 *  - AgendaSizeHeuristic : pending tasks in agenda + explored
 *  - PlanCostHeuristic   : partial plan size
 */
class Heuristic {
    public:
        virtual ~Heuristic(void) {}

        /** Short name for diagnostics and for --search configuration ("zero"). */
        virtual const char * name(void) const = 0;

        /** Estimated cost-to-go of the current context; 0 = no guidance. */
        virtual double evaluate(const Plan * plan, const StackNode * context) const = 0;
};

/** Default adapter: no guidance at all. */
class ZeroHeuristic : public Heuristic {
    public:
        virtual const char * name(void) const { return "zero"; }
        virtual double evaluate(const Plan * plan, const StackNode * context) const;
};

/** Number of pending tasks in the context (agenda + explored set aside). */
class AgendaSizeHeuristic : public Heuristic {
    public:
        virtual const char * name(void) const { return "agenda_size"; }
        virtual double evaluate(const Plan * plan, const StackNode * context) const;
};

/** Number of non-inline pending tasks (remaining goal/tasks to expand). */
class GoalCountHeuristic : public Heuristic {
    public:
        virtual const char * name(void) const { return "goal_count"; }
        virtual double evaluate(const Plan * plan, const StackNode * context) const;
};

/** Number of actions already in the partial plan. */
class PlanCostHeuristic : public Heuristic {
    public:
        virtual const char * name(void) const { return "plan_cost"; }
        virtual double evaluate(const Plan * plan, const StackNode * context) const;
};

/** Heuristic registry/factory by name. */
class Heuristics {
    public:
        /**
         * Creates the adapter registered under `name` ("zero", "goal_count",
         * "agenda_size", "plan_cost"), or 0 if no heuristic has that name.
         * The caller owns the returned object.
         */
        static Heuristic * create(const std::string & name);

        /** Registered heuristic names in listing order. */
        static std::vector<std::string> names(void);
};

#endif
