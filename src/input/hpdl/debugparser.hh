#ifndef HPDL_INPUT_HPdl_DEBUGPARSER_HH
#define HPDL_INPUT_HPdl_DEBUGPARSER_HH

#include "core/debug/commandparser.hh"
#include <sstream>
#include <string>

class MyLexer;
class Engine;
class Debugger;

/**
 * HPDL adapter of the DebugCommandParser port: the debugger commands are
 * parsed with the same bison/flex grammar as the HPDL language (the
 * `debug_sentence` rules and the `:debug:` prefix).
 */
class HpdlDebugCommandParser: public DebugCommandParser {
    public:
        HpdlDebugCommandParser(void);
        virtual ~HpdlDebugCommandParser(void);

        virtual void parseCommand(const std::string & text, Debugger * debugger, Engine * engine);

    private:
        MyLexer * lexer;
        std::istringstream flow;
};

#endif
