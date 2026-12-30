#ifndef HPDL_DEBUG_COMMANDPARSER_HH
#define HPDL_DEBUG_COMMANDPARSER_HH

#include <string>

class Debugger;
class Engine;

/**
 * Port: interpreter of the debugger command lines.
 *
 * The core Debugger only knows how to inspect a plan; the syntax of the
 * commands the user types at the `debug:>` prompt belongs to the input
 * frontends. The adapter (input/hpdl/debugparser.hh) parses one line and
 * calls the Debugger methods (printState, select, ...).
 */
class DebugCommandParser {
    public:
        virtual ~DebugCommandParser(void) {}
        /** Parses one command line and applies it to the debugger. */
        virtual void parseCommand(const std::string & text, Debugger * debugger, Engine * engine) = 0;
};

#endif
