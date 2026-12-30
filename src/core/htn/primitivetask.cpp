#include "core/htn/primitivetask.hh"
#include <math.h>
#include "core/planner/state.hh"
#include "core/domain/problem.hh"
#include "core/domain/domain.hh"
#include "core/undo/undoARLiteralState.hh"
#include "core/undo/undoChangeProducer.hh"
#include "core/lang/function.hh"
#include "core/planner/plan.hh"
#include "core/planner/causalTable.hh"
#include "core/lang/textTag.hh"
#include "core/common/timeunits.hh"
#include "core/unify/unifier.hh"

//Variable to control the printing

extern string str2XML(string s);
extern vector<pair<time_t,time_t> > * schedule;


    PrimitiveTask::PrimitiveTask(Engine * e, int id, int mid)
: SessionObject(e), Task(e, id,mid), tpoints(0,0)
{
    precondition = 0;
    effect = 0;
    inlinet=0;
    tconstraints = 0;
    contextIndex = -1;
};

    PrimitiveTask::PrimitiveTask(Engine * e, int id, int mid, const KeyList * kl)
: SessionObject(e), Task(e, id,mid,kl), tpoints(0,0)
{
    precondition = 0;
    effect = 0;
    inlinet=0;
    tconstraints = 0;
    contextIndex = -1;
};

    PrimitiveTask::PrimitiveTask(Engine * e, const PrimitiveTask * o)
: SessionObject(e), Task(e, o->getId(),o->getMetaId(),o->getParameters()), tpoints(o->tpoints)
{
    if(o->precondition)
        precondition = (Goal *) o->precondition->clone();
    else
        precondition = 0;
    if(o->effect)
        effect = (Effect *) o->effect->clone();
    else
        effect = 0;
    if(o->tconstraints){
        this->tconstraints = new vector<TCTR>();
        for_each(o->tconstraints->begin(),o->tconstraints->end(),CloneVCT(this->tconstraints));
    }
    else
        tconstraints = 0;

    inlinet=o->inlinet;
    contextIndex = -1;
};

    PrimitiveTask::~PrimitiveTask() {
        if(precondition)
            delete precondition;
        if(effect)
            delete effect;
        if(tconstraints)
            for_each(tconstraints->begin(),tconstraints->end(),DeleteVCT());
    };

