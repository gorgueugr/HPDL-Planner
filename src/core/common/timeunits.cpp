#include "core/common/timeunits.hh"

// Array for doing temporal transformations.
int TU_Transform[6] = {1,60,3600,86400,31536000,60};

std::string TimeUnit2String(const TimeUnit t){
    switch(t){
    case TU_MINUTES:
        return "minutes";
    case TU_HOURS:
        return "hours";
    case TU_SECONDS:
        return "seconds";
    case TU_YEARS:
        return "years";
    case TU_MONTHS:
        return "months";
    case TU_DAYS:
        return "days";
    case TU_UNDEFINED:
        return "minutes";
    }
    return "";
};
