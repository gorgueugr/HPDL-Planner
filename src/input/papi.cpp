#include "input/papi.hh"
#include <string>
#include <sstream>
#include "input/hpdl/MyLexer.hh"
#include "core/engine/engine.hh"
#include "core/domain/problem.hh"
#include "core/domain/domain.hh"

char ver_str[] = ""
"\nSiadex Planner\nOscar García, Luis Castillo, Juan Fdez-Olivares\n\n"
"Parsing process: Ignacio Vellido\n";

extern int yyparse(Engine * engine, PAPI * papi);

// the object that contains the lexer (used by the generated grammar)
MyLexer * lexer=0;

PAPI::PAPI(TermTable * shared_termtable)
{
    lexer =0;
    domain = 0;
    problem = 0;
    engine = 0;
    if(shared_termtable){
        termtable = shared_termtable;
        ownsModel = false;
    }
    else {
        termtable = new TermTable();
        ownsModel = true;
    }
    this->errors = false;
    fileid=-1;
    srand((unsigned int)time(0));
    n_problem_errors=0;
    n_problem_warnings=0;
    n_domain_errors=0;
    n_domain_warnings=0;
    hddlInput=true;
    errtyping = false;
    errfluents = false;
    errdisjunctive = false;
    errexistential = false;
    erruniversal = false;
    errnegative = false;
    errconditionals = false;
    errmetatags = false;
    errhtn = false;
    errder = false;
    errdurative = false;
    loaded = false;
    loaders = ModelLoaders::create(hddlInput);
};

bool PAPI::parse(const char * domainfile, const char * problemfile, bool fast)
{
    domain=loadDomain(domainfile);
    if(domain && !this->errors){
    problem=loadProblem(problemfile);
    }
    if(domain && problem && !this->errors) {
    if(!fast) {
        *errStream() << "( ----- ) Performing reachability test." << endl;
        tasktablecit i, e = domain->getEndTask();
        for(i = domain->getBeginTask(); i != e; i++)
        (*i).second->isReachable(errStream());
        *errStream() << "( ----- )" << endl;
    }
    return true;
    }
    return false;
};




PAPI::~PAPI(void)
{
    if(lexer)
    delete lexer;
    lexer = 0;
    if(ownsModel){
        if(problem)
        delete problem;
        if(domain)
        delete domain;
        if(termtable)
        delete termtable;
    }
    ModelLoaders::destroy(loaders);
    loaders = 0;
};

ifstream * openfile(const char * fileName)
{
    assert(fileName != NULL);
    ifstream * tmp = new ifstream();
    tmp->open(fileName,ios::in);
    if(!tmp->is_open())
    {
        std::cerr << "Unable to open file: " << fileName << "\n";
    return 0;
    }
    return tmp;
}

ofstream * openwfile(const char * fileName)
{
    assert(fileName != NULL);
    ofstream * tmp = new ofstream();
    tmp->open(fileName,ios::out);
    if(!tmp->is_open())
    {
        std::cerr << "Unable to open file: " << fileName << "\n";
    return 0;
    }
    return tmp;
}

Domain * PAPI::loadDomain(const char * domainfile)
{
    domain= 0;

    std::string text;
    if(!hddl::readWholeFile(domainfile,&text)){
        *errStream() << "Unable to open file: " << domainfile << "\n";
        this->errors = true;
        return domain;
    }

    // Frontend selection lives in the loader registry: the first adapter
    // that claims the text loads it (HDDL native, then bison HPDL).
    ModelLoader * loader = loaders ? loaders->select(text) : 0;
    if(loader){
        Domain * loaded = 0;
        loader->loadDomain(this, text, domainfile, &loaded);
        domain = loaded;
        return domain;
    }

    istringstream flow(text);
    return loadDomain(&flow,domainfile);
}

Domain * PAPI::loadDomain(istream * flow, const char * debugname)
{
    lexer = new MyLexer(flow,errStream(),engine);
    lexer->setFileName(debugname);
    recordFile(debugname);
    domain = new Domain(engine);

    if(yyparse(engine, this) || lexer->getErrors()){
    this->errors = true;
    }

    n_domain_warnings = lexer->getWarnings();
    n_domain_errors = lexer->getErrors();

    if(getNDomainErrors() || getNDomainWarnings()){
    *errStream() << "################################################################################" << endl;
        *errStream() << getNDomainErrors() << " errors " << getNDomainWarnings() << " warnings parsing domain file: " << debugname << endl;
    *errStream() << "--------------------------------------------------------------------------------" << endl;
    }
    delete lexer;
    lexer = 0;
    return domain ;
}

Problem * PAPI::loadProblem(const char * problemfile)
{
    problem = 0;

    std::string text;
    if(!hddl::readWholeFile(problemfile,&text)){
        *errStream() << "Unable to open file: " << problemfile << "\n";
        this->errors =true;
        return problem;
    }

    ModelLoader * loader = loaders ? loaders->select(text) : 0;
    if(loader){
        Problem * loaded = 0;
        loader->loadProblem(this, text, problemfile, &loaded);
        problem = loaded;
        return problem;
    }

    istringstream flow(text);
    return loadProblem(&flow,problemfile);
}

