#ifndef BANK_OF_HYRULE_UI_HANDLER_H
#define BANK_OF_HYRULE_UI_HANDLER_H

#include <string>

#include "mods/api.h"
#include "mods/svc/ui_handler.h"

namespace UiHandler {
    ModResult addControl(UiElementHandle pane, UiControlDesc &control);
    void addButton(UiElementHandle pane, const std::string& title, const std::string& helpText, UiPressedFn callback);
}

#endif //BANK_OF_HYRULE_UI_HANDLER_H