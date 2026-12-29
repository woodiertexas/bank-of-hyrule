#include "misc.h"

#include <string>

#include "mods/svc/config.h"

namespace Misc {
    void createConfigVar(const std::string& name, const ConfigVarType type, const int defaultValue, ConfigVarHandle &handle) {
        static ConfigVarDesc configVar = CONFIG_VAR_DESC_INIT;
        configVar.name = name.c_str();
        configVar.type = type;
        configVar.default_int = defaultValue;
        svc_config->register_var(mod_ctx, &configVar, &handle);
    }

    std::string delineateNumeral(const int64_t numeral, const std::string& separator) {
        std::string stringifiedNumeral = std::to_string(numeral);

        if (stringifiedNumeral.length() < 3) {
            return stringifiedNumeral;
        }

        for (int i = stringifiedNumeral.length() - 3; i > 0; i -= 3) {
            stringifiedNumeral.insert(i, separator);
        }

        return stringifiedNumeral;
    }
}
