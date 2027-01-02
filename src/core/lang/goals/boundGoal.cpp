#include "core/lang/goals/boundGoal.hh"
#include "core/common/constants.hh"

//Variable to control the printing

BoundGoal::BoundGoal(Engine * e, const BoundGoal * o) 
    : SessionObject(e), Goal(e, o) 
{
    var = (FluentVar *) o->var->cloneEvaluable(); 
    exp = (Evaluable *) o->exp->cloneEvaluable();
};

Expression * BoundGoal::clone(void) const
{
    return new BoundGoal(engine, this);
};

UnifierTable * BoundGoal::getUnifiers(const State * state, const Unifier * context, bool inheritPolarity, Protection * p) const
{
    bool pol = true;
    // determine whether the predicate is negated
    if((!getPolarity() || !inheritPolarity) && (!(!getPolarity() && !inheritPolarity)))
        pol = false;

    if(pol)
    {
	pkey res = exp->eval(state,context);
	pkey val = var->eval(state,context);
	if(res.first != INT_MAX)
	{
	    // if the variable has already been bound by
	    // a previous unification
	    // check that the unification matches
	    // the thing we want to unify with.
	    if(val.first != INT_MAX) {
		if(!(res.first == val.first && res.second == val.second))
		    return 0;
		else {
		    Unifier * u = 0;
		    if(context)
			 u = context->clone();
		    else
			u = new Unifier(engine);
		    UnifierTable * ut = new UnifierTable();
		    ut->addUnifier(u);
		    return ut;
		} 
	    }
	    else {
		// otherwise perform the substitution
		Unifier * u;
		if(context)
		    u = context->clone();
		else
		    u = new Unifier(engine);
		u->addSubstitution(var->getId().first,res);
		UnifierTable * ut = new UnifierTable();
		ut->addUnifier(u);
		return ut;
	    }
	}
	else
	    return 0;
    }
    UnifierTable * ut = new UnifierTable();
    ut->addUnifier(context->clone());
    return ut;
};

bool BoundGoal::isReachable(ostream * err, bool pol) const
{
    return true;
};

void BoundGoal::renameVars(Unifier* u, VUndo* undo)
{
    var->compRenameVars(u,undo);
    exp->compRenameVars(u,undo);
};

pkey BoundGoal::getTermId(const char* n) const
{
    pkey ret(-1,0);
    ret = var->compGetTermId(n);
    if(ret.first != -1)
	return ret;
    return exp->compGetTermId(n);
};

bool BoundGoal::hasTerm(int id) const
{
    if(var->compHasTerm(id))
	return true;
    else
	return exp->compHasTerm(id);
};

void BoundGoal::print(ostream* os, int nindent, const PrintOptions & opts) const
{
	string s(nindent,' ');


	*os << s << "(bind ";
    
	// The bound variable and the expression print plain: no types
	PrintOptions sub = opts;
	sub.numberType = false;
	sub.objectType = false;
	sub.definedTypes = false;

	var->printEvaluable(os,0,sub);

	exp->printEvaluable(os,nindent + NINDENT,sub);

	*os << ")" << endl;
};

void BoundGoal::toxml(XmlWriter * writer) const {
    writer->startTag("bind");
    var->toxmlEvaluable(writer);
    exp->toxmlEvaluable(writer);
    writer->endTag();
};

