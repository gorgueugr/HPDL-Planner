/**
 * State and configuration fingerprints (core/planner/search/statefingerprint.hh).
 *
 * stateFingerprint was the cycle-pruning hash of plan.cpp; it is shared here
 * with the closed lists of BFS/IDS. configurationFingerprint extends it with
 * the pending tasks of the current context so two search nodes with the same
 * world state but different remaining goals are not conflated.
 */
#include "core/planner/search/statefingerprint.hh"
#include "core/planner/plan.hh"
#include "core/planner/stacknode.hh"
#include "core/htn/tasknetwork.hh"
#include "core/htn/task.hh"
#include "core/htn/taskheader.hh"
#include "core/htn/primitivetask.hh"
#include "core/common/constants.hh"
#include <algorithm>
#include <cstring>
#include <vector>

using namespace std;

static const unsigned long long FNV_OFFSET = 1469598103934665603ULL;
static const unsigned long long FNV_PRIME = 1099511628211ULL;

static inline void mix(unsigned long long & h, unsigned long long v)
{
    h ^= v;
    h *= FNV_PRIME;
}

unsigned long long stateFingerprint(State * st)
{
    ISTable * table = st->getLiteralTable();
    vector<unsigned long long> parts;
    parts.reserve(table->size());
    for (ISTable::iterator it = table->begin(); it != table->end(); ++it) {
        const Literal * lit = it->second;
        unsigned long long h = FNV_OFFSET;
        h ^= (unsigned long long) ((unsigned int) lit->getId());
        h *= FNV_PRIME;
        const KeyList * ps = lit->getParameters();
        h ^= (unsigned long long) ((unsigned int) ps->size());
        h *= FNV_PRIME;
        for (KeyList::const_iterator k = ps->begin(); k != ps->end(); ++k) {
            h ^= (unsigned long long) ((unsigned int) k->first);
            h *= FNV_PRIME;
            unsigned int bits = 0;
            memcpy(&bits, &(k->second), sizeof(bits));
            h ^= (unsigned long long) bits;
            h *= FNV_PRIME;
        }
        parts.push_back(h);
    }
    sort(parts.begin(), parts.end());
    unsigned long long total = FNV_OFFSET;
    for (size_t i = 0; i < parts.size(); i++) {
        total ^= parts[i];
        total *= FNV_PRIME;
    }
    return total;
}

static void addPendingTask(vector<unsigned long long> & parts,
        const TaskNetwork * tn, int taskid, bool backtrack)
{
    unsigned long long h = FNV_OFFSET;
    mix(h, (unsigned long long) (unsigned int) taskid);
    mix(h, backtrack ? 1ULL : 0ULL);
    if (tn && taskid >= 0 && taskid < tn->getNumOfNodes()) {
        const Task * t = tn->getTask(taskid);
        if (t) {
            mix(h, (unsigned long long) (unsigned int) t->getId());
            mix(h, (unsigned long long) (unsigned int) t->getMetaId());
            const KeyList * ps = t->getParameters();
            mix(h, (unsigned long long) ps->size());
            for (KeyList::const_iterator k = ps->begin(); k != ps->end(); ++k) {
                // Variables are anonymous/renamable: hash a sentinel, not the
                // session variable id (which changes across clones/restarts).
                if (k->first < -1)
                    mix(h, 0xffffffffULL);
                else
                    mix(h, (unsigned long long) (unsigned int) k->first);
                unsigned int bits = 0;
                memcpy(&bits, &(k->second), sizeof(bits));
                mix(h, (unsigned long long) bits);
            }
        }
    }
    parts.push_back(h);
}

unsigned long long configurationFingerprint(Plan * plan)
{
    State * st = const_cast<State *>(plan->getState());
    unsigned long long total = st ? stateFingerprint(st) : FNV_OFFSET;
    const TaskNetwork * tn = plan->getTaskNetwork();
    const StackNode * ctx = plan->getCurrentContext();
    if (!ctx)
        return total;

    vector<unsigned long long> pending;
    for (VAgenda::const_iterator it = ctx->agenda.begin();
            it != ctx->agenda.end(); ++it)
        addPendingTask(pending, tn, it->first, it->second);
    for (VAgenda::const_iterator it = ctx->explored.begin();
            it != ctx->explored.end(); ++it)
        addPendingTask(pending, tn, it->first, it->second);
    sort(pending.begin(), pending.end());
    mix(total, (unsigned long long) pending.size());
    for (size_t i = 0; i < pending.size(); i++)
        mix(total, pending[i]);
    return total;
}
