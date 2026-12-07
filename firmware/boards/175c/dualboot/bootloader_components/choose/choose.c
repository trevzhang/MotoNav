#include "bootloader_utility.h"
#include "esp_rom_sys.h"
#include "soc/reset_reasons.h"
#include "handoff.h"

int __wrap_bootloader_utility_get_selected_boot_partition(const bootloader_state_t *state)
{
    volatile gps_handoff_t *handoff = (volatile gps_handoff_t *)HANDOFF_ADDRESS;
    int reason = esp_rom_get_reset_reason(0);
    bool software = reason == RESET_REASON_CORE_SW || reason == RESET_REASON_CPU0_SW;
    if (handoff->request == GPS_COOKIE && handoff->inverse == ~GPS_COOKIE) {
        handoff->request = 0;
        handoff->inverse = 0;
        if (software) return FACTORY_INDEX;
    }
    return state->ota[0].size ? 0 : FACTORY_INDEX;
}
