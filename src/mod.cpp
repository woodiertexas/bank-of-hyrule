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
static ConfigVarHandle c_bankBalanceVar = 0;
static ConfigVarHandle c_rupeeTransactionAmountVar = 0;

static UiElementHandle walletBalanceText = 0;
static UiElementHandle bankBalanceText = 0;
static uint16_t rupeeWalletBalance = 0;
static int64_t rupeeBankBalance = 0;

enum WalletSizes {
    NORMAL = 0,
    BIG = 1,
    GIANT = 2
};


// Borrowed from Carco's music mod.
// https://github.com/carco-games/carcos_music_mod/blob/main/src/ui/ui.hpp#L39
static void doNothing(ModContext*, void*) {}
static void alsoDoNothing(ModContext*, void*, auto*) {}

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

static int getWalletCapacity() {
    int walletSize = dComIfGs_getWalletSize();

    switch (walletSize) {
        case WalletSizes::NORMAL: return 500;
        case WalletSizes::BIG: return 1000;
        case WalletSizes::GIANT: return 2000;
        default: return 500;
    }
}

static void addButton(const UiElementHandle pane, const std::string& title, const std::string& helpText, const UiPressedFn callback) {
    UiControlDesc control = UI_CONTROL_DESC_INIT;
    control.kind = UI_CONTROL_BUTTON;
    control.label = title.c_str();
    control.help_rml = helpText.c_str();
    control.on_pressed = callback;
    addControl(pane, control);
    //svc_ui->pane_add_control(mod_ctx, pane, &control, nullptr);
}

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

static int64_t selectedTransactionAmount = 0;

static int handleRupeeTransaction(const int amountOption) {
    switch (amountOption) {
        case 0: return 10;
        case 1: return 50;
        case 2: return 100;
        case 3: return 500;
        case 4: return 1000;
        case 5: return dComIfGs_getRupee();
        default: return 0;
    }
}

static void depositRupees(ModContext*, void* userData) {
    // Get the rupee transaction option. (i.e. the user wants to deposit 50 rupees, or all of their rupees)
    svc_config->get_int(mod_ctx, c_rupeeTransactionAmountVar, &selectedTransactionAmount);
    const uint16_t rupeesToDeposit = handleRupeeTransaction(selectedTransactionAmount);

    if (dComIfGs_getRupee() < rupeesToDeposit) { // Make sure we don't underflow the game's rupee value lmao
        bankNotification("You do not have enough rupees for a deposit.");
        return;
    }

    dComIfGs_setRupee(dComIfGs_getRupee() - rupeesToDeposit);
    rupeeBankBalance += rupeesToDeposit;
    svc_config->set_int(mod_ctx, c_bankBalanceVar, rupeeBankBalance);
}

static void withdrawRupees(ModContext*, void* userData) {
    if (dComIfGs_getRupee() >= getWalletCapacity()) { // Make sure we don't go over the player's wallet capacity
        bankNotification("Your wallet is full.");
        return;
    }

    if (rupeeBankBalance <= 0) {
        bankNotification("You have no rupees in your bank account.");
        return;
    }

    // Get the rupee transaction option. (i.e. the user wants to deposit 50 rupees, or all of their rupees)
    svc_config->get_int(mod_ctx, c_rupeeTransactionAmountVar, &selectedTransactionAmount);
    uint16_t rupeesToWithdraw = handleRupeeTransaction(selectedTransactionAmount);

    if (rupeesToWithdraw > getWalletCapacity() && selectedTransactionAmount != 5) {
        bankNotification("You are trying to withdraw more rupees than your wallet can hold, try withdrawing a smaller amount.");
        return;
    }

    if (selectedTransactionAmount == 5) {
        /*
            If the user has chosen to withdraw all of their rupees from their bank account, check their wallet capacity and how many rupees are in it.
            Then withdraw the difference between their wallet balance and their wallet's capacity.

            Examples:
                User has 250 rupees in their wallet with a capacity of 500. When they withdraw all rupees from their bank account; we put 250 rupees into their wallet.
                User has 999 rupees in their wallet with a capacity of 1,000, and they go to withdraw all rupees; we put just one rupee into their wallet.
         */
        rupeesToWithdraw = getWalletCapacity() - dComIfGs_getRupee();
    }

    dComIfGs_setRupee(dComIfGs_getRupee() + rupeesToWithdraw);
    rupeeBankBalance -= rupeesToWithdraw;
    svc_config->set_int(mod_ctx, c_bankBalanceVar, rupeeBankBalance);
}