Problem * PAPI::loadProblem(istream * flow, const char * debugname){
    lexer = new MyLexer(flow,errStream(),engine);
    lexer->setFileName(debugname);
    recordFile(debugname);
    problem = new Problem(domain);


    if(yyparse(engine, this) || lexer->getErrors()){
    this->errors = true;
    }

    n_problem_warnings = lexer->getWarnings();
    n_problem_errors = lexer->getErrors();

    if(getNProblemErrors() || getNProblemWarnings()){
    *errStream() << "################################################################################" << endl;
        *errStream() << getNProblemErrors() << " errors " << getNProblemWarnings() << " warnings parsing problem file: " << debugname << endl;
    *errStream() << "--------------------------------------------------------------------------------" << endl;
    }

    delete lexer;
    lexer = 0;
    return problem;
}

void PAPI::recordFile(const std::string & name)
{
    fileid = engine ? engine->recordSource(name)
                    : (int) (ownFiles.push_back(name), ownFiles.size() - 1);
}

std::string PAPI::fileName(int id) const
{
    if (engine)
        return engine->sourceName(id);
    if (id < 0 || id >= (int) ownFiles.size())
        return std::string();
    return ownFiles[id];
}

int PAPI::fileCount(void) const
{
    return engine ? engine->sourceCount() : (int) ownFiles.size();
}

ostream * PAPI::errStream(void)
{
    return engine ? engine->err() : &cerr;
}

Domain * PAPI::parseDomainText(const std::string & text, const std::string & origin)
{
    istringstream flow(text);
    return loadDomain(&flow, origin.c_str());
}

Problem * PAPI::parseProblemText(const std::string & text, const std::string & origin)
{
    istringstream flow(text);
    return loadProblem(&flow, origin.c_str());
}

const char * PAPI::ver(void) const
{
    return ver_str;
};

const char * PAPI::version(void)
{
    return ver_str;
};



const char * PAPI::getTFormat(void)const {
    if(problem)
    return problem->TFORMAT.c_str();
    else
    return domain->TFORMAT.c_str();
}

time_t PAPI::getTStart(void) const {
    if(problem)
    return problem->FLAG_TIME_START;
    else
    return domain->FLAG_TIME_START;
}

TimeUnit PAPI::getTUnit(void) const {
    if(problem)
    return problem->FLAG_TIME_UNIT;
    else
    return domain->FLAG_TIME_UNIT;
}

void PAPI::setFlagTUnit(TimeUnit tu){
    if(problem)
    problem->FLAG_TIME_UNIT = tu;
    else
    domain->FLAG_TIME_UNIT = tu;
}

void PAPI::setTFormat(string s){
    if(problem)
    problem->TFORMAT = s;
    else
    domain->TFORMAT = s;
}

void PAPI::setMTHorizon(int t){
    if(problem)
    problem->MAX_THORIZON = t;
    else
    domain->MAX_THORIZON = t;
}

void PAPI::setRTHorizon(int t){
    if(problem)
    problem->REL_THORIZON = t;
    else
    domain->REL_THORIZON = t;
}

void PAPI::setTStart(time_t t){
    if(problem)
    problem->FLAG_TIME_START = t;
    else
    domain->FLAG_TIME_START = t;
};


// --- AxiomEvaluator port (core/engine/axiomevaluator.hh) ---------------------

void * PAPI::compile(const Header * func, const char * code)
{
    return (void *) wpython.parse(func, code);
}

void PAPI::release(void * handle)
{
#ifdef PYTHON_FOUND
    if(handle)
        Py_DECREF((PyObject *) handle);
#endif
}

bool PAPI::exec(void * handle, const Header * func, const Unifier * context,
                UnifierTable * ut, double * res) const
{
    return wpython.exec((PyObject *) handle, func, context, ut, res);
}

void PAPI::execQueue(void)
{
    wpython.execQueue();
}

// --- Frontend parse state: requirements and parser diagnostics --------------

void PAPI::addRequirement(const char * requirement)
{
    if(!hasRequirement(requirement))
        requirements.push_back(requirement);
    if(domain && !domain->isTimed() && hasRequirement(":durative-actions"))
        domain->setTimed();
}

bool PAPI::hasRequirement(const char * requirement) const
{
    vector<string>::const_iterator i;
    for(i=requirements.begin(); i!= requirements.end();i++)
        if(0==(*i).compare(requirement))
            return true;

    //special cases (implies).
    if(strcmp(requirement,":strips") == 0 && hasRequirement(":adl"))
        return true;
    if(strcmp(requirement,":typing") == 0 && hasRequirement(":adl"))
        return true;
    if(strcmp(requirement,":negative-preconditions") == 0 && (hasRequirement(":adl") || hasRequirement(":quantified-preconditions")))
        return true;
    if(strcmp(requirement,":disjunctive-preconditions") == 0 && (hasRequirement(":adl") || hasRequirement(":quantified-preconditions")))
        return true;
    if(strcmp(requirement,":equality") == 0 && hasRequirement(":adl"))
        return true;
    if(strcmp(requirement,":quantified-preconditions") == 0 && hasRequirement(":adl"))
        return true;
    if(strcmp(requirement,":conditional-effects") == 0 && hasRequirement(":adl"))
        return true;
    if(strcmp(requirement,":durative-actions") == 0 && hasRequirement(":timed-initial-literals")){
        return true;
    }

    return false;
}