void PrimitiveTask::toxml(XmlWriter * writer, bool complete) const
{
    writer->startTag("primitive")
        ->addAttrib("name",getName())
        ->addAttrib("id",getId());


    if(engine->getCurrentPlan() && engine->getCurrentPlan()->hasPlan()){
        const TaskNetwork * tn = engine->getCurrentPlan()->getTaskNetwork();
        pair<time_t,time_t> i1, i2;
        char s[128];

        writer->addAttrib("indx",tn->getIndexOf(this));
        if(engine->getCurrentPlan()->getDomain()->isTimed()){
            i1 = engine->getCurrentPlan()->getTimeRef(tpoints.first);
            i2 = engine->getCurrentPlan()->getTimeRef(tpoints.second);

            if(i1.first != 0){
                strftime(s,127,engine->getCurrentPlan()->XML_TFORMAT.c_str(),localtime(&(i1.first)));
                writer->addAttrib("start",s);}

                if(i1.second != 0){
                    strftime(s,127,engine->getCurrentPlan()->XML_TFORMAT.c_str(),localtime(&(i1.second)));
                    writer->addAttrib("latest_start",s);}

                    if(i2.first != 0){
                        strftime(s,127,engine->getCurrentPlan()->XML_TFORMAT.c_str(),localtime(&(i2.first)));
                        writer->addAttrib("end",s);}

                        if(i2.second != 0){
                            strftime(s,127,engine->getCurrentPlan()->XML_TFORMAT.c_str(),localtime(&(i2.second)));
                            writer->addAttrib("latest_end",s);}

                            if(i1.first != 0 && i2.first != 0) {
                                float div = TU_Transform[engine->getCurrentPlan()->getProblem()->FLAG_TIME_UNIT];
                                float duration = (i2.first - i1.first)/div;
                                writer->addAttrib("duration",duration);
                            }


                            writer->addAttrib("start_point",(int)tpoints.first);
                            writer->addAttrib("end_point",(int)tpoints.second);
        }

        string output,value;
        tagv_cite tb, te = engine->getDomain()->metainfo[getMetaId()]->getEndTags();
        for(tb = engine->getDomain()->metainfo[getMetaId()]->getBeginTags(); tb!= te; tb++){
            writer->startTag("meta");
            writer->addAttrib("name",(*tb)->getName());
            value = ((TextTag *)(*tb))->getValue();
            if(engine->getCurrentPlan()->getDomain()->isTimed())
                output = replaceVars(value,&tpoints,engine->getCurrentPlan()->getSchedule());
            else
                output = replaceVars(value,0,0);
            writer->addCharacter(output);
            writer->endTag();
        }

        // get the task definition from the domain, to extract the uninstantiated parameters
        const Task * def = engine->getCurrentPlan()->getDomain()->getTaskMetaID(getId(),getMetaId());

        writer->startTag("parameters");
        // print the parameters
        pkey parameter,def_parameter;
        string name;
        ToXMLKey w(writer, engine);
        for(int i=0; i<sizep();i++){
            parameter = getParameter(i);
            def_parameter = def->getParameter(i);
            name = engine->getTermTable()->getTerm(def_parameter)->getName();
            name = name.substr(1);
            writer->startTag("parameter")
                ->addAttrib("pos",i)
                ->addAttrib("name",name);
            w(parameter);
            writer->endTag();
        }
        writer->endTag();

        // Add the predecessor and successor tasks
        const Task * t;
        // Predecessors from the task network
        int indx = tn->getIndexOf(this);
        // Actually we look for the predecessors and successors of task indx+1 since to the index we have
        // we must add one because the task network inserts a task as a fictitious initial node
        indx++;
        intvit b, e;
        e = tn->getPredEnd(indx);
        for(b=tn->getPredBegin(indx);b!=e;b++) {
            // One must subtract one from the index because the task network inserts a task as a fictitious initial node that does not exist
            if(tn->getNumOfNodes() > (*b) && (*b)>0) {
                int indx_tmp = tn->getIndexOf(tn->getTask(*b));
                indx_tmp--;
                writer->startTag("dependence")
                    ->addAttrib("type","ordering")
                    ->addAttrib("indx",indx_tmp)
                    ->addAttrib("id",tn->getTask(*b)->getId())
                    ->addAttrib("name",tn->getTask(*b)->getName())
                    ->endTag();
            }
        }


        // Predecessors from the causal links
        const CLTable * ct;
        cltcite bt, et;

        ct = causalTable.getConsumedLinks(this);
        if(ct) {
            et = ct->end();
            for(bt=ct->begin();bt!=et;bt++) {
                t = (*bt)->getProducer();
                if(t) {
                    if(t->isPrimitiveTask()){
                        int indx_tmp = tn->getIndexOf(t);
                        writer->startTag("dependence")
                            ->addAttrib("type","causal_link")
                            ->addAttrib("indx",indx_tmp)
                            ->addAttrib("id",t->getId())
                            ->addAttrib("name",t->getName())
                            ->endTag();
                    }
                }
            }
        }
        // Get a list of the effects produced by this action
        if(contextIndex != -1){
            writer->startTag("effect");
            const StackNode * context = engine->getCurrentPlan()->getContext(contextIndex);
            undocit i,e = context->stateChanges.end();
            for(i = context->stateChanges.begin(); i != e; i++)
                (*i)->toxml(writer);
            writer->endTag();
        }
    }
    else{
        writer->startTag("parameters");
        for_each(parameters.begin(),parameters.end(), ToXMLKey(writer, engine));
        writer->endTag();

        writer->startTag("precondition");
        if(precondition){
            ToXML<Goal,XmlWriter> tx(writer);
            tx(precondition);
        }
        writer->endTag();

        writer->startTag("effect");
        if(effect){
            ToXML<Effect,XmlWriter> tx(writer);
            tx(effect);
        }
        writer->endTag();
    }

    writer->endTag();
}

