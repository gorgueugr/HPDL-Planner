#include "core/htn/compoundtask.hh"
#include "core/htn/method.hh"
#include "core/domain/domain.hh"
#include "core/planner/plan.hh"
#include "core/common/constants.hh"
#include "core/lang/textTag.hh"

extern bool PRINT_NUMBERTYPE;
extern bool PRINT_OBJECTTYPE;
extern bool PRINT_DEFINEDTYPES;

extern bool PRINT_NUMBERTYPE;
extern bool PRINT_OBJECTTYPE;
extern bool PRINT_DEFINEDTYPES;

template<class T>
struct CloneVM
{
    CloneVM(vector<T *> * v, const CompoundTask * a) {this->v = v;arg = a;};
    void operator()(const T * e)
    {
        v->push_back((T *) e->clone(arg));
    };
    vector<T *> * v;
    const CompoundTask * arg;
};

CompoundTask::CompoundTask(Engine * e, int id, int mid)
    : SessionObject(e), Task(e, id,mid), tpoints(0,0) {
    first = false;
    random = false;
}

CompoundTask::CompoundTask(Engine * e, int id, int mid, const KeyList * v)
    : SessionObject(e), Task(e, id,mid,v), tpoints(0,0) {
    first = false;
    random = false;
}

CompoundTask::CompoundTask(Engine * e, const CompoundTask * other)
    : SessionObject(e), Task(e, other->getId(),other->getMetaId(),other->getParameters()), tpoints(other->tpoints) {
    for_each(other->methods.begin(),other->methods.end(),CloneVM<Method>(&methods,other));
    first = other->first;
    random = other->random;
}

CompoundTask::~CompoundTask(void)
{
    for_each(methods.begin(),methods.end(),Delete<Method>());
};

void CompoundTask::addMethod(Method * m)
{
  methods.push_back(m);
}

void CompoundTask::toxml(XmlWriter * writer, bool complete) const
{
}


Expression * CompoundTask::clone(void) const
{
   return new CompoundTask(engine, this);
}

pkey CompoundTask::getTermId(const char * name) const
{
    pkey result(-1,-1);
    for(methodcit j = methods.begin(); j!= methods.end(); j++)
    {
        result = (*j)->getTermId(name);
        if(result.first != -1)
            return result;
    }
    return result;
}

bool CompoundTask::hasTerm(int id) const
{
    return find_if(methods.begin(),methods.end(),[id](const Method * m){return m->hasTerm(id);}) != methods.end();
}

void CompoundTask::renameVars(Unifier * u, VUndo * undo)
{
    methodcit i, e = methods.end();
    for(i=methods.begin();i!=e;i++)
	(*i)->renameVars(u,undo);
}

bool CompoundTask::isReachable(ostream * err) const
{

    methodcit i, e = methods.end();

    for(i=methods.begin();i!=e; i++){
	if(!(*i)->isReachable(err)) {
	    *err << "In task: " << getName() << " defined near or in: ";
	    *err << "[" << engine->sourceName(engine->getDomain()->metainfo[getMetaId()]->fileid) << "]";
	    *err << ":" << engine->getDomain()->metainfo[getMetaId()]->linenumber << endl;
	    return false;
	}
    }
    return true;
};

bool CompoundTask::provides(const Literal * l) const
{
    if(find_if(methods.begin(),methods.end(),[l](const Method * m){return m->provides(l);}) !=  methods.end())
	return true;
    else
	return false;
};


