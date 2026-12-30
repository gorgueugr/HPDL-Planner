/**
 * This class defines the API for accessing the parser information from an
 * external program
 */

#ifndef PAPI_HH
#define PAPI_HH

#include "core/common/constants.hh"
#include <iostream>
#include <fstream>
#include <assert.h>
#include <vector>
#include "core/unify/unify.hh"
#include "core/common/timeunits.hh"
#include "core/engine/axiomevaluator.hh"
#include "core/engine/modelparser.hh"
#include "bindings/python/pythonWrapper.hh"
#include "input/hddl/hddl.hh"
#include "input/modelloader.hh"
class Domain;
class Problem;
class TermTable;
class Engine;

using namespace std;

ifstream * openfile(const char * fileName);
ofstream * openwfile(const char * fileName);

// Time unit handling: TimeUnit, TU_Transform and TimeUnit2String live in
// core/common/timeunits.hh (model types, included above).

/**
 * Structure that stores the planner and parser API.
 * it contains metainformation essential for the planning process
 * and for parsing.
 * It is a base class from which all the necessary information
 * can be extracted.
**/
class PAPI: public AxiomEvaluator, public ModelParserPort {
    public:
    /**
    * The class constructor.
    * If a term table is passed, the PAPI uses it borrowed and the model
    * (domain, problem and table) becomes property of the session (Engine);
    * the PAPI does not free it. Without argument it creates its own table and frees everything.
    **/
    explicit PAPI(TermTable * shared_termtable = 0);

    /**
    * The destructor.
    * Frees the memory occupied by the domain and the problem and other
    * data structures
    **/
        virtual ~PAPI(void);

    /**
    * Parses the domain and the problem.
    * @param domainfile The domain file.
    * @param problemfile The problem file.
    * @param fast if true it performs a fast parse, without reachability tests
    * or others.
    * @return true on success, error otherwise.
    **/
        bool parse(const char * domainfile, const char * problemfile, bool fast=false);






    /**
    * Returns the domain object loaded from a file.
    **/
    inline const Domain * getDomain(void) const {return domain;};

    /**
    * Returns the problem object loaded from a file.
    **/
    inline const Problem * getProblem(void) const {return problem;};

    Domain * domain;
    Problem * problem;
    TermTable * termtable;

    // Session the error stream belongs to (0 = no session)
    Engine * engine;
    virtual void setEngine(Engine * e) {engine = e; wpython.setEngine(e);}
    // true if the PAPI owns the model and must free it in its destructor
    bool ownsModel;

    // identifier of the currently open file
    // -1 means none. The names live in the session (Engine::recordSource)
    // so the core can name a source without knowing the parser facade.
    int fileid;

    // class that contains the python interpreter
    PythonWrapper wpython;


    /**
    * Prints the SIADEX version used.
    */
    const char * ver(void) const;

    /** SIADEX version string (does not need a PAPI instance). */
    static const char * version(void);



    /**
    * Returns the temporal configuration in the current plan.
    */
    const char * getTFormat(void) const;

    time_t getTStart(void) const;

    TimeUnit getTUnit(void) const;

    /**
    * Sets temporal configuration parameters.
    **/
    void setFlagTUnit(TimeUnit tu);

    void setTFormat(string s);

    void setMTHorizon(int t);

    void setRTHorizon(int t);

    void setTStart(time_t t);

    /**
    * Registry of input adapters (HPDL bison, HDDL native). Loading
    * a domain/problem tries them in order instead of branching with
    * hddl::looksLike. See input/modelloader.hh.
    **/
    ModelLoaderRegistry * loaders;

    // ModelParserPort (core/engine/modelparser.hh): the parsing adapter the
    // Engine delegates to. The PAPI lends the model pointers to the session.
    virtual Domain * parsedDomain(void) const {return domain;}
    virtual Problem * parsedProblem(void) const {return problem;}
    virtual TermTable * parsedTermTable(void) const {return termtable;}
    virtual bool hasErrors(void) const {return errors;}
    virtual PAPI * api(void) {return this;}

