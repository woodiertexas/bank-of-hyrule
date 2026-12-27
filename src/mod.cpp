#include <format>

#include "mods/service.hpp"
#include "mods/svc/hook.hpp"
#include "mods/svc/log.hpp"
#include "mods/svc/ui.hpp"
#include "mods/svc/config.h"

// Game includes
#include "d/d_com_inf_game.h"

DEFINE_MOD();

IMPORT_SERVICE(LogService, svc_log);
IMPORT_SERVICE(HookService, svc_hook);
IMPORT_SERVICE(UiService, svc_ui);
IMPORT_SERVICE(ConfigService, svc_config);

// Mod name and id
static std::string MOD_ID = "bank_of_hyrule";
static std::string MOD_NAME = "Bank of Hyrule";

// Config values
static ConfigVarDesc c_bankBalanceDesc = CONFIG_VAR_DESC_INIT;
static ConfigVarHandle c_bankBalanceHandle = 0;

static UiElementHandle walletBalanceText = 0;
static UiElementHandle bankBalanceText = 0;
static uint16_t rupeeWalletBalance = 0;
static int64_t rupeeBankBalance = 0;


// Borrowed from Carco's music mod.
// https://github.com/carco-games/carcos_music_mod/blob/main/src/ui/ui.hpp#L39
static void doNothing(ModContext*, void*) {}

static ModResult addControl(const UiElementHandle pane, UiControlDesc &control) {
    const ModResult result = svc_ui->pane_add_control(mod_ctx, pane, &control, nullptr);;
    if (result != MOD_OK) {
        svc_log->info(mod_ctx, std::format("Could not add the following control: {}, Result: {}", control.label, std::to_string(result)).c_str());
        return result;
    }

    return result;
}

static void bankNotification(const std::string& message) {
    UiToastDesc notification = UI_TOAST_DESC_INIT;
    notification.title_rml = MOD_NAME.c_str();
    notification.body_rml = message.c_str();
    svc_ui->push_toast(mod_ctx, &notification);
}

static void addButton(const UiElementHandle pane, const std::string& title, const std::string& helpText, UiPressedFn callback) {
    UiControlDesc control = UI_CONTROL_DESC_INIT;
    control.kind = UI_CONTROL_BUTTON;
    control.label = title.c_str();
    control.help_rml = helpText.c_str();
    control.on_pressed = callback;
    addControl(pane, control);
    //svc_ui->pane_add_control(mod_ctx, pane, &control, nullptr);
}

/*
static void addNumericControl(UiElementHandle pane, const std::string& title, const std::string& helpText, UiPressedFn callback) {
    UiControlDesc control = UI_CONTROL_DESC_INIT;
    control.kind = UI_CONTROL_NUMBER;
    control.label = title.c_str();
    control.help_rml = helpText.c_str();
    control.min = 0;
    control.max = 2000;
    //control.on_pressed = callback;
    //addControl(pane, control);
    svc_ui->pane_add_control(mod_ctx, pane, &control, nullptr);
}
*/

static std::string commaDelineateNumeral(const int64_t numeral, const std::string& separator) {
    std::string stringifiedNumeral = std::to_string(numeral);

    if (stringifiedNumeral.length() < 3) {
        return stringifiedNumeral;
    }

    for (int i = stringifiedNumeral.length() - 3; i > 0; i -= 3) {
        stringifiedNumeral.insert(i, separator);
    }

    return stringifiedNumeral;
}

static void depositRupees(ModContext*, void* userData) {
    if (dComIfGs_getRupee() < 500) { // Make sure we don't underflow the game's rupee value lmao
        bankNotification("You do not have enough rupees for a deposit.");
        return;
    }

    dComIfGs_setRupee(dComIfGs_getRupee() - 500);
    rupeeBankBalance += 500;
    svc_config->set_int(mod_ctx, c_bankBalanceHandle, rupeeBankBalance);
}

static void withdrawFiveHundredRupees(ModContext*, void* userData) {
    if (dComIfGs_getRupee() == 2000) { // Make sure we don't go over the game's limit of 2k rupees if using HD wallet sizes
        bankNotification("Your wallet is full.");
        return;
    }

    if (rupeeBankBalance <= 0) {
        bankNotification("You have no rupees in your bank account.");
        return;
    }

    dComIfGs_setRupee(dComIfGs_getRupee() + 500);
    rupeeBankBalance -= 500;
    svc_config->set_int(mod_ctx, c_bankBalanceHandle, rupeeBankBalance);
}

static ModResult buildModUi(ModContext*, const UiElementHandle panel, void*, ModError*) {

    // Bank account infos
    svc_ui->pane_add_section(mod_ctx, panel, "Your Bank Account");
    svc_ui->pane_add_text(mod_ctx, panel, "starting...", &walletBalanceText);
    svc_ui->pane_add_text(mod_ctx, panel, "starting...", &bankBalanceText);

    // Deposit/withdraw controls
    //addNumericControl(panel, "Amount to Deposit", "How many rupees to deposit?.", &doNothing);
    addButton(panel, "Deposit Rupees", "Deposit some rupees into your bank account.", &depositRupees);
    addButton(panel, "Withdraw Rupees", "Withdraw some rupees from your bank account.", &withdrawFiveHundredRupees);
    return MOD_OK;
}

static ModResult updateModUi(ModContext*, void*, ModError*) {
    rupeeWalletBalance = dComIfGs_getRupee();
    const std::string formattedWalletBalance = std::format("wallet: {}", commaDelineateNumeral(rupeeWalletBalance, ","));
    const std::string formattedBankBalance = std::format("bank: {}", commaDelineateNumeral(rupeeBankBalance, ","));

    svc_ui->elem_set_text(mod_ctx, walletBalanceText, formattedWalletBalance.c_str());
    svc_ui->elem_set_text(mod_ctx, bankBalanceText, formattedBankBalance.c_str());
    return MOD_OK;
}



extern "C" {
    MOD_EXPORT ModResult mod_initialize(ModError*) {
        c_bankBalanceDesc.name = "bank_balance";
        c_bankBalanceDesc.type = CONFIG_VAR_INT;
        c_bankBalanceDesc.default_int = 0;
        svc_config->register_var(mod_ctx, &c_bankBalanceDesc, &c_bankBalanceHandle);

        svc_config->get_int(mod_ctx, c_bankBalanceHandle, &rupeeBankBalance);

        UiModsPanelDesc panel = UI_MODS_PANEL_DESC_INIT;
        panel.build = buildModUi;
        panel.update = updateModUi;
        svc_ui->register_mods_panel(mod_ctx, &panel);
        svc_log->info(mod_ctx, std::format("{} initialized ^_^", MOD_ID).c_str());
        return MOD_OK;
    }

    MOD_EXPORT ModResult mod_update(ModError*) {
        return MOD_OK;
    }

    MOD_EXPORT ModResult mod_shutdown(ModError*) {
        return MOD_OK;
    }
}