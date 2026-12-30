/**
 * Text serialization of the task model (presentation adapter).
 *
 * The model's print()/printHead()/prettyPrint() hooks are declared in the
 * core (they are part of the Expression/Task interface, used by the planner
 * diagnostics, the debugger and the `-t` tree), but their bodies render the
 * model in HPDL notation, which is a presentation/format concern: they are
 * implemented here, outside the hexagon, so src/core holds no syntax of any
 * input language. The same for the plan text format (`-o`/stdout), which
 * TextPlanWriter reaches through Plan::printPlan().
 *
 * The `prettyprint` metatag (a TextTag whose value is the template the
 * presentation prints for the task) is a presentation convention looked up
 * here, see PRETTYPRINT_TAG.
 */
#include "core/common/constants.hh"
#include "core/common/timeunits.hh"
#include "core/htn/primitivetask.hh"
#include "core/htn/compoundtask.hh"
#include "core/htn/method.hh"
#include "core/htn/taskheader.hh"
#include "core/htn/tasknetwork.hh"
#include "core/domain/domain.hh"
#include "core/domain/problem.hh"
#include "core/planner/plan.hh"
#include "core/lang/textTag.hh"
#include "core/constraints/tcnm.hh"

#ifdef USE_AC3
#include "core/constraints/tcnm-ac3.hh"
#endif

using namespace std;

// Variable to control the printing (defined in core/domain/domain.cpp)
extern bool PRINT_NUMBERTYPE;
extern bool PRINT_OBJECTTYPE;
extern bool PRINT_DEFINEDTYPES;

/**
 * Name of the presentation metatag: a `TextTag` whose value is the template
 * the presentation prints for the element instead of the generic rendering.
 * The frontends only store whatever tags the domain declares in `:metatags`.
 */
#define PRETTYPRINT_TAG "prettyprint"

// -----------------------------------------------------------------------------
// TaskHeader
// -----------------------------------------------------------------------------

bool TaskHeader::isInlineTask() const
{
    if (!engine || !engine->getDomain())
        return false;
    Domain * d = engine->getDomain();
    TaskTableRange r = d->getTaskRange(id);
    for (tasktablecit i = r.first; i != r.second; ++i) {
        const PrimitiveTask * pt = dynamic_cast<const PrimitiveTask *>((*i).second);
        if (pt && pt->isInline())
            return true;
    }
    return false;
}

void TaskHeader::print(ostream * os,int indent) const
{
	string s(indent,' ');

	if (isInlineTask()) {
		// an empty method network is filled with the inline filler action
		// (`noop-empty` in the HDDL frontend): write it as the HPDL frontend
		// writes an empty `:inline` task, so the tree does not show an action
		// that is not in the plan
		*os << s << "(:inline ())" << endl;
		return;
	}

	*os << s << "(" << getName();
	for_each(parameters.begin(),parameters.end(), PrintKey(os, engine));
	* os << ")" << endl;
};

void TaskHeader::printHead(ostream * os) const {
    if (isInlineTask()) {
        // the line an inline primitive prints (PrimitiveTask::printHead)
        *os << ":action (:inline)" << endl;
        return;
    }
    *os << ":unexpanded ";
    print(os);
}

// -----------------------------------------------------------------------------
// PrimitiveTask
// -----------------------------------------------------------------------------