    // AxiomEvaluator port (core/engine/axiomevaluator.hh): the python
    // axioms/functions are evaluated by the embedded interpreter (wpython).
    virtual void * compile(const Header * func, const char * code);
    virtual void release(void * handle);
    virtual bool exec(void * handle, const Header * func, const Unifier * context,
                      UnifierTable * ut, double * res) const;
    virtual void execQueue(void);

    // --- Frontend parse state: PDDL/HPDL requirements and parser diagnostics ---
    // (they used to live in Domain; only the frontends use them. Domain keeps
    // only isTimed(), which addRequirement sets for :durative-actions.)

    /**
     * Adds a requirement to the list. :durative-actions (implied by
     * :timed-initial-literals) marks the loaded domain as timed.
     */
    void addRequirement(const char * requirement);

    /** Whether the requirement holds (including the PDDL implications: :adl => ...). */
    bool hasRequirement(const char * requirement) const;

    /** flag vars for avoid to show repeat error msg */
    bool errtyping;
    bool errfluents;
    bool errdisjunctive;
    bool errexistential;
    bool erruniversal;
    bool errnegative;
    bool errconditionals;
    bool errmetatags;
    bool errhtn;
    bool errder;
    bool errdurative;

    // flag to avoid defining the domain twice
    bool loaded;

    /** Records a file as the current origin (fileid = id of the new entry). */
    void recordFile(const std::string & name);

    /** Name of a recorded source file ("" if unknown) and how many there are. */
    std::string fileName(int id) const;
    int fileCount(void) const;

    /** Error stream of the session (cerr if the PAPI has no session). */
    ostream * errStream(void);

    /** HPDL parsing from the already read text (used by HpdlLoader). */
    Domain * parseDomainText(const std::string & text, const std::string & origin);
    Problem * parseProblemText(const std::string & text, const std::string & origin);
    /** Accessors used by the input adapters (see modelloader.cpp). */
    void setDomainCounters(int errors, int warnings) {n_domain_errors = errors; n_domain_warnings = warnings;}
    void setProblemCounters(int errors, int warnings) {n_problem_errors = errors; n_problem_warnings = warnings;}
    void markErrors(void) {errors = true;}
    hddl::DomainInfo & getHddlInfo(void) {return hddlInfo;}
    Domain * getModifiableDomain(void) {return domain;}
    void setDomain(Domain * d) {domain = d;}
    void setProblem(Problem * p) {problem = p;}

    // flag to indicate whether there was any kind of error during the parsing
    // of the pddl.
    bool errors;

    /**
    * Automatic translation HDDL -> HPDL (see input/hddl/hddl.hh). The files
    * HDDL are recognized by their structure, so it is not necessary to indicate the
    * format: a .hpdl or a .hddl can be passed indistinctly.
    * It is disabled with setHddlInput(false).
    */
    inline void setHddlInput(bool v=true) {hddlInput = v; if(loaders) loaders->setHddlEnabled(v);}


    /**
    * Returns the number of errors detected in the problem file
    **/
    inline int getNProblemErrors(void) const {return n_problem_errors;};

    /**
    * Returns the number of warnings detected in the problem file
    **/
    inline int getNProblemWarnings(void) const {return n_problem_warnings;};

    /**
    * Returns the number of errors detected in the domain file
    **/
    inline int getNDomainErrors(void) const {return n_domain_errors;};

    /**
    * Returns the number of warnings detected in the domain file
    **/
    inline int getNDomainWarnings(void) const {return n_domain_warnings;};

    protected:
        Domain *  loadDomain(const char * domainfile);
        Problem * loadProblem(const char * domainfile);
    Domain * loadDomain(istream * flow, const char * debugname);
    Problem * loadProblem(istream * flow, const char * debugname);
    int n_problem_errors;
    int n_problem_warnings;
    int n_domain_errors;
    int n_domain_warnings;

    // requirements declared by the domain being parsed
    vector<string> requirements;

    // fallback registry when the PAPI has no session
    std::vector<std::string> ownFiles;

    // HDDL translation (see input/hddl/hddl.hh)
    bool hddlInput;
    hddl::DomainInfo hddlInfo;
};

#endif
