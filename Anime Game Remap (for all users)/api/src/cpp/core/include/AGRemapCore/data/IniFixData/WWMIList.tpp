#ifndef AG_REMAP_WWMI_LIST_TPP
#define AG_REMAP_WWMI_LIST_TPP

#include <stdexcept>

#include "AGRemapCore/data/IniFixData/TemplateFixer.h"
#include "AGRemapCore/data/IniParseData/TemplateParser.h"


namespace AGRemapCore {
    template <typename T>
    const T& WWMIList::FixerRun::found(const std::string& name) const {
        const T* value = parser == nullptr ? nullptr : parser->parseData().variables().find<T>(name);
        if (value == nullptr) {
            throw std::logic_error("WWMIList: the parser filed no '" + name + "' of the type the fixer reads");
        }
        return *value;
    }

    template <typename T>
    T* WWMIList::FixerRun::keep(std::unique_ptr<T> object) {
        T* raw = object.get();
        fixer->keepAlive(std::shared_ptr<T>(std::move(object)));
        return raw;
    }
}

#endif