void PrimitiveTask::print(ostream * os, int indent) const {
    bool PRINT_NUMBERTYPE2, PRINT_OBJECTTYPE2, PRINT_DEFINEDTYPES2;
    string s(indent,' ');

    if(getInline()){
        // I have changed the commented-out code because it gives errors when writing the domain using !inline
        // where inline should be written
        if(isInline())
            *os << s << "(:inline";
        if(precondition){
            *os << endl;
            Print<Goal>(os,indent+NINDENT)(precondition);
        }
        else
            *os << " ()";

        if(effect){
            *os << endl;
            Print<Effect>(os,indent+NINDENT)(effect);
            *os << s << ") " << endl;
        }
        else{
            if(precondition)
                *os << s << "())" << endl;
            else
                *os << " ())" << endl;
        }
    }
    else {
        //Save the old values
        PRINT_NUMBERTYPE2 = PRINT_NUMBERTYPE;
        PRINT_OBJECTTYPE2 = PRINT_OBJECTTYPE;
        PRINT_DEFINEDTYPES2 = PRINT_DEFINEDTYPES;

        //Set the new values
        PRINT_NUMBERTYPE = true;
        PRINT_OBJECTTYPE = true;
        PRINT_DEFINEDTYPES = true;

        if(isDurative())
            *os << s << "(:durative-action " << getName();
        else
            *os << s << "(:action " << getName();
        *os <<  endl << s << " :parameters (";
        for_each(parameters.begin(),parameters.end(), PrintKey(os, engine));
        *os << ")";
        //Restore the previous values
        PRINT_OBJECTTYPE = PRINT_OBJECTTYPE2;
        PRINT_DEFINEDTYPES = PRINT_DEFINEDTYPES2;
        PRINT_NUMBERTYPE = PRINT_NUMBERTYPE2;

        if(isDurative()){
            *os << endl << s <<  " :duration";
            for_each(tconstraints->begin(),tconstraints->end(),PrintCT(os,1));
        }

        //Save the old values
        PRINT_NUMBERTYPE2 = PRINT_NUMBERTYPE;
        PRINT_OBJECTTYPE2 = PRINT_OBJECTTYPE;
        PRINT_DEFINEDTYPES2 = PRINT_DEFINEDTYPES;

        //Set the new values
        PRINT_NUMBERTYPE = false;
        PRINT_OBJECTTYPE = false;
        PRINT_DEFINEDTYPES = false;

        if(isDurative())
            *os << endl << s << " :condition";
        else
            *os << endl << s << " :precondition";
        if(precondition){
            *os << endl;
            Print<Goal>(os,indent+NINDENT)(precondition);
        }
        else
            *os << " ()" << endl;

        *os << s << " :effect";
        if(effect){
            *os << endl;
            Print<Effect>(os,indent+NINDENT)(effect);
            *os << s << ")" << endl;
        }
        else{
            if(precondition)
                *os << s <<  "())" << endl;
            else
                *os << " ())" << endl;
        }

        //Restore the previous values
        PRINT_OBJECTTYPE = PRINT_OBJECTTYPE2;
        PRINT_DEFINEDTYPES = PRINT_DEFINEDTYPES2;
        PRINT_NUMBERTYPE = PRINT_NUMBERTYPE2;
    }
}

void PrimitiveTask::printHead(ostream * os) const
{
    if (isInline()) {
        // an inline primitive has no name in the plan: it is printed as the
        // `:inline` pseudo-action of the HPDL frontend, whatever the frontend
        // called it (`noop-empty` in HDDL)
        *os << ":action (:inline)" << endl;
        return;
    }
    *os << ":action (" << getName();
    for_each(parameters.begin(),parameters.end(), PrintKey(os, engine));
    *os << ")" << endl;
};

void PrimitiveTask::prettyPrint(ostream * os, pair<unsigned int,unsigned int> tpoints,  const vector<pair<int,int> > * sched) const
{
    int start = (*sched)[tpoints.first].first;
    int end = (*sched)[tpoints.second].first;
    char cad[32];

    // get the string to process
    const Tag * t = engine->getDomain()->metainfo[getMetaId()]->getTag(PRETTYPRINT_TAG);
    if(t == 0){
        *os << ":action (" << getName();
        for_each(parameters.begin(),parameters.end(), PrintKey(os, engine));
        *os << ")";
        if (start >= 0){
            snprintf(cad,31,"%d",start);
            *os << " start: " << cad;
            snprintf(cad,31,"%d",end);
            *os << " end: " << cad;
        }
        return;
    }

    string s = ((TextTag *)t)->getValue();

    *os << replaceVars2(s,&tpoints,sched);
};

void PrimitiveTask::prettyPrintNoDur(ostream * os) const {
    // get the string to process
    const Tag * t = engine->getDomain()->metainfo[getMetaId()]->getTag(PRETTYPRINT_TAG);
    if(t == 0){
        *os << ":action (" << getName();
        for_each(parameters.begin(),parameters.end(), PrintKey(os, engine));
        *os << ")";
        return;
    }

    string s = ((TextTag *)t)->getValue();

    *os << replaceVars(s,0,0);
};

