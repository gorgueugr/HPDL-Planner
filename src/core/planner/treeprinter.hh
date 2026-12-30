#ifndef HPDL_CORE_PLANNER_TREEPRINTER_HH
#define HPDL_CORE_PLANNER_TREEPRINTER_HH

#include <ostream>
#include <vector>

class Method;
class StackNode;
class TaskNetwork;

/**
 * Port: format of the `-t` decomposition tree.
 *
 * The planner emits the tree while it searches (Plan::expand and the search
 * loop call this port). The text of the trace -- the `Root:` line, the task
 * numbers, the method of each expanded node, the unifications, the
 * `Lista de tareas` and the `###` separators read by tools/format_output.py
 * -- is a presentation concern: output/planwriter implements it
 * (TreePlanWriter). With no printer installed nothing is written for `-t`.
 */
class TreePrinter {
    public:
        virtual ~TreePrinter(void) {}

        /** `Root:` line: the root task ids, in the order the tree expands them. */
        virtual void printRoot(std::ostream * os, const std::vector<int> & roots) const = 0;

        /** One expanded node of the branch: its printed number and its method (0 if none). */
        virtual void printNode(std::ostream * os, int printedId, const Method * method) const = 0;

        /** Closing block of an expansion: unifications, task list and `###`. */
        virtual void printExpansion(std::ostream * os, const std::vector<StackNode *> & stack,
                                    const std::vector<int> & printed, const TaskNetwork * tasknetwork) const = 0;
};

#endif
