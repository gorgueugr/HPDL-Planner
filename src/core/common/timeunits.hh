#ifndef HPDL_CORE_COMMON_TIMEUNITS_HH
#define HPDL_CORE_COMMON_TIMEUNITS_HH

#include <string>

/**
 * Time units of the model (temporal configuration of a Domain/Problem).
 * They lived in the parser facade (input/papi.hh) and are model data:
 * the planner scales plans with them.
 */
enum TimeUnit {TU_SECONDS=0, TU_MINUTES, TU_HOURS, TU_DAYS, TU_MONTHS, TU_YEARS, TU_UNDEFINED};

/** Seconds per time unit (indexed by TimeUnit). */
extern int TU_Transform[6];

/**
 * Converts a time unit into a string.
 **/
std::string TimeUnit2String(const TimeUnit t);

#endif