const char * PrimitiveTask::replaceVars(string s, const pair<unsigned int,unsigned int> * tpoints, const vector<pair<time_t,time_t> > * sched) const{
    static string output;
    char cad[128];
    char modificador = 'n';
    bool has_modificador = false;

    time_t plan_start;
    if(!engine->getCurrentPlan()->getProblem()->FLAG_TIME_START)
        time(&plan_start);
    else
        plan_start = engine->getCurrentPlan()->getProblem()->FLAG_TIME_START;


    output = "";
    string var="";
    string::iterator b, e = s.end();
    bool invar=false;
    int v = 0;
    for(b=s.begin();b!=e;b++){
        if(invar) {
            if(isdigit(*b)){
                var.push_back(*b);
            }
            else {
                // substitute by the argument
                v = atoi(var.c_str());
                if(v == (int) parameters.size()+1 && tpoints){
                    time_t start = (*sched)[tpoints->first].first;
                    if (start >= 0){
                        if(has_modificador && modificador == 'i'){
                            snprintf(cad,31,"%d",(int)rint(start/(1.0*TU_Transform[engine->getCurrentPlan()->getProblem()->FLAG_TIME_UNIT])));
                        }
                        else
                            strftime(cad,127,engine->getCurrentPlan()->getProblem()->TFORMAT.c_str(),localtime(&start));
                        output = output + cad;
                    }
                }
                else if(v == (int) parameters.size() + 2 && tpoints){
                    time_t end = (*sched)[tpoints->second].first;
                    if (end >= 0){
                        if(has_modificador && modificador == 'i'){
                            snprintf(cad,31,"%d",(int)rint(end/(1.0*TU_Transform[engine->getCurrentPlan()->getProblem()->FLAG_TIME_UNIT])));
                        }
                        else
                            strftime(cad,127,engine->getCurrentPlan()->getProblem()->TFORMAT.c_str(),localtime(&end));
                        output = output + cad;
                    }
                }
                else if(v == (int) parameters.size() + 3 && tpoints){
                    time_t start = (*sched)[tpoints->first].first;
                    time_t end = (*sched)[tpoints->second].first;
                    if (start >= 0 && end >= 0){
                        snprintf(cad,31,"%f",(difftime(end,start)/(1.0*TU_Transform[engine->getCurrentPlan()->getProblem()->FLAG_TIME_UNIT])));
                        output = output + cad;
                    }
                }
                else if(v <= 0 || v > (int) parameters.size())
                    output = output + "$" + var;
                else {
                    if(parameters[v-1].first == -1){
                        if(has_modificador && modificador == 'd'){
                            time_t mtime = plan_start + (int) (parameters[v-1].second*TU_Transform[engine->getCurrentPlan()->getProblem()->FLAG_TIME_UNIT]);
                            strftime(cad,127,engine->getCurrentPlan()->getProblem()->TFORMAT.c_str(),localtime(&mtime));
                        }
                        else
                            snprintf(cad,31,"%f",parameters[v-1].second);
                        output = output + cad;
                    }
                    else{
                        output = output + engine->getTermTable()->getTerm(parameters[v - 1].first)->getName();
                    }
                }
                output.push_back(*b);
                invar = false;
            }
        }
        else if (*b == '$') {
            invar = true;
            var = "";
            has_modificador = false;
            if((b+1) != e && isalpha(*(b+1))){
                has_modificador = true;
                b++;
                modificador = *(b);
            }
        }
        else {
            output.push_back(*b);
        }
    }
    // avoid the problem of ending exactly with a variable.
    if(invar) {
        // substitute by the argument
        v = atoi(var.c_str());
        if(v == (int) parameters.size()+1 && tpoints){
            time_t start = (*sched)[tpoints->first].first;
            if (start >= 0){
                strftime(cad,127,engine->getCurrentPlan()->getProblem()->TFORMAT.c_str(),localtime(&start));
                output = output + cad;
            }
        }
        else if(v == (int) parameters.size() + 2 && tpoints){
            time_t end = (*sched)[tpoints->second].first;
            if (end >= 0){
                strftime(cad,127,engine->getCurrentPlan()->getProblem()->TFORMAT.c_str(),localtime(&end));
                output = output + cad;
            }
        }
        else if(v == (int) parameters.size() + 3 && tpoints){
            time_t start = (*sched)[tpoints->first].first;
            time_t end = (*sched)[tpoints->second].first;
            if (start >= 0 && end >= 0){
                snprintf(cad,31,"%f",difftime(end,start));
                output = output + cad;
            }
        }
        else if(v <= 0 || v > (int) parameters.size())
            output = output + "$" + var;
        else {
            if(parameters[v-1].first == -1){
                snprintf(cad,31,"%f",parameters[v-1].second);
                output = output + cad;
            }
            else{
                output = output + engine->getTermTable()->getTerm(parameters[v - 1].first)->getName();
            }
        }
    }

    // substitution of the variables
    Unifier * u = getUnifier();
    if (u){

        // substitutions must be carried in two strings simultaneously
        // to control that the planner is not case-sensitive
        string upper_output;
        unsigned int len;
        unsigned int index;
        const char * sname;
        const char * varname;
        char upper_var[124] = "";
        char buffer[128] = "";
        char dbuffer[128] = "";
        char var_buffer[128] = "";

        string::iterator si, send = output.end();
        for (si = output.begin(); si!=send; si++)
            upper_output.push_back(toupper(*si));


        subsit upos, uend = u->end();
        for(upos=u->begin();upos!=uend;upos++){
            if(upos->second.first == -1){

                time_t mtime = plan_start + (int) (upos->second.second*TU_Transform[engine->getCurrentPlan()->getProblem()->FLAG_TIME_UNIT]);
                strftime(dbuffer,127,engine->getCurrentPlan()->getProblem()->TFORMAT.c_str(),localtime(&mtime));
                snprintf(buffer,31,"%f",upos->second.second);

                // capture the name of the variable
                varname = engine->getTermTable()->getTerm(upos->first)->getName();

                snprintf(upper_var,123,"%s",varname);
                len = strlen(upper_var);
                for(unsigned int i=0; i<len; i++) {
                    upper_var[i] = toupper(upper_var[i]);
                }

                strncpy(var_buffer,upper_var,123);

                index = 0;
                len = strlen(var_buffer);
                index = upper_output.find(var_buffer,index);
                while (index < output.size()){
                    output.replace(index,len,buffer);
                    upper_output.replace(index,len,buffer);
                    index = upper_output.find(var_buffer,index);
                }

                snprintf(var_buffer,127,"$%%I%s",upper_var);
                index = 0;
                len = len + 2;
                index = upper_output.find(var_buffer,index);
                while (index < output.size()){
                    output.replace(index,len,buffer);
                    upper_output.replace(index,len,buffer);
                    index = upper_output.find(var_buffer,index);
                }

                var_buffer[2] = 'D';
                index = 0;
                index = upper_output.find(var_buffer,index);
                while (index < output.size()){
                    output.replace(index,len,dbuffer);
                    upper_output.replace(index,len,dbuffer);
                    index = upper_output.find(var_buffer,index);
                }
            }
            else{
                varname = engine->getTermTable()->getTerm(upos->first)->getName();
                // capture the name of the variable
                sname = engine->getTermTable()->getTerm(upos->second.first)->getName();

                snprintf(var_buffer,127,"%s",varname);
                len = strlen(var_buffer);
                for(unsigned int i=0; i<len; i++)
                    var_buffer[i] = toupper(var_buffer[i]);
                index = 0;
                index = upper_output.find(var_buffer,index);
                while (index < output.size()){
                    output.replace(index,len,sname);
                    upper_output.replace(index,len,sname);
                    index = upper_output.find(var_buffer,index);
                }
            }
        }
    }
    return output.c_str();
}

