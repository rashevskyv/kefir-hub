// Nextendo has shut down: the Hub asks at every start to remove what it left on the card. There is no
// "don't ask again" on purpose: the leftovers keep certificate checks off.

#include "nextendo_apply.hpp"

#include "app.hpp"
#include "i18n.hpp"
#include "log.hpp"
#include "ui/option_box.hpp"
#include "utils/utils.hpp"

namespace sphaira::nextendo {

void OfferCleanup() {
    if (kEnabled || !HasLeftovers()) {
        return;
    }
    log_write("[nextendo] leftovers on the card\n");
    App::Push<ui::OptionBox>(
        "Nextendo has shut down, but it is still on your microSD card. It keeps certificate checks off and can stop the web browser. Remove it now?"_i18n,
        "No"_i18n, "Remove"_i18n, 1, [](auto op) {
            if (!op || *op != 1) {
                return; // asked again at the next start
            }
            if (const auto rc = RemoveLeftovers(); R_FAILED(rc)) {
                log_write("[nextendo] cleanup failed: 0x%X\n", rc);
                App::PushErrorBox(rc, "Could not remove Nextendo"_i18n);
                return;
            }
            App::Push<ui::OptionBox>("Nextendo is removed. Restart the console to finish."_i18n,
                "Later"_i18n, "Restart"_i18n, 1, [](auto op) {
                    if (op && *op == 1) {
                        utils::requestForcedReboot();
                    }
                });
        });
}

} // namespace sphaira::nextendo
