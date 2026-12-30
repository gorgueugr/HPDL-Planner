#ifndef TEXTTAG_HH
#define TEXTTAG_HH   

#include "core/common/constants.hh"
#include "core/common/tag.hh" 
#include "core/common/parameterContainer.hh"

class Engine;

using namespace std;

/**
 * Name of the presentation metatag: a `TextTag` whose value is the template
 * the presentation layer (output/planwriter) prints for the element, instead
 * of the generic HPDL rendering. It is model annotation data, not syntax of
 * any input language: the frontends only store whatever tags the domain
 * declares in `:metatags`.
 **/
#define PRETTYPRINT_TAG "prettyprint"

/**
 * This class implements a meta-property that contains a text string.
 * The text is already in the `$n` substitution form the presentation layer
 * expands; the HPDL `?variable` interpretation is done by the frontend
 * (input/hpdl/texttag.hh, processTextTag).
 **/
class TextTag : public Tag{
    public:
	/**
	 * Constructor.
	 * @param n the name that the meta-property will have.
	 **/
	TextTag(const char * n);

	inline void setValue(const char * s) {value =s;};

	inline const char * getValue(void) const {return value.c_str();};

    protected:
	/// The content of the meta-property
	string value;
};
#endif /* METATEXT_HH */
