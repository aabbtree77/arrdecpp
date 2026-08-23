#ifndef DEFAULT_OPTIONS_H
#define DEFAULT_OPTIONS_H

#include <map>
#include <stdexcept>
#include <string>
#include "minimizer_base.h"

namespace minion { 

/**
 * @class DefaultSettings
 * @brief Default option presets for Minion optimizers.
 */
class DefaultSettings{
    public :
        std::map<std::string, ConfigValue>  default_settings_ARRDE  = {
            {"population_size", 0},
            {"bound_strategy" , std::string("reflect-random")} ,
        };

        std::map<std::string, ConfigValue> getDefaultSettings(std::string algo){
            if (algo != "ARRDE") {
                throw std::runtime_error("Unknown algorithm name: " + algo);
            }
            return default_settings_ARRDE;
        }    
};


};


#endif
