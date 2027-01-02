#include "core/planner/selector.hh"
#include "core/planner/plan.hh"
#include "core/domain/domain.hh"
#include "core/common/meta.hh"
#include "core/htn/task.hh"
#include "core/htn/taskheader.hh"
#include <climits>

int Selector::selectFromAgenda( Plan * plan){
    return plan->getCurrentAgenda()->back().first;
};

int Selector::selectTask(Plan * plan){
    return plan->getCurrentContext()->offspring->size() -1;
};

int Selector::selectMethod(Plan * plan){
    return 0;
};

int Selector::selectUnification(Plan * plan) {
    return 0;
};

int AgendaFifoSelector::selectFromAgenda(Plan * plan) {
    const VAgenda * agenda = plan->getCurrentAgenda();
    if (!agenda || agenda->empty())
        return -1;
    return agenda->front().first;
}

int MostConstrainedSelector::selectFromAgenda(Plan * plan) {
    const VAgenda * agenda = plan->getCurrentAgenda();
    if (!agenda || agenda->empty())
        return -1;
    const TaskNetwork * tn = plan->getTaskNetwork();
    const Domain * domain = plan->getDomain();
    int best = agenda->back().first;
    int bestCandidates = INT_MAX;
    int bestGround = -1;
    for (VAgenda::const_iterator it = agenda->begin(); it != agenda->end(); ++it) {
        int tid = it->first;
        int candidates = INT_MAX;
        int ground = 0;
        if (tn && tid >= 0 && tid < tn->getNumOfNodes()) {
            const Task * t = tn->getTask(tid);
            if (t) {
                if (domain && t->getMetaId() >= 0
                        && t->getMetaId() < (int) domain->metainfo.size()) {
                    MetaTH * mth = dynamic_cast<MetaTH *>(
                            domain->metainfo[t->getMetaId()]);
                    if (mth)
                        candidates = (int) mth->candidates.size();
                }
                const KeyList * ps = t->getParameters();
                for (KeyList::const_iterator k = ps->begin(); k != ps->end(); ++k)
                    if (k->first >= 0)
                        ground++;
            }
        }
        if (candidates < bestCandidates
                || (candidates == bestCandidates && ground > bestGround)) {
            best = tid;
            bestCandidates = candidates;
            bestGround = ground;
        }
    }
    return best;
}

int RandomMethodsSelector::selectMethod(Plan * plan) {
    const StackNode * context = plan->getCurrentContext();
    if (!context || !context->methods || context->methods->empty())
        return 0;
    return plan->nextRandom() % (unsigned int) context->methods->size();
}

Selector * Selectors::create(const string & name) {
    if (name == "default")
        return new Selector();
    if (name == "agenda_fifo")
        return new AgendaFifoSelector();
    if (name == "most_constrained")
        return new MostConstrainedSelector();
    if (name == "random_methods")
        return new RandomMethodsSelector();
    return 0;
}

vector<string> Selectors::names(void) {
    vector<string> out;
    out.push_back("default");
    out.push_back("agenda_fifo");
    out.push_back("most_constrained");
    out.push_back("random_methods");
    return out;
}

