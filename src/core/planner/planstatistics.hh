#ifndef HPDL_CORE_PLANNER_PLANSTATISTICS_HH
#define HPDL_CORE_PLANNER_PLANSTATISTICS_HH

/**
 * Snapshot of the statistics the planner collects for a solved plan.
 *
 * It is model data (Plan::getStatistics) that the output adapters render
 * (see output/planwriter.hh, which includes this header). It lived in the
 * output port header, which made core/planner/plan.hh include output/.
 */
struct PlanStatistics {
    int primitives;
    int inlines;
    long long planning_ticks;
    int nodes;
    int expansions;
    int inferences;
    double planning_time_seconds;
    int iterations;
    int generated;
    int expanded;
    int frontier_peak;
    int closed;
    int pruned;
};

#endif
