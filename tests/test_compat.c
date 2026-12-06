/* Compatibility selection uses authenticated ROM identity only. */
#include "profile.h"

#include <stdio.h>
#include <string.h>

static int failures;
#define CHECK(condition) do { if (!(condition)) { failures++; fprintf(stderr, "FAIL %s:%d %s\n", __FILE__, __LINE__, #condition); } } while (0)

static OraclesRomInfo fixture(OraclesGame game, int known)
{
    OraclesRomInfo info;
    memset(&info, 0, sizeof info);
    info.game = game;
    info.known = known;
    return info;
}

int main(void)
{
    const OraclesRomInfo unknown_ages = fixture(ORACLES_GAME_AGES, 0);
    const OraclesRomInfo unversioned_ages = fixture(ORACLES_GAME_AGES, 1);
    const OraclesRomInfo unknown_game = fixture(ORACLES_GAME_UNKNOWN, 1);
    const OraclesRomInfo ages_info = { .game = ORACLES_GAME_AGES, .revision = ORACLES_ROM_REVISION_AGES_US, .known = 1 };
    const OraclesRomInfo seasons_info = { .game = ORACLES_GAME_SEASONS, .revision = ORACLES_ROM_REVISION_SEASONS_US, .known = 1 };
    const OraclesRomInfo moonrise_info = { .game = ORACLES_GAME_AGES, .revision = ORACLES_ROM_REVISION_MOONRISE_1_0_6, .known = 1 };
    const OraclesRomInfo moonrise_wrong_family = { .game = ORACLES_GAME_SEASONS, .revision = ORACLES_ROM_REVISION_MOONRISE_1_0_6, .known = 1 };
    const OraclesCompatProfile *ages = oracles_compat_find(&ages_info);
    const OraclesCompatProfile *seasons = oracles_compat_find(&seasons_info);
    const OraclesCompatProfile *moonrise = oracles_compat_find(&moonrise_info);
    CHECK(ages != NULL && seasons != NULL && moonrise != NULL);
    CHECK(ages && oracles_compat_family(ages) == ORACLES_GAME_AGES);
    CHECK(seasons && oracles_compat_family(seasons) == ORACLES_GAME_SEASONS);
    CHECK(moonrise && oracles_compat_family(moonrise) == ORACLES_GAME_AGES);
    /* Each rule is named in the profile; Moonrise inherits none from Ages' family. */
    CHECK(ages && oracles_compat_sea_level_rules(ages) && oracles_compat_forest_scrambler_rules(ages)
          && !oracles_compat_seasons_rules(ages) && !oracles_compat_lost_woods_rules(ages));
    CHECK(seasons && oracles_compat_seasons_rules(seasons) && oracles_compat_lost_woods_rules(seasons)
          && !oracles_compat_sea_level_rules(seasons) && !oracles_compat_forest_scrambler_rules(seasons));
    CHECK(moonrise && !oracles_compat_seasons_rules(moonrise) && !oracles_compat_sea_level_rules(moonrise)
          && !oracles_compat_forest_scrambler_rules(moonrise) && !oracles_compat_lost_woods_rules(moonrise)
          && !oracles_compat_maku_tree_rules(moonrise) && !oracles_compat_maku_isolation_rules(moonrise));
    CHECK(ages && oracles_compat_guest_tables(ages) == &oracles_guest_tables_ages);
    CHECK(seasons && oracles_compat_guest_tables(seasons) == &oracles_guest_tables_seasons);
    CHECK(moonrise && oracles_compat_guest_tables(moonrise) != &oracles_guest_tables_ages);
    CHECK(ages && oracles_compat_data_tables(ages) == &oracles_tables_ages);
    CHECK(seasons && oracles_compat_data_tables(seasons) == &oracles_tables_seasons);
    CHECK(moonrise && oracles_compat_data_tables(moonrise) != &oracles_tables_ages);
    CHECK(ages && oracles_compat_room_flag_page(ages, 2) == 0 && oracles_compat_map_width(ages) == 14);
    CHECK(seasons && oracles_compat_room_flag_page(seasons, 2) == 1 && oracles_compat_map_height(seasons) == 16);
    CHECK(moonrise && oracles_compat_room_flag_page(moonrise, 2) == 0 && oracles_compat_map_width(moonrise) == 8
          && oracles_compat_map_height(moonrise) == 8);
    CHECK(ages && oracles_compat_open_water_rules(ages) && oracles_compat_maku_isolation_rules(ages));
    CHECK(seasons && !oracles_compat_open_water_rules(seasons) && !oracles_compat_maku_isolation_rules(seasons));
    CHECK(ages && oracles_compat_maku_tree_rules(ages));
    CHECK(seasons && oracles_compat_maku_tree_rules(seasons));
    CHECK(moonrise && oracles_compat_open_water_rules(moonrise) && !oracles_compat_maku_tree_rules(moonrise)
          && !oracles_compat_maku_isolation_rules(moonrise));
    CHECK(ages && strcmp(oracles_compat_id(ages), "ages-original") == 0);
    CHECK(seasons && strcmp(oracles_compat_name(seasons), "Oracle of Seasons") == 0);
    CHECK(ages && oracles_compat_continuous_transitions(ages));
    CHECK(seasons && oracles_compat_continuous_transitions(seasons));
    CHECK(moonrise && oracles_compat_continuous_transitions(moonrise));
    /* The swim reads the tile types in the ROM: located in the originals only. */
    CHECK(oracles_compat_continuous_swim(ages) && oracles_compat_continuous_swim(seasons) && !oracles_compat_continuous_swim(moonrise));
    CHECK(!oracles_compat_continuous_swim(NULL));
    /* The transitions' diagonal reads the room's collisions and wLinkAngle: qualified on the originals and the three fan games. */
    CHECK(oracles_compat_continuous_diagonal(ages) && oracles_compat_continuous_diagonal(seasons) && oracles_compat_continuous_diagonal(moonrise));
    CHECK(!oracles_compat_continuous_diagonal(NULL));
    /* The transitions' steps write the frame that ends a scroll: qualified on the originals and the three fan games. */
    CHECK(oracles_compat_continuous_steps(ages) && oracles_compat_continuous_steps(seasons) && oracles_compat_continuous_steps(moonrise));
    CHECK(!oracles_compat_continuous_steps(NULL));
    /* The drawn-back view is qualified on the three; the item hotkeys on the originals only. */
    CHECK(oracles_compat_item_hotkeys(ages) && oracles_compat_item_hotkeys(seasons) && !oracles_compat_item_hotkeys(moonrise));
    CHECK(oracles_compat_zoom_out(ages) && oracles_compat_zoom_out(seasons) && oracles_compat_zoom_out(moonrise));
    /* The overworld groups' maps by their tileset: Seasons' (Holodrum 16 x 16, Subrosia 11 x 8) and Moonrise's (8 x 8
     * each); Ages keeps the grid, both of its overworlds outdoors across its 14 x 14. */
    CHECK(!oracles_compat_tileset_map_rules(ages) && oracles_compat_tileset_map_rules(seasons) && oracles_compat_tileset_map_rules(moonrise));
    CHECK(oracles_compat_group_map_width(ages, 1) == 14 && oracles_compat_group_map_height(ages, 1) == 14);
    CHECK(oracles_compat_group_map_width(seasons, 0) == 16 && oracles_compat_group_map_height(seasons, 0) == 16);
    CHECK(oracles_compat_group_map_width(seasons, 1) == 11 && oracles_compat_group_map_height(seasons, 1) == 8);
    CHECK(oracles_compat_group_map_width(moonrise, 1) == 8 && oracles_compat_group_map_height(moonrise, 0) == 8);
    CHECK(!oracles_compat_item_hotkeys(NULL) && !oracles_compat_zoom_out(NULL));
    CHECK(oracles_compat_find(&unknown_ages) == NULL);
    CHECK(oracles_compat_find(&unversioned_ages) == NULL);
    CHECK(oracles_compat_find(&unknown_game) == NULL);
    CHECK(oracles_compat_find(&moonrise_wrong_family) == NULL);
    /* Temple of Seasons: Seasons' family and rules on hack-base's engine, its own tables, no item hotkeys. */
    const OraclesRomInfo temple_info = { .game = ORACLES_GAME_SEASONS, .revision = ORACLES_ROM_REVISION_TEMPLE_1_073, .known = 1 };
    const OraclesRomInfo temple_wrong_family = { .game = ORACLES_GAME_AGES, .revision = ORACLES_ROM_REVISION_TEMPLE_1_073, .known = 1 };
    const OraclesCompatProfile *temple = oracles_compat_find(&temple_info);
    CHECK(temple && oracles_compat_family(temple) == ORACLES_GAME_SEASONS && strcmp(oracles_compat_id(temple), "temple-1.073") == 0);
    CHECK(temple && oracles_compat_seasons_rules(temple) && oracles_compat_lost_woods_rules(temple) && oracles_compat_maku_tree_rules(temple)
          && !oracles_compat_sea_level_rules(temple) && !oracles_compat_forest_scrambler_rules(temple) && !oracles_compat_open_water_rules(temple)
          && !oracles_compat_maku_isolation_rules(temple));
    CHECK(temple && oracles_compat_scene_wait_rules(temple) && !oracles_compat_scene_wait_rules(seasons) && !oracles_compat_scene_wait_rules(ages));
    CHECK(oracles_compat_sunken_npc_rules(seasons) && !oracles_compat_sunken_npc_rules(temple) && !oracles_compat_sunken_npc_rules(ages)
          && oracles_guest_tables_seasons.sunken_flag_finished_game == 0x28u && oracles_guest_tables_seasons.sunken_flag_kidnapped_seen == 0x1fu
          && oracles_guest_tables_seasons.sunken_treasure_essence == 0x40u && oracles_guest_tables_ages.sunken_treasure_essence == 0xffu);
    CHECK(temple && oracles_compat_guest_tables(temple) != &oracles_guest_tables_seasons && oracles_compat_data_tables(temple) != &oracles_tables_seasons);
    CHECK(temple && oracles_compat_room_flag_page(temple, 2) == 1 && oracles_compat_map_width(temple) == 16 && oracles_compat_map_height(temple) == 12);
    CHECK(temple && oracles_compat_tileset_map_rules(temple) && oracles_compat_group_map_width(temple, 1) == 11 && oracles_compat_group_map_height(temple, 1) == 8
          && oracles_compat_group_map_left(temple, 1) == 4 && oracles_compat_group_map_top(temple, 1) == 0);
    CHECK(temple && oracles_compat_group_map_width(temple, 0) == 16 && oracles_compat_group_map_height(temple, 0) == 12
          && oracles_compat_group_map_left(temple, 0) == 13 && oracles_compat_group_map_top(temple, 0) == 3);
    CHECK(oracles_compat_group_map_left(seasons, 1) == 0 && oracles_compat_group_map_top(seasons, 0) == 0 && oracles_compat_group_map_left(moonrise, 0) == 0);
    CHECK(temple && oracles_compat_continuous_transitions(temple) && oracles_compat_zoom_out(temple) && !oracles_compat_item_hotkeys(temple));
    CHECK(oracles_compat_find(&temple_wrong_family) == NULL);
    /* Grass outside group 0: every tile of the range in the originals, $f9 left out on hack-base's engine. */
    CHECK(oracles_guest_tables_seasons.grass_tile_last_other_groups == oracles_guest_tables_seasons.grass_tile_last
          && oracles_guest_tables_ages.grass_tile_last_other_groups == oracles_guest_tables_ages.grass_tile_last);
    CHECK(temple && oracles_compat_guest_tables(temple)->grass_tile_last == 0xf9 && oracles_compat_guest_tables(temple)->grass_tile_last_other_groups == 0xf8);
    /* Gifts of Kinomi: Ages' family on hack-base, its own tables and 8 x 8 map, none of the originals' routing or season rules. */
    const OraclesRomInfo kinomi_info = { .game = ORACLES_GAME_AGES, .revision = ORACLES_ROM_REVISION_KINOMI_1_1_2, .known = 1 };
    const OraclesRomInfo kinomi_wrong_family = { .game = ORACLES_GAME_SEASONS, .revision = ORACLES_ROM_REVISION_KINOMI_1_1_2, .known = 1 };
    const OraclesCompatProfile *kinomi = oracles_compat_find(&kinomi_info);
    CHECK(kinomi && oracles_compat_family(kinomi) == ORACLES_GAME_AGES && strcmp(oracles_compat_id(kinomi), "kinomi-1.1.2") == 0);
    CHECK(kinomi && oracles_compat_open_water_rules(kinomi) && oracles_compat_maku_tree_rules(kinomi) && oracles_compat_tileset_map_rules(kinomi)
          && !oracles_compat_seasons_rules(kinomi) && !oracles_compat_lost_woods_rules(kinomi) && !oracles_compat_forest_scrambler_rules(kinomi)
          && !oracles_compat_sea_level_rules(kinomi) && !oracles_compat_maku_isolation_rules(kinomi) && oracles_compat_own_routing_rules(kinomi));
    CHECK(!oracles_compat_own_routing_rules(ages) && !oracles_compat_own_routing_rules(seasons) && !oracles_compat_own_routing_rules(moonrise)
          && !oracles_compat_own_routing_rules(temple));
    CHECK(kinomi && oracles_compat_interior_area_rules(kinomi) && !oracles_compat_interior_area_rules(ages) && !oracles_compat_interior_area_rules(seasons)
          && !oracles_compat_interior_area_rules(moonrise) && !oracles_compat_interior_area_rules(temple));
    CHECK(kinomi && oracles_compat_guest_tables(kinomi) != &oracles_guest_tables_ages && oracles_compat_data_tables(kinomi) != &oracles_tables_ages);
    CHECK(kinomi && oracles_compat_room_flag_page(kinomi, 2) == 0 && oracles_compat_group_map_width(kinomi, 1) == 8 && oracles_compat_group_map_height(kinomi, 0) == 8);
    CHECK(kinomi && oracles_compat_continuous_transitions(kinomi) && oracles_compat_zoom_out(kinomi) && !oracles_compat_item_hotkeys(kinomi));
    CHECK(oracles_compat_find(&kinomi_wrong_family) == NULL);
    /* The status bar's maps, which the bar drawn full width decodes, bound in all five where the originals keep them. */
    const OraclesCompatProfile *const all[] = { ages, seasons, moonrise, temple, kinomi };
    const OraclesGuestTables *bar = &oracles_guest_tables_ages;
    for (size_t i = 0; i < sizeof all / sizeof all[0]; i++) {
        const OraclesGuestTables *t = oracles_compat_guest_tables(all[i]);
        CHECK(t && t->status_bar_tile_map.bank == bar->status_bar_tile_map.bank && t->status_bar_tile_map.addr == bar->status_bar_tile_map.addr
              && t->status_bar_attribute_map.bank == bar->status_bar_attribute_map.bank
              && t->status_bar_attribute_map.addr == bar->status_bar_attribute_map.addr);
    }
    CHECK(bar->status_bar_attribute_map.bank != ORACLES_GUEST_ABSENT);
    /* The games whose swimming states move Link with the mermaid suit's routine, which the transitions' swim steps:
     * Ages and Gifts of Kinomi; Seasons and Temple of Seasons swim with the flippers alone, and Moonrise Regalia, whose
     * swim no feature steps, leaves it unbound. */
    CHECK(oracles_guest_tables_suit_swims(oracles_compat_guest_tables(ages)) && oracles_guest_tables_suit_swims(oracles_compat_guest_tables(kinomi)));
    CHECK(!oracles_guest_tables_suit_swims(oracles_compat_guest_tables(seasons)) && !oracles_guest_tables_suit_swims(oracles_compat_guest_tables(temple))
          && !oracles_guest_tables_suit_swims(oracles_compat_guest_tables(moonrise)) && !oracles_guest_tables_suit_swims(NULL));
    CHECK(!oracles_compat_continuous_swim(moonrise));
    CHECK(oracles_compat_find(NULL) == NULL);
    /* Oracles Combined's five images of each release, 1.6 and 1.5: the game starts in Ages' half, each language and each
     * release its own tables; Seasons' half is the same image's, based at bank $100; no other image has halves.  Both
     * halves have the transitions' swim, the swim's hold, the cheats and the instant text, in both releases. */
    static const OraclesRomRevision firsts[] = { ORACLES_ROM_REVISION_COMBINED_1_6_EN, ORACLES_ROM_REVISION_COMBINED_1_5_EN };
    for (unsigned c = 0; c < 10; c++) {
        const OraclesRomRevision r = firsts[c / 5] + (OraclesRomRevision)(c % 5), english_revision = firsts[c / 5];
        const OraclesRomInfo info = { .game = ORACLES_GAME_AGES, .revision = r, .known = 1 };
        const OraclesCompatProfile *first = oracles_compat_find(&info), *second = oracles_compat_half(first, 1);
        char id[32];
        snprintf(id, sizeof id, "combined-%s-", c < 5 ? "1.6" : "1.5");
        CHECK(first && second && !strncmp(oracles_compat_id(first), id, strlen(id)) && !strncmp(oracles_compat_id(second), id, strlen(id)));
        const OraclesRomInfo newer = { .game = ORACLES_GAME_AGES, .revision = ORACLES_ROM_REVISION_COMBINED_1_6_EN + (OraclesRomRevision)(c % 5), .known = 1 };
        CHECK(c < 5 || oracles_compat_guest_tables(first) != oracles_compat_guest_tables(oracles_compat_find(&newer)));
        CHECK(first && second && first != second && oracles_compat_half(first, 0) == first && oracles_compat_half(second, 0) == first);
        CHECK(oracles_compat_half(first, 2) == NULL);
        CHECK(first && oracles_compat_half_switch(first) && oracles_compat_half_game(first) == 0 && oracles_compat_family(first) == ORACLES_GAME_AGES);
        CHECK(second && oracles_compat_half_game(second) == 1 && oracles_compat_family(second) == ORACLES_GAME_SEASONS);
        CHECK(oracles_compat_rom_bank_base(first) == 0 && oracles_compat_rom_bank_base(second) == 0x100 && oracles_compat_sram_code_banks(first) == 2u
              && oracles_compat_sram_code_banks(second) == 2u);
        CHECK(oracles_compat_current_game(first).addr == 0xc4bd && oracles_compat_swap_game(first).bank == 0 && oracles_compat_swap_game(first).addr == 0x2526
              && oracles_compat_swap_game_request(second).addr == 0xc4bc);
        CHECK(oracles_compat_continuous_transitions(first) && oracles_compat_continuous_swim(first) && oracles_compat_zoom_out(first) && oracles_compat_sea_level_rules(first)
              && oracles_compat_map_width(first) == 14 && oracles_compat_item_hotkeys(first) && oracles_compat_both_games_items(first) && oracles_compat_cheats(first) && oracles_compat_swim_hold(first)
              && oracles_compat_compact_text(first) && oracles_compat_text_instant(first) && oracles_compat_host_text_box(first) && oracles_compat_text_size(first));
        /* Its Seasons half swims with the suit too (overworldSwimmingState3 tests var2f in both halves). */
        CHECK(oracles_guest_tables_suit_swims(oracles_compat_guest_tables(first)) && oracles_guest_tables_suit_swims(oracles_compat_guest_tables(second)));
        CHECK(second && oracles_compat_continuous_transitions(second) && oracles_compat_continuous_swim(second) && oracles_compat_zoom_out(second) && oracles_compat_seasons_rules(second)
              && oracles_compat_group_map_width(second, 1) == 11 && oracles_compat_item_hotkeys(second) && oracles_compat_both_games_items(second)
              && oracles_compat_cheats(second) && oracles_compat_swim_hold(second)
              && oracles_compat_compact_text(second) && oracles_compat_text_instant(second) && oracles_compat_host_text_box(second) && oracles_compat_text_size(second));
        /* Each half's language banks from $70 of the half, and its text's third base, its language's. */
        unsigned split = 0;
        OraclesGuestSym third = { 0, 0 };
        CHECK(oracles_compat_language_bank(first) == 0x70u && oracles_compat_language_bank(second) == 0x70u);
        static const unsigned splits[5][2] = { { 0xff, 0xff }, { 0x38, 0xff }, { 0x34, 0x57 }, { 0x35, 0xff }, { 0x3b, 0xff } };
        const unsigned language = c % 5;
        CHECK(oracles_compat_text_third_base(first, &split, &third) && split == splits[language][0] && third.addr >= 0x4000u && third.addr < 0x8000u);
        CHECK(oracles_compat_text_third_base(second, &split, &third) && split == splits[language][1] && third.addr >= 0x4000u && third.addr < 0x8000u);
        CHECK(first && second && oracles_compat_guest_tables(first) != oracles_compat_guest_tables(second));
        /* Seasons' half keeps the Sunken City's people as Seasons does (sunkenCityNpcs.s), its flags and treasure Seasons' own. */
        const OraclesGuestTables *st = oracles_compat_guest_tables(second), *at = oracles_compat_guest_tables(first);
        CHECK(oracles_compat_sunken_npc_rules(second) && !oracles_compat_sunken_npc_rules(first)
              && st->sunken_flag_finished_game == oracles_guest_tables_seasons.sunken_flag_finished_game
              && st->sunken_flag_kidnapped_seen == oracles_guest_tables_seasons.sunken_flag_kidnapped_seen
              && st->sunken_treasure_essence == oracles_guest_tables_seasons.sunken_treasure_essence && at->sunken_flag_finished_game == 0xffu);
        /* Each half replays its rooms' own code, its original's routines. */
        CHECK(oracles_compat_room_code_replay(first) && oracles_compat_room_code_replay(second));
        const OraclesRomInfo english = { .game = ORACLES_GAME_AGES, .revision = english_revision, .known = 1 };
        CHECK(r == english_revision || oracles_compat_guest_tables(first) != oracles_compat_guest_tables(oracles_compat_find(&english)));
        const OraclesRomInfo as_seasons = { .game = ORACLES_GAME_SEASONS, .revision = r, .known = 1 };
        CHECK(oracles_compat_find(&as_seasons) == NULL);
    }
    /* Another image of both games: no profile, as any other version. */
    OraclesRomInfo other_build = fixture(ORACLES_GAME_AGES, 0);
    memcpy(other_build.title, "ZELDA CROSS", 12);
    CHECK(oracles_rom_is_combined(&other_build) && oracles_compat_find(&other_build) == NULL);
    for (size_t i = 0; i < sizeof all / sizeof all[0]; i++)
        CHECK(!oracles_compat_half_switch(all[i]) && oracles_compat_half(all[i], 0) == NULL && oracles_compat_swap_game(all[i]).bank == ORACLES_GUEST_ABSENT);
    for (size_t i = 0; i < sizeof all / sizeof all[0]; i++) {
        unsigned split = 0;
        OraclesGuestSym third = { 0, 0 };
        CHECK(!oracles_compat_text_third_base(all[i], &split, &third));
    }
    /* The transitions alone (no swim, diagonal or steps) are the cap old routes were recorded with, which the policy
     * keeps for them only: every profile that offers the transitions offers the diagonal and the steps too, so that the
     * launcher's settings never give that mode (every revision, those to come too); only --continuous-transitions alone,
     * on the command line, asks for it. */
    for (int revision = ORACLES_ROM_REVISION_UNKNOWN + 1; revision < 256; revision++)
        for (int game = ORACLES_GAME_AGES; game <= ORACLES_GAME_SEASONS; game++) {
            const OraclesRomInfo info = { .game = (OraclesGame)game, .revision = (OraclesRomRevision)revision, .known = 1 };
            const OraclesCompatProfile *found = oracles_compat_find(&info);
            const OraclesCompatProfile *each[] = { found, oracles_compat_half(found, 0), oracles_compat_half(found, 1) };
            for (size_t i = 0; i < sizeof each / sizeof each[0]; i++)
                if (each[i] && oracles_compat_continuous_transitions(each[i]))
                    CHECK(oracles_compat_continuous_diagonal(each[i]) && oracles_compat_continuous_steps(each[i]));
        }
    if (failures) return 1;
    puts("test_compat: ok");
    return 0;
}
