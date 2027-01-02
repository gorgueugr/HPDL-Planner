#ifndef HPDL_SEARCH_PLANACCESS_HH
#define HPDL_SEARCH_PLANACCESS_HH

#include <ctime>
#include <vector>

#include "core/planner/stacknode.hh"
#include "core/planner/search/rng.hh"
#include "core/planner/search/searchmetrics.hh"

class Plan;
class StackNode;
class TaskNetwork;
class Domain;
class STP;
class Frontier;
class Heuristic;

/**
 * Narrow accessor to Plan's search internals, for the search strategies in
 * core/planner/search/.
 *
 * Plan declares `friend class PlanSearchAccess` so the DFS adapter can run the
 * historical main loop from outside plan.cpp without making the whole Plan
 * public. Every accessor below is one of the few internals the loop needs;
 * nothing else of Plan is reachable through this header.
 */
class PlanSearchAccess {
    public:
        /** The context stack (Plan::stack): the DFS open list and the chain
         *  read by getContext()/getCurrentAgenda() during expansion. */
        static std::vector<StackNode *> & stack(Plan * plan);

        /** Copy of the stack kept for the decomposition tree (Plan::stack_copy). */
        static std::vector<StackNode *> & stackCopy(Plan * plan);

        /** The current task network (Plan::tasknetwork). */
        static TaskNetwork * taskNetwork(Plan * plan);

        /** The domain being solved (Plan::domain). */
        static const Domain * domain(Plan * plan);

        /** The temporal network, or 0 on non-temporal domains (Plan::stp). */
        static STP * stp(Plan * plan);

        /** The partial plan being built (Plan::plan). */
        static TPlan & currentPlan(Plan * plan);


        /** In-context expansion / backtracking step: Plan::solve(StackNode *).
         *  Returns the next context or 0 when this context is exhausted. */
        static StackNode * expand(Plan * plan, StackNode * context);

        /** Generated-node counter used by FLAG_EXPANSIONS_LIMIT (Plan::nodeCounter). */
        static int & nodeCounter(Plan * plan);

        /** Search start clock used by FLAG_TLIMIT (Plan::TSTART). */
        static clock_t startTime(Plan * plan);

        /** Injected open-list adapter (Plan::frontier, owned by Plan). */
        static const Frontier * frontier(Plan * plan);

        /** Injected heuristic adapter (Plan::heuristic, owned by Plan). */
        static const Heuristic * heuristic(Plan * plan);

        /** Real search metrics of the running strategy (Plan::searchMetrics). */
        static SearchMetrics & searchMetrics(Plan * plan);

        /** Session RNG state, for deterministic replay in BFS/IDS. */
        static PlannerRngState randomState(Plan * plan);
        static void setRandomState(Plan * plan, const PlannerRngState & state);

        /**
         * Undoes a generated context (garbage-collecting the term table when
         * it grew too much) and frees it, as the DFS loop does on backtracking.
         */
        static void releaseContext(Plan * plan, StackNode * context);

        /**
         * Rewinds the search to the initial plan state: every active context
         * is undone (deepest first) and released, and the state, task network,
         * temporal network and root context are rebuilt from the problem, as
         * Plan::init()/solve() do before the strategy starts. Counters and
         * timers are kept so limits and statistics cover the whole search.
         *
         * A stateful strategy with an open list (BreadthFirstSearch) uses it
         * to replay a frontier path from the root.
         */
        static void restart(Plan * plan);
};

#endif
