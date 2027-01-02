#ifndef HPDL_CORE_COMMON_PRINTOPTIONS_HH
#define HPDL_CORE_COMMON_PRINTOPTIONS_HH

/**
 * Print options of the model's text serialization.
 *
 * They used to be process-wide globals (PRINT_NUMBERTYPE, PRINT_OBJECTTYPE,
 * PRINT_DEFINEDTYPES, PRINTING_FUNCTIONS, PRINTING_CONSTANTSLIST,
 * PRINT_CONSTANTTYPE) saved and restored by hand around the calls that
 * needed them. They are now a value passed by parameter along the print
 * calls (defaults = the historical "plain" rendering). The names below map
 * one to one to the old globals:
 *  - numberType    PRINT_NUMBERTYPE     (print numbers as "n - number")
 *  - objectType    PRINT_OBJECTTYPE     (print untyped variables as "- object")
 *  - definedTypes  PRINT_DEFINEDTYPES   (print the declared types of a symbol)
 *  - functions     PRINTING_FUNCTIONS   (never enabled: literal effects print
 *                                        as written)
 *  - constantsList PRINTING_CONSTANTSLIST (never enabled)
 *  - constantType  PRINT_CONSTANTTYPE   (never enabled)
 */
struct PrintOptions {
    bool numberType;
    bool objectType;
    bool definedTypes;
    bool functions;
    bool constantsList;
    bool constantType;

    PrintOptions(void)
        : numberType(false), objectType(false), definedTypes(false),
          functions(false), constantsList(false), constantType(false) {}
};

#endif
