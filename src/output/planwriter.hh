#ifndef HPDL_OUTPUT_PLANWRITER_HH
#define HPDL_OUTPUT_PLANWRITER_HH

#include <ostream>
#include <string>
// PlanStatistics lives in core (core/planner/planstatistics.hh): it is the
// second half of the PlanWriter input and Plan::getStatistics returns it.
#include "core/planner/planstatistics.hh"
#include "core/planner/treeprinter.hh"

class Plan;
class Method;
class StackNode;
class TaskNetwork;

/**
 * Output port: renders a solved plan (plus its statistics) on a stream.
 *
 * Adapters:
 *  - TextPlanWriter : the classic `:action (...) start: .. end: ..` lines
 *  - XmlPlanWriter  : the `-x` XML document
 *  - JsonPlanWriter : a plain JSON encoding of the actions and statistics
 *
 * A writer never searches: it only formats what Plan exposes.
 */
class PlanWriter {
    public:
        virtual ~PlanWriter(void) {}

        /**
         * Writes the plan in this adapter's format on `os`.
         * @param plan  a solved plan
         * @param stats statistics of the search that produced `plan`
         * @param os    destination stream
         */
        virtual void write(Plan * plan, const PlanStatistics & stats, std::ostream * os) = 0;

        /** Human readable format name ("text", "xml", "json"). */
        virtual const char * name(void) const = 0;
};

/**
 * Plain text adapter: the historical stdout / `-o` format
 * (`:action (...)` lines, `start:`/`end:` when the domain is timed).
 */
class TextPlanWriter : public PlanWriter {
    public:
        virtual void write(Plan * plan, const PlanStatistics & stats, std::ostream * os);
        virtual const char * name(void) const { return "text"; }
};

/**
 * XML adapter: the historical `-x` document (plan + statistics, optional
 * temporal network). Formatting is the one of output/xmlwriter.
 */
class XmlPlanWriter : public PlanWriter {
    public:
        virtual void write(Plan * plan, const PlanStatistics & stats, std::ostream * os);
        virtual const char * name(void) const { return "xml"; }
};

/**
 * JSON adapter: a plain encoding of the plan actions (`name`, `parameters`,
 * and `start`/`end` when the plan is timed) plus the search statistics.
 */
class JsonPlanWriter : public PlanWriter {
    public:
        virtual void write(Plan * plan, const PlanStatistics & stats, std::ostream * os);
        virtual const char * name(void) const { return "json"; }
};


/**
 * Adapter of the TreePrinter port: the `-t` decomposition tree trace (see
 * core/planner/treeprinter.hh and output/treewriter.cpp).
 */
class TreePlanWriter : public TreePrinter {
    public:
        virtual void printRoot(std::ostream * os, const std::vector<int> & roots) const;
        virtual void printNode(std::ostream * os, int printedId, const Method * method) const;
        virtual void printExpansion(std::ostream * os, const std::vector<StackNode *> & stack,
                                    const std::vector<int> & printed, const TaskNetwork * tasknetwork) const;
};

#endif
