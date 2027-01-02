#ifndef HPDL_ENGINE_MODELPARSER_HH
#define HPDL_ENGINE_MODELPARSER_HH

class Domain;
class Problem;
class TermTable;
class Engine;
class PAPI;

/**
 * Port: parsing adapter plugged into an Engine session.
 *
 * The Engine never sees the input facade: it delegates parse() and the model
 * pointers to this interface, which input/papi.hh implements (PAPI). That
 * keeps the core free of any include of the input layer. The adapter lends
 * the model pointers; the Engine frees them (see Engine's destructor).
 */
class ModelParserPort {
    public:
        virtual ~ModelParserPort(void) {}

        /** Binds the adapter to its session (the Engine calls it on install). */
        virtual void setEngine(Engine * e) = 0;

        /** Loads domain and problem files through the registered frontends. */
        virtual bool parse(const char * domainfile, const char * problemfile, bool fast) = 0;

        virtual Domain * parsedDomain(void) const = 0;
        virtual Problem * parsedProblem(void) const = 0;
        virtual TermTable * parsedTermTable(void) const = 0;
        virtual bool hasErrors(void) const = 0;

        /** The concrete facade, opaque outside input/ (Engine::getAPI). */
        virtual PAPI * api(void) = 0;
};

#endif