const char * PrimitiveTask::replaceVars2(string s, const pair<unsigned int,unsigned int> * tpoints, const vector<pair<int,int> > * sched) const{
    int start = (*sched)[tpoints->first].first;
    int end = (*sched)[tpoints->second].first;
    char cad[32];

    string var="";
    static string output;
    string::iterator b, e = s.end();
    bool invar=false;
    int v = 0;

    output ="";
    for(b=s.begin();b!=e;b++){
        if(invar) {
            if(isdigit(*b)){
                var.push_back(*b);
            }
            else {
                // substitute by the argument
                v = atoi(var.c_str());
                if(v == (int)parameters.size()+1){
                    if (start >= 0){
                        snprintf(cad,31,"%d",start);
                        output = output + cad;
                    }
                }
                else if(v == (int)parameters.size() + 2){
                    if (end >= 0){
                        snprintf(cad,31,"%d",end);
                        output = output + cad;
                    }
                }
                else if(v == (int)parameters.size() + 3){
                    int dur = end - start;
                    if (dur >= 0){
                        snprintf(cad,31,"%d",(int)rint(dur/(1.0*TU_Transform[engine->getCurrentPlan()->getProblem()->FLAG_TIME_UNIT])));
                        output = output + cad;
                    }
                }
                else if(v <= 0 || v > (int) parameters.size())
                    output = output + "$" + var;
                else {
                    if(parameters[v-1].first == -1){
                        snprintf(cad,31,"%f",parameters[v-1].second);
                        output = output + cad;
                    }
                    else{
                        output = output + engine->getTermTable()->getTerm(parameters[v - 1].first)->getName();
                    }
                }
                output.push_back(*b);
                invar = false;
            }
        }
        else if (*b == '$') {
            invar = true;
            var = "";
        }
        else {
            output.push_back(*b);
        }
    }
    // avoid the problem of ending exactly with a variable.
    if(invar) {
        // substitute by the argument
        v = atoi(var.c_str());
        if(v == (int)parameters.size()+1){
            if (start >= 0){
                snprintf(cad,31,"%d",start);
                output = output + cad;
            }
        }
        else if(v == (int)parameters.size() + 2){
            if (end >= 0){
                snprintf(cad,31,"%d",end);
                output = output + cad;
            }
        }
        else if(v == (int)parameters.size() + 3){
            int dur = end - start;
            if (dur >= 0){
                snprintf(cad,31,"%d",(int)rint(dur/(1.0*TU_Transform[engine->getCurrentPlan()->getProblem()->FLAG_TIME_UNIT])));
                output = output + cad;
            }
        }
        else if(v <= 0 || v > (int) parameters.size())
            output = output + "$" + var;
        else {
            if(parameters[v-1].first == -1){
                snprintf(cad,31,"%f",parameters[v-1].second);
                output = output + cad;
            }
            else{
                output = output + engine->getTermTable()->getTerm(parameters[v - 1].first)->getName();
            }
        }
    }
    return output.c_str();
}

