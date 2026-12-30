#ifndef LITERAL_HH
#define LITERAL_HH

#include "core/common/constants.hh"
#include <assert.h>
#include "core/unify/unifierTable.hh"
#include "core/common/header.hh"
#include "output/xmlwriter.hh"
#include <unordered_map>

using namespace std;

class PrimitiveTask;

class Literal: public Header
{
    public:

	/**
	  @brief Constructor.
	  @param n name of the literal.
	  @param p The polarity, positive by default.
	  */
	Literal(Engine * e, int id, int mid);

	Literal(Engine * e, int id, int mid, const KeyList * param);

	Literal(Engine * e, const Literal * other);

	virtual ~Literal(void) {};

	virtual Literal * cloneL(void) const { return NULL; };

	/**
	 * Whether the literal is defined in Python (see AxiomEvaluator).
	 */
	virtual bool isPython(void) const { return false; };

	/**
	 * Opaque handle of the compiled python code (0 if it is not a python literal).
	 */
	virtual void * pythonCode(void) const { return 0; };

	/**
	 * Type check for literals that carry their own type table (python function
	 * definitions). Plain literals have no types of their own.
	 */
	virtual bool matchesType(const Type * t) const { return false; };

	/**
	  @brief Prints the content of the object.
	  @param os An output stream.
	  */
	virtual void printL(ostream * os, int indent=0, const PrintOptions & opts = PrintOptions()) const;

	/**
	 * Returns the description of the literal in an xml document.
	 * @param os The stream to write to.
	 **/
	virtual void toxmlL(ostream * os) const{
	    XmlWriter * writer = new XmlWriter(os);
	    toxmlL(writer);
	    writer->flush();
	    delete writer;
	};

	/**
	 * Returns the description of the literal in an xml document.
	 * @param writer the object to write to.
	 **/
	virtual void toxmlL(XmlWriter * writer) const;

	virtual pkey getTermIdL(const char * name) const;



	virtual bool isFunction(void) const {return false;};

	virtual bool isLEffect(void) const {return false;};

	inline void setProducer(const PrimitiveTask * p) {producer=p;};

	/**
	 * The producing task may not be valid in the case of the fluents.
	 * In the case of the fluents the last of the tasks that modified
	 * the fluent is stored as the producer
	 */
	inline const PrimitiveTask * getProducer(void) const {return producer;};

	virtual bool getPol(void) const { return false; };

	virtual void setPol(bool t) {};

	/**
	 * Checks whether the literal is timed.
	 */

	virtual bool isTimeLine(void) const {return false;};

    protected:
	/** Primitive task that generated the effect, if the pointer is null
	 * the effect will be considered as defined in the initial state
	 */
	const PrimitiveTask * producer;
};

typedef std::unordered_multimap<int, Literal *, std::hash<int>,equal_to<int> > ISTable;
typedef ISTable::const_iterator iscit;
typedef ISTable::iterator isit;

#endif
