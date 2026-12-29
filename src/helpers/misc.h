#ifndef BANK_OF_HYRULE_MISC_H
#define BANK_OF_HYRULE_MISC_H
#include <string>

#include "mods/svc/config.h"

namespace Misc {
    void createConfigVar(const std::string& name, ConfigVarType type, int defaultValue, ConfigVarHandle &handle);
    std::string delineateNumeral(int64_t numeral, const std::string& separator);
}

#endif //BANK_OF_HYRULE_MISC_H