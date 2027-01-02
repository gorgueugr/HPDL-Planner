#ifndef HPDL_SEARCH_STATEFINGERPRINT_HH
#define HPDL_SEARCH_STATEFINGERPRINT_HH

class Plan;
class State;

/**
 * 64-bit FNV-1a fingerprint of the literals of a state, independent of the
 * hash-table bucket iteration order (used by cycle pruning and heuristics).
 */
unsigned long long stateFingerprint(State * st);

/**
 * Fingerprint of the whole search configuration: the world state plus the
 * pending task multiset of the active context (agenda and explored tasks,
 * normalized so clones and restarts of the same configuration hash equally).
 * Used as the key of the closed/visited sets of BFS and IDS.
 */
unsigned long long configurationFingerprint(Plan * plan);

#endif