void PrimitiveTask::prettyPrint(ostream * os, pair<unsigned int,unsigned int> tpoints, const vector<pair<time_t,time_t> > * sched ) const
{
    time_t start = (*sched)[tpoints.first].first;
    time_t end = (*sched)[tpoints.second].first;

    // get the string to process
    const Tag * t = engine->getDomain()->metainfo[getMetaId()]->getTag(PRETTYPRINT_TAG);
    char cad[128];
    if(t == 0){
        *os << ":action (" << getName();
        for_each(parameters.begin(),parameters.end(), PrintKey(os, engine));
        *os << ")";
        if (start >= 0){
            strftime(cad,127,engine->getCurrentPlan()->getProblem()->TFORMAT.c_str(),localtime(&start));
            *os << " start: " << cad;
            strftime(cad,127,engine->getCurrentPlan()->getProblem()->TFORMAT.c_str(),localtime(&end));
            *os << " end: " << cad;
        }
        return;
    }

    string s = ((TextTag *)t)->getValue();
    *os << replaceVars(s,&tpoints,sched);
};

// -----------------------------------------------------------------------------
// CompoundTask
// -----------------------------------------------------------------------------

void CompoundTask::print(ostream * os, int indent) const
{
	bool PRINT_NUMBERTYPE2, PRINT_OBJECTTYPE2, PRINT_DEFINEDTYPES2;
	string s(indent,' ');

	*os << s << "(:task " << getName() << endl;
	
	
	//Save the old values
	PRINT_NUMBERTYPE2 = PRINT_NUMBERTYPE;
	PRINT_OBJECTTYPE2 = PRINT_OBJECTTYPE;
	PRINT_DEFINEDTYPES2 = PRINT_DEFINEDTYPES;
	
	//Set the new values
	PRINT_NUMBERTYPE = true;
	PRINT_OBJECTTYPE = true;
	PRINT_DEFINEDTYPES = true;
	
	*os << s << "   :parameters (";
	for_each(parameters.begin(),parameters.end(), PrintKey(os, engine));
	*os << ")" << endl;

	//Restore the previous values
	PRINT_OBJECTTYPE = PRINT_OBJECTTYPE2;
	PRINT_DEFINEDTYPES = PRINT_DEFINEDTYPES2;
	PRINT_NUMBERTYPE = PRINT_NUMBERTYPE2;
	

	
	if(isFirst())
		*os << "(!" << endl;
	for_each(methods.begin(),methods.end(),Print<Method>(os,indent + NINDENT));
	*os << s << ")" << endl;
	if(isFirst())
		*os << ")" << endl;

}

