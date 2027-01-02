/**
 * TreePlanWriter: adapter of the TreePrinter port (core/planner/treeprinter.hh).
 *
 * It renders the `-t` decomposition tree trace emitted during the search.
 * The format is the one tools/format_output.py reads: the `Root:` line with
 * the root task ids, one `===`/`Tarea:<n>` block per expanded node with the
 * method of its task, then the closing block with the unifications, the
 * `Lista de tareas` numbering and the `###` separator.
 */
#include "output/planwriter.hh"
#include "core/planner/stacknode.hh"
#include "core/htn/method.hh"
#include "core/htn/tasknetwork.hh"
#include "core/unify/unifier.hh"

using namespace std;

void TreePlanWriter::printRoot(ostream * os, const vector<int> & roots) const
{
    *os << "Root:";
    for (size_t j = 0; j != roots.size(); j++) {
        *os << roots[j] << "-";
    }
}

void TreePlanWriter::printNode(ostream * os, int printedId, const Method * method) const
{
    *os << "\n===" << endl;
    *os << "Tarea:" << printedId << endl;
    if (method) {
        *os << endl;
        method->print(os);
    }
}

void TreePlanWriter::printExpansion(ostream * os, const vector<StackNode *> & stack,
                                    const vector<int> & printed, const TaskNetwork * tasknetwork) const
{
    *os << "\n===" << endl;
    for (size_t i = 0; i < stack.size(); i++) {
        StackNode * node = stack[i];
        int explored_size = node->explored.size();

        // There are still garbage tasks at the end, it can be checked with explored
        if (explored_size > 0) {
            // If there are unifications (>=)
            if (node->unif >= 0) {
                Unifier * uf = node->utable->getUnifierAt(node->unif);
                vSubstitutions substitutions = uf->substitutions;

                if (substitutions.size() > 0) {
                    uf->printUnifications(os);
                }
            }
        }
    }
    *os << "===" << endl;

    tasknetwork->printDebug(os, printed);
    *os << "###" << endl;
}
