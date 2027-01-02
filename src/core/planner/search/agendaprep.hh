#ifndef HPDL_SEARCH_AGENDAPREP_HH
#define HPDL_SEARCH_AGENDAPREP_HH

class TaskNetwork;
class StackNode;

/**
 * Post-processing of a freshly generated context.
 *
 * It is the block the DFS loop runs right after a new context is created:
 * it removes duplicate agenda entries and applies the :inmediate / join-point
 * ordering restrictions. Every strategy must run it so that a context queued
 * by one algorithm is the same context the historical DFS would expand.
 */
void prepareAgenda(TaskNetwork * tasknetwork, StackNode * context);

#endif