void CompoundTask::printHead(ostream * os) const
{
    *os << ":task (" << getName();
    for_each(parameters.begin(),parameters.end(), PrintKey(os, engine));
    * os << ")" << endl;
}

void CompoundTask::prettyPrint(ostream * os) const
{
    // get the string to process
    const Tag * t = engine->getDomain()->metainfo[getMetaId()]->getTag(PRETTYPRINT_TAG); 
    if(t == 0){
	printHead(os);
	return;
    }

    string s = ((TextTag *)t)->getValue();

    string var="";
    string output="";
    string::iterator b, e = s.end();
    bool invar=false;
    int v = 0;
    for(b=s.begin();b!=e;b++){
	if(invar) {
	    if(isdigit(*b)){
		var.push_back(*b);
	    }
	    else {
		// substitute with the argument
		v = atoi(var.c_str());
		if(v <= 0 || v > (int) parameters.size())
		    output = output + "$" + var;
		else {
		    output = output + engine->getTermTable()->getTerm(parameters[v - 1])->getName();
		}
		output.push_back(*b);
		invar = false;
	    }
	}
	else if (*b == '$') {
	    invar = true;
	    var = "";
	}
	else {
	    output.push_back(*b);
	}
    }
    // avoid the problem of ending right on a variable.
    if(invar) {
	// substitute with the argument
	v = atoi(var.c_str());
	if(v <= 0 || v > (int) parameters.size())
	    output = output + "$" + var;
	else {
	    output = output + engine->getTermTable()->getTerm(parameters[v - 1])->getName();
	}
    }
    *os << output << endl;
};

// -----------------------------------------------------------------------------
// Method
// -----------------------------------------------------------------------------

void Method::print(ostream * os, int indent) const
{
	bool PRINT_NUMBERTYPE2, PRINT_OBJECTTYPE2, PRINT_DEFINEDTYPES2;
    string s(indent,' ');

    *os << s << "(" <<  ":method " << getName() << endl;
	
	
	//Save the old values
	PRINT_NUMBERTYPE2 = PRINT_NUMBERTYPE;
	PRINT_OBJECTTYPE2 = PRINT_OBJECTTYPE;
	PRINT_DEFINEDTYPES2 = PRINT_DEFINEDTYPES;	
	
	//Set the new values
	PRINT_NUMBERTYPE = true;
	PRINT_OBJECTTYPE = true;
	PRINT_DEFINEDTYPES = true;	
		
	*os << s << ":precondition" << endl;
    if(precondition)
		Print<Goal>(os,indent+6)(precondition);
	else
    	*os << s << "( )" << endl;
	
	//Restore the previous values
	PRINT_NUMBERTYPE = PRINT_NUMBERTYPE2;
	PRINT_OBJECTTYPE = PRINT_OBJECTTYPE2;
	PRINT_DEFINEDTYPES = PRINT_DEFINEDTYPES2;	
	

    if(tasknetwork)
	tasknetwork->print(os,indent);
	    
	*os << s << ")";
}

// -----------------------------------------------------------------------------
// TaskNetwork
// -----------------------------------------------------------------------------