static ModResult buildModUi(ModContext*, const UiElementHandle panel, void*, ModError*) {

    // Bank account infos
    svc_ui->pane_add_section(mod_ctx, panel, "Your Bank Account");
    svc_ui->pane_add_text(mod_ctx, panel, "retrieving info...", &walletBalanceText);
    svc_ui->pane_add_text(mod_ctx, panel, "retrieving info...", &bankBalanceText);

    // Deposit/withdraw controls
    static const char* transactionAmounts[] = {"10 Rupees", "50 Rupees", "100 Rupees", "500 Rupees", "1000 Rupees", "All Rupees"};
    UiControlDesc depositOptions = UI_CONTROL_DESC_INIT;
    depositOptions.kind = UI_CONTROL_DROPDOWN;
    depositOptions.label = "How many rupees to deposit/withdraw at a time?";
    depositOptions.options = transactionAmounts;
    depositOptions.option_count = 6;
    depositOptions.binding = UI_BINDING_CONFIG_VAR;
    depositOptions.config_var = c_rupeeTransactionAmountVar;
    svc_ui->pane_add_control(mod_ctx, panel, &depositOptions, nullptr);

    addButton(panel, "Deposit Rupees", "Deposit some rupees into your bank account.", &depositRupees);
    addButton(panel, "Withdraw Rupees", "Withdraw some rupees from your bank account.", &withdrawRupees);
    return MOD_OK;
}

static ModResult updateModUi(ModContext*, void*, ModError*) {
    rupeeWalletBalance = dComIfGs_getRupee();
    const std::string formattedWalletBalance = std::format("Wallet: {}", commaDelineateNumeral(rupeeWalletBalance, ","));
    const std::string formattedBankBalance = std::format("Bank: {}", commaDelineateNumeral(rupeeBankBalance, ","));

    svc_ui->elem_set_text(mod_ctx, walletBalanceText, formattedWalletBalance.c_str());
    svc_ui->elem_set_text(mod_ctx, bankBalanceText, formattedBankBalance.c_str());

    return MOD_OK;
}



extern "C" {
    MOD_EXPORT ModResult mod_initialize(ModError*) {
        static ConfigVarDesc c_bankBalanceDesc = CONFIG_VAR_DESC_INIT;
        c_bankBalanceDesc.name = "bank_balance";
        c_bankBalanceDesc.type = CONFIG_VAR_INT;
        c_bankBalanceDesc.default_int = 0;
        svc_config->register_var(mod_ctx, &c_bankBalanceDesc, &c_bankBalanceVar);

        static ConfigVarDesc c_rupeeTransactionAmountDesc = CONFIG_VAR_DESC_INIT;
        c_rupeeTransactionAmountDesc.name = "rupee_transaction_amount";
        c_rupeeTransactionAmountDesc.type = CONFIG_VAR_INT;
        c_rupeeTransactionAmountDesc.default_int = 0;
        svc_config->register_var(mod_ctx, &c_rupeeTransactionAmountDesc, &c_rupeeTransactionAmountVar);

        // Get the amount of rupees in the user's bank account
        svc_config->get_int(mod_ctx, c_bankBalanceVar, &rupeeBankBalance);
        // Get the rupee transaction option. (i.e. the user wants to deposit 50 rupees, or all of their rupees)
        svc_config->get_int(mod_ctx, c_rupeeTransactionAmountVar, &selectedTransactionAmount);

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