/**
 * Agenda post-processing shared by the search strategies
 * (core/planner/search/agendaprep.hh). The body is the block the historical
 * DFS loop ran after creating a context, moved here verbatim so BFS applies
 * exactly the same normalization.
 */
#include "core/planner/search/agendaprep.hh"
#include "core/planner/stacknode.hh"
#include "core/htn/tasknetwork.hh"

using namespace std;

void prepareAgenda(TaskNetwork * tasknetwork, StackNode * context)
{
    // Eliminar posibles duplicados en la agenda
    int inmediate = -1;
    for (unsigned int i = 0; i < context->agenda.size(); i++) {
        // look for whether any of the tasks in the agenda
        // is inmediate.
        if (tasknetwork->isInmediate(context->agenda[i].first)) {
            if (inmediate == -1) {
                inmediate = i;
            }
            else if (context->agenda[inmediate].first > context->agenda[i].first) {
                inmediate = i;
            }
        }
        for (unsigned int j = 0; j != context->agenda.size();) {
            if (i != j && context->agenda[i].first
                    == context->agenda[j].first) {
                context->agenda.erase(context->agenda.begin() + j);
            } else
                j++;
        }
    }

    // Hay alguna inmediate
    if (inmediate != -1) {
        // Perform a restructuring of the agenda in the current
        // context. This restructuring guarantees that the conditions
        // imposed by the inmediate clauses are not violated
        unsigned int i = 0;
        while (i < context->agenda.size()) {
            // if task e is not a predecessor in the task network
            // of the inmediate it is discarded from being expanded
            // in this round.
            if (!tasknetwork->before(context->agenda[i].first + 1,
                        context->agenda[inmediate].first + 1)) {
                context->explored.push_back(context->agenda[i]);
                context->agenda.erase(context->agenda.begin() + i);
            } else
                i++;
        }
        // if any task remains (besides the inmediate)
        // it means that it must be executed before the inmediate
        // therefore the inmediate is discarded in this round.
        if (context->agenda.size() > 1) {
            context->explored.push_back(context->agenda[inmediate]);
            context->agenda.erase(context->agenda.begin() + inmediate);
        }
    } else {
        // guarantee that join points are performed correctly
        // by not allowing any task to be executed before the
        // count.
        unsigned int i = 0;
        int a, b;
        bool borrada;
        while (i < context->agenda.size()) {
            borrada = false;
            for (unsigned int j = 0; j < context->agenda.size()
                    && !borrada; j++) {
                a = context->agenda[i].first;
                b = context->agenda[j].first;
                if (a != b)
                    // if task j is executed before task i, i is
                    // discarded in this round
                    if (tasknetwork->before(b + 1, a + 1)) {
                        context->explored.push_back(context->agenda[i]);
                        context->agenda.erase(context->agenda.begin() + i);
                        borrada = true;
                    }
            }
            if (!borrada)
                i++;
        }
    }
}
