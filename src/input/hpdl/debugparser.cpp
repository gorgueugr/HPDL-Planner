#include "input/hpdl/debugparser.hh"
#include "input/hpdl/MyLexer.hh"
#include "core/engine/engine.hh"
#include "core/debug/debugger.hh"
#include "input/papi.hh"

extern int yyparse(Engine * engine, PAPI * papi);

HpdlDebugCommandParser::HpdlDebugCommandParser(void)
{
    lexer = 0;
}

HpdlDebugCommandParser::~HpdlDebugCommandParser(void)
{
    if(lexer)
        delete lexer;
    lexer = 0;
}

void HpdlDebugCommandParser::parseCommand(const std::string & text, Debugger * debugger, Engine * engine)
{
    if(!lexer)
        lexer = new MyLexer(0, 0, engine);
    flow.clear();
    flow.str(text);
    lexer->switch_streams(&flow, debugger->errStream());
    // the grammar actions work on the module lexer of the HPDL frontend
    MyLexer * saved = ::lexer;
    ::lexer = lexer;
    yyparse(engine, engine->getAPI());
    ::lexer = saved;
}