Expression * PrimitiveTask::clone(void) const
{
    return new PrimitiveTask(engine, this);
}

bool PrimitiveTask::applyEffects(State * sta, VUndo * undo, Unifier * uf)
{
    bool v = true;
    if(effect)
        v = effect->apply(sta,undo,uf);
    contextIndex = engine->getCurrentPlan()->getContextIndex();
    commitEffects(sta,undo,this);
    return v;
}

void PrimitiveTask::commitEffects(State * sta, VUndo * undo, const PrimitiveTask * producer)
{
    // the effects do not insert anything in the state, they only delete, this happens
    // this way because I have detected errors when the insertion is performed
    // before the deletion. Things you have just inserted can be deleted
    // Suppose for example the following effect
    // (and (literal ?a) (not literal ?b))
    // if ?a and ?b have unified to the same constant called c,
    // if the insertion is done before the deletion (what happened with the
    // old recursive algorithm that resolved the effects in order)
    // you can delete (literal c) which you do not expect in most
    // cases when you write the domain.
    ISTable_mrange range;
    Literal * l;
    isit j;

    if(!producer->getEngine()->getCurrentPlan()->getDomain()->isTimed()){
        undoit i,e = undo->end();
        for(i = undo->begin(); i != e; i++) {
            if((*i)->isUndoARLiteralState()) {
                if(((UndoARLiteralState *) *i)->wasAdded()) {
                    l = ((UndoARLiteralState *) *i)->getLiteral();
                    range = sta->getModificableRange(l->getId());
                    j=find_if(range.first,range.second,EqualLit(l->getParameters()));
                    /* The literal is not in the state, I add it */
                    while((j=find_if(range.first,range.second,EqualLit(l->getParameters()))) != range.second){
                        if((*j).second->isLEffect()){
                            Literal * old = (*j).second;
                            if(((LiteralEffect *)(*j).second)->isMaintain())
                                ((LiteralEffect *)l)->setMaintain();
                            sta->getLiteralTable()->erase(j);
                            // the literal being replaced was the same fact:
                            // the undo has to put it back (a literal of the
                            // opposite sign is not the same fact)
                            if(old != l && old->getPol() == l->getPol())
                                ((UndoARLiteralState *) *i)->setPrevious(old);
                        }
                        range = sta->getModificableRange(l->getId());
                    }
                    l->setProducer(producer);
                    sta->addLiteral(l);
                }
            }
        }
    }
    else
    {
        VUndo undos2Add;

        undoit i,e = undo->begin() + undo->size();
        for(i = undo->begin(); i != e; i++) {
            if((*i)->isUndoARLiteralState()) {
                l = ((UndoARLiteralState *) *i)->getLiteral();
                if(((UndoARLiteralState *) *i)->wasAdded()) {
                    range = sta->getModificableRange(l->getId());
                    while((j=find_if(range.first,range.second,EqualLit(l->getParameters()))) != range.second){
                        if((*j).second->isLEffect()){
                            Literal * old = (*j).second;
                            if(((LiteralEffect *)(*j).second)->isMaintain())
                                ((LiteralEffect *)l)->setMaintain();
                            sta->getLiteralTable()->erase(j);
                            // the literal being replaced was the same fact:
                            // the undo has to put it back (a literal of the
                            // opposite sign is not the same fact)
                            if(old != l && old->getPol() == l->getPol())
                                ((UndoARLiteralState *) *i)->setPrevious(old);
                        }
                        range = sta->getModificableRange(l->getId());
                    }
                    l->setProducer(producer);
                    sta->addLiteral(l);
                }
            }
            else if((*i)->isUndoChangeValue()){
                l = (Function *) ((UndoChangeValue *) *i)->getTarget();
                // I need to register the producer changes of the functions
                // to undo them later. Unlike literals
                // that are generated/deleted every time they are introduced in the state,
                // functions (fluents) remain during the whole execution, that is why
                // it is important to restore them completely to their original state after
                // a backtracking.
                undos2Add.push_back(new UndoChangeProducer(producer->getEngine(), l,l->getProducer()));
                l->setProducer(producer);
            }
        }

        int s = undo->size();
        for(int k=0; k<s; k++) {
            e = undo->begin() + k;
            if((*e)->isUndoARLiteralState()) {
                l = ((UndoARLiteralState *) *e)->getLiteral();
                if(!((UndoARLiteralState *) *e)->wasAdded()) {
                    range = sta->getModificableRange(l->getId());
                    // if nothing has been added that cancels the negation of the literal
                    if((j=find_if(range.first,range.second,EqualLit(l->getParameters()))) == range.second){
                        LiteralEffect * notl = (LiteralEffect *) ((LiteralEffect *)l)->clone();
                        notl->setPolarity(false);
                        undo->push_back(new UndoARLiteralState(producer->getEngine(), notl,true));
                        notl->setProducer(producer);
                        sta->addLiteral(notl);
                    }
                }
            }
        }
        undo->insert(undo->end(),undos2Add.begin(),undos2Add.end());
    }
}


