#include "ui_handler.h"

#include <string>
#include <fmt/format.h>

#include "mods/api.h"
#include "mods/svc/ui_handler.h"
#include "mods/svc/log.h"

namespace UiHandler {
    ModResult addControl(const UiElementHandle pane, UiControlDesc &control) {
        const ModResult result = svc_ui->pane_add_control(mod_ctx, pane, &control, nullptr);;
        if (result != MOD_OK) {
            svc_log->info(mod_ctx, fmt::format("Could not add the following control: {}, Result: {}", control.label, std::to_string(result)).c_str());
            return result;
        }

        return result;
    }

    void addButton(const UiElementHandle pane, const std::string& title, const std::string& helpText, const UiPressedFn callback) {
        UiControlDesc control = UI_CONTROL_DESC_INIT;
        control.kind = UI_CONTROL_BUTTON;
        control.label = title.c_str();
        control.help_rml = helpText.c_str();
        control.on_pressed = callback;
        addControl(pane, control);
    }
}
