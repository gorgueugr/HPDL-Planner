#ifndef HPDL_INPUT_TEXTAG_HH
#define HPDL_INPUT_TEXTAG_HH

#include "core/common/constants.hh"
#include "core/common/parameterContainer.hh"

class Engine;

/**
 * Processes the metatags of interpreted text (HPDL `:metatags`): every
 * `?variable` (optionally `?%modifier variable`) and the reserved names
 * `start`/`end`/`duration` are rewritten to the `$n` (or `$%<mod>n`)
 * substitution syntax the presentation layer expands (see
 * PrimitiveTask::replaceVars / output/planwriter).
 * @param engine Session of the model being parsed.
 * @param input The string to process.
 * @param pc The object that contains a list of named parameters that we can
 * replace in the given string.
 **/
std::string processTextTag(Engine * engine, const std::string & input, const ParameterContainer * pc);

#endif
