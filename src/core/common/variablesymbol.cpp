#include "core/common/variablesymbol.hh"
#include <iostream>
#include <sstream>
#include "core/unify/unifier.hh"
#include "core/domain/domain.hh"
#include "core/common/constants.hh"

Term * VariableSymbol::clone(void) const
{
    return new VariableSymbol(engine, this);
};

void VariableSymbol::print(ostream * os, int indent, const PrintOptions & opts) const
{
    typecit b, e;
    string s(indent,' ');
    bool PRINT = true;

    //*os << s << getName() << "[" << id << "]";
    *os << s << getName();


    int siz = types.size();

    e=types.end();
    for(b=types.begin();b!=e;b++) {
	if(!opts.numberType && (strcmp("number",(*b)->getName())==0))
	    PRINT = false;
    }

    if(siz == 1){
	if(opts.definedTypes && PRINT){
	    *os << " -";
	    for_each(types.begin(), types.end(), Print2<Type>(os,1));
	}
    }
    else if(siz > 1){
	if(opts.definedTypes && PRINT){
	    *os << " - (either";
	    for_each(types.begin(), types.end(), Print2<Type>(os,1));
	    *os << ")";
	}
    }
    else
	if(opts.objectType)
	    *os << " - object";

};

void VariableSymbol::toxml(XmlWriter * writer) const{
    writer->startTag("variable")
	->addAttrib("name",getName())
	->addAttrib("id",getId());

    vector<Type *>::const_iterator i,e;
    e = types.end();
    for(i=types.begin();i!=e;i++)
	(*i)->toxml(writer);

    writer->endTag();
};

const char * VariableSymbol::getName(void) const 
{return engine->getDomain()->getMetaName(metaid);};

void VariableSymbol::setName(const char * n) 
{engine->getDomain()->setMetaName(metaid,n);};