pkey PrimitiveTask::getTermId(const char * name) const
{
    keylistcit i = searchTermName(name);
    if(i != parameters.end())
        return (*i);

    pkey result(-1,-1);
    if(precondition){
        result = precondition->getTermId(name);
        if(result.first != -1)
            return result;
    }

    if(effect){
        result = effect->getTermId(name);
        if(result.first != -1)
            return result;
    }

    if(tconstraints) {
        vector<TCTR>::const_iterator b = tconstraints->begin(), e = tconstraints->end();
        while(b != e) {
            result = b->second->compGetTermId(name);
            if(result.first != -1)
                return result;
            b++;
        }
    }

    return result;
}

bool PrimitiveTask::hasTerm(int id) const
{
    keylistcit i = searchTermId(id);
    if(i != parameters.end())
        return true;

    if(precondition)
        if(precondition->hasTerm(id))
            return true;

    if(effect)
        if(effect->hasTerm(id))
            return true;

    if(tconstraints) {
        vector<TCTR>::const_iterator b = tconstraints->begin(), e = tconstraints->end();
        while(b != e) {
            if(b->second->compHasTerm(id))
                return true;
            b++;
        }
    }

    return false;
}

void PrimitiveTask::renameVars(Unifier * u, VUndo * undo) {
    varRenaming(u,undo);

    if(precondition)
        precondition->renameVars(u,undo);

    if(effect)
        effect->renameVars(u,undo);

    if(tconstraints)
        for_each(tconstraints->begin(),tconstraints->end(),RVCT(u,undo));
}

bool PrimitiveTask::isReachable(ostream * err) const
{
    if(precondition) {
        if(!precondition->isReachable(err,true)){
            *err << "In action: " << getName() << " defined near or in: ";
            *err << "[" << engine->sourceName(engine->getDomain()->metainfo[getMetaId()]->fileid) << "]";
            *err << ":" << engine->getDomain()->metainfo[getMetaId()]->linenumber << endl;
            return false;
        }
        else
            return true;
    }
    return true;
};

bool PrimitiveTask::provides(const Literal * l) const
{
    if(effect)
        return effect->provides(l);
    return false;
};


EvaluatedTCs * PrimitiveTask::evalDurationExp(const State * state, const Unifier * context) const {
    vector<TCTR>::const_iterator b = tconstraints->begin(), e = tconstraints->end();
    EvaluatedTCs * evaluated = new EvaluatedTCs();
    pkey ret;
    while(b != e) {
        ret = b->second->eval(state,context);
        if(ret.first == INT_MAX){
            delete evaluated;
            return 0;
        }
        evaluated->push_back(make_pair(b->first,ret.second));
        b++;
    }
    return evaluated;
};


