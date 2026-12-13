/* Check optional subsystem storage against its actual public declarations. */
#include <assert.h>
#include "p4pc/game_personas_native.h"
#include "p4pc/game_enemies_native.h"
#include "p4pc/battle_action_exec.h"
#include "p4pc/battle_decide.h"
#include "p4pc/battle_events.h"
#include "p4pc/battle_live.h"
#include "p4pc/battle_notify.h"
#include "p4pc/battle_present.h"
#include "p4pc/battle_sim.h"
#include "p4pc/content_source.h"
#include "p4pc/game_passive_grant_native.h"
#include "p4pc/lockstep_align_guest.h"
#include "p4pc/lockstep_align_runtime.h"
#include "p4pc/lockstep_disc.h"
#include "p4pc/lockstep_filer_replay.h"
#include "p4pc/mod_entry.h"
#include "p4pc/package_boot.h"
#include "p4pc/golden_bf_field.h"
#include "p4pc/game_items_native.h"
#include "p4pc/game_elements_ai_native.h"
#include "../../../src/platform/memcard/save_transaction.h"
extern unsigned p4_golden_pool_bytes(void);
int main(void)
{
    /* cldSchedulerInit must reserve the full retail monthly script buffer.
     * Returning zero here caused the New Game script copy to corrupt CDVD nodes. */
    assert(p4_golden_scheduler_script_size(0x20000) == 0x20000);
    assert(p4_golden_scheduler_script_size(0x10000) == 0x10000);
    assert(p4_golden_pool_bytes() == 0x62000u);
    assert(p4_game_elements_ai_native_action_size() == P4_GAME_AI_ACTION_BYTES);
    assert(p4_game_tables_items_native_battle_work_bytes() == 0xa20u);
    assert(p4_game_tables_items_native_camp_work_bytes() == 0x9740u);
    assert(p4_game_tables_items_native_material_work_bytes() == 0x180cu);
    assert(p4_game_tables_items_native_shop_work_bytes() == 0x1174u);
    assert(p4_game_tables_items_native_work_bytes() == 0x10u + P4_ITEM_RETAIL_COUNT * 4u);
    assert(p4_action_exec_enabled == 0);
    assert(p4_battle_decide_interest == 0);
    assert(p4_battle_live_active == 0);
    assert(p4_battle_notify_interest == 0);
    assert(p4_battle_observer_interest == 0);
    assert(p4_battle_present_pending == 0);
    assert(p4_battle_sim_active == 0);
    assert(p4_content_sources_enabled == 0);
    assert(p4_game_passive_live == 0);
    assert(p4_mod_authorize_mask == 0);
    assert(p4_mod_formation_mask == 0);
    assert(p4_mod_velvet_mask == 0);
    assert(p4_package_boot_waiting_stable == 0);
    assert(p4pc_align_emitters_enabled == 0);
    assert(p4pc_align_playtime_enabled == 0);
    assert(p4pc_align_rng_calls_enabled == 0);
    assert(p4pc_filer_replay_enabled == 0);
    assert(p4pc_lockstep_disc_event_enabled == 0);
    assert(p4_save_slot_index("BASLUS-21782Save0") == 0);
    assert(p4_save_slot_index("BASLUS-21782Save15") == 15);
    assert(p4_save_slot_index("BASLUS-21782Save16") == -1);
    assert(p4_save_slot_index("icon.sys") == -1);
    assert(p4_game_personas_native_limit() == 256);
    assert(p4_game_enemies_native_limit() == 336);
    for (uint32_t id=0;id<256;id++) {
        assert(p4_game_personas_native_compendium(id) == 0x007981CCu + id*48u);
        assert(p4_game_personas_native_model(id) == id);
        assert(p4_game_personas_native_fusion_candidate(id) == (id<192));
    }
    assert(p4_game_personas_native_fusion_next(190) == 191);
    assert(p4_game_personas_native_fusion_next(191) == 256);
    assert(p4_game_enemies_native_model(335) == 335);
    return 0;
}