void TaskNetwork::print(ostream * out, int nindent) {

    int i;
    bool PRINT_NUMBERTYPE2, PRINT_OBJECTTYPE2, PRINT_DEFINEDTYPES2;


    //We initialise the global variables needed for the printing
    writed = new bool[succ.size()];
    for (i = 0; i < (int) succ.size(); i++)
        writed[i] = false;

    rightKey = new bool[succ.size() + 1];
    for (i = 0; i < (int) succ.size() + 1; i++)
        rightKey[i] = false;

    leftKey = new bool[succ.size() + 1];
    for (i = 0; i < (int) succ.size() + 1; i++)
        leftKey[i] = false;

    string stabs(nindent, ' ');

    //Save the old values
    PRINT_NUMBERTYPE2 = PRINT_NUMBERTYPE;
    PRINT_OBJECTTYPE2 = PRINT_OBJECTTYPE;
    PRINT_DEFINEDTYPES2 = PRINT_DEFINEDTYPES;

    //Set the new values
    PRINT_NUMBERTYPE = false;

    *out << stabs << ":tasks (" << endl;
    print(out, 0, nindent + NINDENT);
    *out << stabs << ")" << endl;

    //Restore the previous values
    PRINT_NUMBERTYPE = PRINT_NUMBERTYPE2;
    PRINT_OBJECTTYPE = PRINT_OBJECTTYPE2;
    PRINT_DEFINEDTYPES = PRINT_DEFINEDTYPES2;

    delete writed;
}

void TaskNetwork::printDebug(ostream * out) const {

    vector<int> identity(tasklist.size());
    for (size_t j = 0; j < identity.size(); j++)
        identity[j] = (int) j;
    printDebug(out, identity);
}

void TaskNetwork::printDebug(ostream * out, const vector<int> & printedIds) const {

    *out << "Lista de tareas: " << endl;
    int n = (int) printedIds.size();
    vector<int> inverse(n);
    for (int j = 0; j < n; j++) {
        if (printedIds[j] >= 0 && printedIds[j] < n)
            inverse[printedIds[j]] = j;
    }
    for (int j = 0; j != n; j++) {
        int t = inverse[j];
        *out << "[" << j << "] ";
        if (invalid[t])
            *out << "<i> ";
        tasklist[t]->printHead(out);
    }

}

void TaskNetwork::printArc(ostream *out, int origin, int destiny, int nindent) {

    int i;
    vector<int> convergence_nodes;
    string stabs(nindent, ' ');

    // ///// RIGHT PARENTHESES (To close parallel branches)///////
    if (pred[destiny]->size() > 1)
        *out << ")";

    // //////////////////////// RIGHT BRACKET //////////////////////////////////////
    //If the destination task has more than one father  we close the parallel branch
    // with a parenthesis
    if (pred[destiny]->size() > 1) {
        //If all the fathers have already been written we close the parallel
        //branches with a bracket
        if (allFathersPrinted(destiny)) {
            *out << endl << stabs << "]" << endl << stabs;
            rightKey[destiny] = true;
        }
    }

    // ///// LEFT PARENTHESES (To open parallel branches)///////
    int numParalel = 0;
    int numOpenedParalel = 0;
    if (succ[origin]->size() > 1) {
        // We look for the convergence nodes
        convergence_nodes = getConvergenceNodes(destiny, succ.size());
        for (i = 0; i < (int) convergence_nodes.size(); i++) {
            //If it is the first child of the parallel branch a bracket is printed
            numParalel++;
            if (!leftKey[convergence_nodes[i]]) {
                numOpenedParalel++;
            }
        }
    }
    if (numOpenedParalel < numParalel)
        *out << endl << stabs << "(";

    // ///////////////////// LEFT BRACKET ///////////////////////////////////////
    //If the task contains convergent successors we open the parenthesis
    //for all those convergent successors for which a bracket has not
    //been opened.
    if (succ[origin]->size() > 1) {
        // We look for the convergence nodes
        for (i = 0; i < (int) convergence_nodes.size(); i++) {
            //If it is the first child of the parallel branch a bracket is printed
            if (!leftKey[convergence_nodes[i]]) {
                *out << endl << stabs << "[ (";
                leftKey[convergence_nodes[i]] = true;
            }
        }
    }

}

void TaskNetwork::print(ostream * out, int tid, int nindent) {

    intvit e, i;

    const vector<TCTR> * v;

    if (tid < (int) succ.size()) { // If we have not reached the end

        //We print the node if all its fathers have been printed or if it is the root node
        if ((!writed[tid] && allFathersPrinted(tid)) || tid == 0) {
            v = getTConstraints(tid - 1);
            if (!v->empty())
                *out << "(";
            if (!v->empty())
                for_each(v->begin(), v->end(), PrintCT(out, 1));

            //Base case: we print the task
            if (tid > 0) {
                if (inmediate[tid - 1])
                    *out << "!";
                if (backtracking[tid - 1])
                    *out << "(bt) " << endl;
            }
            if (tid != 0) {
                tasklist[tid - 1]->print(out, nindent); // We subtract one since the node 0 we receive is a fictitious root
            }
            if (!v->empty())
                *out << ")";

            writed[tid] = true; // We mark the node we have just printed as printed


            //We print the arcs and the children
            e = succ[tid]->end();
            for (i = succ[tid]->begin(); i != e; i++) {
                printArc(out, tid, *i, nindent);
                if ((*i) != 0) {
                    //We print the arc going from the father to the child (from 'tid' to 'i')
                    //We print the child 'i'
                    print(out, *i, nindent);
                }
            }

        }
    }

}

