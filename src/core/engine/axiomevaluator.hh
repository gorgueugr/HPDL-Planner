#ifndef HPDL_ENGINE_AXIOMEVALUATOR_HH
#define HPDL_ENGINE_AXIOMEVALUATOR_HH

class Header;
class Unifier;
class UnifierTable;

/**
 * Port: evaluation of Python axioms and functions (legacy SIADEX feature).
 *
 * The core never talks to the embedded interpreter: it asks the session for
 * this optional port (Engine::getAxiomEvaluator) and works with opaque code
 * handles. The input adapter (PAPI) implements it over bindings/python.
 * When the port is not installed (no interpreter in the build) axioms and
 * functions simply are not Python ones.
 */
class AxiomEvaluator {
    public:
        virtual ~AxiomEvaluator(void) {}

        /** Compiles python `code` for `func`; returns an opaque handle or 0 on error. */
        virtual void * compile(const Header * func, const char * code) = 0;

        /** Releases a handle returned by compile() (0 is ignored). */
        virtual void release(void * handle) = 0;

        /** Runs a compiled axiom or function; returns true on success. */
        virtual bool exec(void * handle, const Header * func, const Unifier * context,
                          UnifierTable * ut, double * res) const = 0;

        /** Runs the python module code queued while parsing (called once before planning). */
        virtual void execQueue(void) = 0;
};

#endif
