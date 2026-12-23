#ifndef AG_REMAP_ZZMI_LIST_TPP
#define AG_REMAP_ZZMI_LIST_TPP

#include <stdexcept>

#include "AGRemapCore/model/strategies/iniParsers/IniParseData.h"


namespace AGRemapCore {
    template <typename T>
    const T& ZZMIList::found(const BaseIniParser<>* parser, const std::string& name) {
        const T* value = parser == nullptr ? nullptr : parser->parseData().variables().find<T>(name);
        if (value == nullptr) {
            throw std::logic_error("ZZMIList: the parser filed no '" + name + "' of the type the fixer reads");
        }
        return *value;
    }
}

#endif