void TaskNetwork::printAgenda(ostream * out, int nindent, const vector<pair<
        int, bool> > * agenda) const {
    string stabs(nindent, ' ');
    vector<pair<int, bool> >::const_iterator i, e;
    bool printed;

    *out << "Succesors:" << endl;
    printTable(out, &(succ));

    *out << "Task list: " << endl;
    for (int j = 0; j != (int) tasklist.size(); j++) {
        *out << "[" << j+1 << "] ";
        printed = false;
        if (invalid[j]) {
            *out << "(closed)     ";
            printed = true;
        } else {
            e = agenda->end();
            for (i = agenda->begin(); i != e && !printed; i++) {
                if ((*i).first == j) {
                    printed = true;
                    *out << "(agenda)";
                    if ((*i).second)
                        *out << "(bt) ";
                    else
                        *out << "     ";
                }
            }
        }

        if (!printed) {
            *out << "(pending)    ";
        }

        tasklist[j]->printHead(out);
    }

}

void TaskNetwork::printTable(ostream * out, const vector<vector<int> *> * v) {
    int c = 0;
    for (intvvcit i = v->begin(); i != v->end(); i++, c++) {
        *out << "[" << c << "] ";
        for (intvcit j = (*i)->begin(); j != (*i)->end(); j++) {
            *out << (*j) << " ";
        }
        *out << endl;
    }
}

// -----------------------------------------------------------------------------
// Plan text (-o / stdout)
// -----------------------------------------------------------------------------

template<class T, class TN>
struct SPrintPlan {
    SPrintPlan(ostream * os, const TN * tn, vector<pair<int, int> > * sched,
            vector<pair<time_t, time_t> > * schedt) {
        this->os = os;
        this->tn = tn;
        this->sched = sched;
        this->schedt = schedt;
    }
    ;

    void operator()(long t) const {
        const T * e = tn->getTask(t);
        if (e->isPrimitiveTask() && !((PrimitiveTask *) e)->getInline()) {
            if (sched) {
                pair<unsigned int, unsigned int> tpoints =
                    ((PrimitiveTask *) e)->getTPoints();
                ((PrimitiveTask *) e)->prettyPrint(os, tpoints, sched);
            } else if (schedt) {
                pair<unsigned int, unsigned int> tpoints =
                    ((PrimitiveTask *) e)->getTPoints();
                ((PrimitiveTask *) e)->prettyPrint(os, tpoints, schedt);
            } else
                ((PrimitiveTask *) e)->prettyPrintNoDur(os);
            *os << endl;
        }
    }
    ;

    ostream * os;
    const TN * tn;
    vector<pair<int, int> > * sched;
    vector<pair<time_t, time_t> > * schedt;
};

void Plan::printPlan(ostream * os) {
    if (hasPlan()) {
        if (domain->isTimed()) {
            if (!problem->FLAG_TIME_START || problem->FLAG_TIME_UNIT
                    == TU_UNDEFINED) {
                vector<pair<int, int> > v;
#ifdef __tcnm3
                stp->ResetSchedule();
#endif
                stp->Schedule(v);
                for_each(plan.begin(), plan.end(),
                        SPrintPlan<Task, TaskNetwork> (os, tasknetwork, &v, 0));
            } else {
                if (!schedule)
                    calculateSchedule();
                for_each(plan.begin(), plan.end(),
                        SPrintPlan<Task, TaskNetwork> (os, tasknetwork, 0,
                            schedule));
            }
        } else {
            for_each(plan.begin(), plan.end(), SPrintPlan<Task, TaskNetwork> (
                        os, tasknetwork, 0, 0));
        }
    }
}
