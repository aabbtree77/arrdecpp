#ifndef DEFAULT_OPTIONS_H
#define DEFAULT_OPTIONS_H

#include <map>
#include <string>

#include "arrde.h"

namespace arrde {

/**
 * @brief Default option values for ARRDE.
 */
inline std::map<std::string, ConfigValue> defaultOptions() {
    return {
        {"population_size", 0},
        {"bound_strategy", std::string("reflect-random")},
    };
}

}

#endif
