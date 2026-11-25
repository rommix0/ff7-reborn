/* BATTLE/BATTLE.X, code 0x800A1158-0x800B30E4, rodata 0x800A0000-0x800A05BC. */

#include "common.h"
#include "main.h"
#include "prims.h"
#include "battlex.h"

#include "menu.h"

extern int D_800F3944; /* how many are queued */
extern int D_800F3948;
extern int D_800F394C;
extern int D_800F3950;
extern int D_800F3954;
extern int D_800E7A38;
extern int D_800F39E0;
extern int D_800F39E4;
extern short D_800F3896;
extern PartyMember members[3];
extern BattleAttack spell_data[]; /* KERNEL.BIN's attacks */
/* Actors waiting their turn at the menu, 0xFF after the last. */
extern unsigned char D_800E7A48[16];
/* Pairs (a, b), -1 free; battle_pairs_flush moves b's into the ring D_800F3A20. */
extern struct {
    short a, b;
} D_800F3A40[16];
extern short D_800F3A20[16];
extern int D_800F3A1C;
/* Each member's command 0 as set up, and as the battle uses it. */
extern MemberCommand D_800F39F0[3];
extern MemberCommand D_800F3A04[3];
extern volatile int D_800F39EC;
extern unsigned short D_800F9DA4;
extern unsigned char D_80163C7C;
extern unsigned char D_800FAFDC;
typedef struct {
    unsigned char cursor, targets;
    unsigned char pad2[2];
    unsigned short camera[2]; /* one target, all */
} Command;
extern Command command_data[]; /* KERNEL.BIN's */
extern unsigned char D_800F9DA0;
extern unsigned char battle_items_rows;
extern unsigned char D_80166F75;
extern int D_800F3A18;
/* Requests from the ATB and the menu (a ring of 16), queued by the loop each frame. */
extern BattleQueue D_800F3958[16];
extern int D_800F39D8;
extern int D_800F39DC;
extern unsigned char D_8009CBDC[4];
extern unsigned char D_80163790[4]; /* the party's character ids in the battle */
extern unsigned short D_800707BC;
extern int battle_error;
extern int D_80062F54;
extern int D_801517B8;
extern int D_8009D268;
extern int D_800F38AC[];
extern void (*D_800E7B28[])(void); /* the command programs' opcodes */
/* Each command's program (battle_run_command's rodata: its C defines it, else its asm). */
#ifdef NON_MATCHING
static const unsigned char D_800A0098[0x6D];
#else
extern const unsigned char D_800A0098[];
#endif
extern int D_800F39E8;
extern int D_80062F60;
extern unsigned char D_800F3A80[0x800];
extern unsigned short D_800F4280[64];
extern int D_800F4300;
extern int D_800F4304;
extern unsigned char D_800E7A58[];
extern unsigned char D_80082884[];
/* The battle's three queues of things to do (0x800F4308): 128 entries each, read from D_800F4908 and written at
 * D_800F4914; an entry's `actor` 0xFF is free. */
typedef struct {
    unsigned char actor, kind;
    unsigned short value;
} QueueEntry;
extern QueueEntry D_800F4308[3][128];
extern int D_800F4908[3];
extern int D_800F4914[3];
extern void (**D_800E7B1C[3])(int actor, int value);
extern struct {
    unsigned int gil;
    unsigned int seconds; /* the play time */
} save_gil;
/* An enemy's record as units.data keeps it (0xB8 bytes), for its attacks. */
typedef struct {
    unsigned char pad0[0x38];
    unsigned char animations[16];
    unsigned short attacks[16];
    unsigned short cameras[16];
    unsigned char pad88[0x30];
} EnemyRec;
/* An item's record in KERNEL.BIN as the battle reads it (item_table, 0x1C bytes). */
typedef struct {
    unsigned char pad0[8];
    unsigned short x8;
    unsigned char padA[2];
    unsigned char xC, xD, xE, xF;
    unsigned char pad10;
    unsigned char x11, x12, x13;
    unsigned int x14;
    unsigned short x18, x1A;
} ItemRecord;
typedef struct {
    signed char actor; /* -1 none */
    unsigned char kind; /* low 6 bits the command kind */
    short id;
    unsigned short x4;
    unsigned char pad6[2];
} LastAction;
extern LastAction D_800F6B86[2];
extern unsigned char D_800E7BA4[7][3];
extern unsigned char D_8009D2A2;
extern unsigned char D_8009D2A3;
extern int D_800F495C[16]; /* where each calculation's ops start in D_800E7BCC */
extern unsigned char D_800E7BCC[30]; /* the calculations' ops, 8 ending each */
extern unsigned char D_800E7BEC[16]; /* by calculation: 1 physical, 2, 4 a fixed modifier */
extern void (*D_800E7BFC[16])(void); /* by modifier */
extern unsigned char D_800E7BBC[14]; /* pairs: a script and the one it becomes with several targets */
extern volatile unsigned int D_8009D264; /* play time in seconds (main.c) */
extern int D_800F4920; /* 1 another round, 2, 4, 8 */
extern unsigned short D_800F4924[10];
extern unsigned short D_800F4938[10];
extern signed char D_800F494C[10];
extern unsigned short D_800F4958;
/* The ATB's running totals, two banks (D_800F499C picks one). */
extern volatile int D_800F499C;
extern int D_800F49A0[2];
extern int D_800F49A8[2][10];
extern int D_800F49F8[2][10];
extern int D_800F4A48[10];
extern int D_800F4A70[10];
extern int D_800F4A98[10];
/* The AI script machine's state (D_800F4AC4 points at the running one). */
typedef struct {
    int x0;
    int pc;
    int sp; /* into stack, growing down */
    int op; /* the operation running */
    int low, group; /* the operation low and high nibbles */
    int kind[2]; /* the two operands: 0 a value, 1 an address, 2 a list of ten by mask */
    int size[2];
    unsigned short mask[2];
    int values[2][10];
    unsigned char stack[1]; /* 0x7C */
} AIState;
extern AIState *D_800F4AC4;
extern unsigned char *D_800F4AC0; /* the running script */
extern unsigned char D_800F87F0[10][128]; /* each actor's own script variables */
extern int D_800F4AC8; /* the running script's priority for what it queues */
extern int D_800F4ACC;
extern void (*D_800E7C7C[])(int actor, int status, int set);
extern unsigned char D_800E7CBC[32]; /* the handler a status's bit runs when set, 0xFF none */
extern unsigned char D_800E7CDC[32]; /* and when cleared */
extern int D_800E7CFC[3]; /* the type byte of a 1-, 2- and 3-byte constant */
extern unsigned char D_8009D288[];

void battle_set_error(int code);
void battle_error_halt(void);
int battle_wait_state(int a);
void battle_queue_push(int q, int actor, int kind, int value);
void battle_queue_own_action(int actor, int script, int command, int effect, int x6, int x4, int x8);
int battle_menu_busy(void);
BattleAction *battle_new_action(void);
BattleHit *battle_new_record(void);
void materia_gain_ap(short slot, unsigned short ap);
void battle_run_action_queue(void);
void battle_run_actions(void);
void battle_window_open(short x, short y, short win);
void battle_cait_payout(void);
int battle_member_to_actor(int a);
void battle_menu_list_remove(int actor);
void battle_menu_list_add(int actor);
void battle_pairs_flush(short a);
void battle_queue_request(BattleQueue *q);
void battle_request(int actor, int kind, int a, int b, int c);
void battle_signal_menu(int queued);
void battle_clear_actions(void);
int battle_check_spells(int member, unsigned int status, int start, int n);
void battle_setup_commands(int member, unsigned int status);
int battle_actor_to_member(int a);
void battle_pairs_add(int a, int b);
void battle_request_turn(short actor, short kind, short a, short b);
void battle_set_menu_actor(int actor);
void battle_run_command(BattleQueue *q);
void battle_run_setup_ai(void);
void battle_run_ai_section(int actor, int slot, int a);
int battle_attack_index(int id);
void battle_drop_queued(int actor, int prio);
void battle_show_text(int actor, int text, int n, unsigned short *args);
void func_801B0000(void);
void func_801B0050(int id);
void D_801B0490(int id);
void battle_setup(void);
void battle_next_stage(void);
void battle_atb_spend(void);
int battle_status_update(void);
void battle_queue_run(int q);
int battle_ask_stage(void);
int battle_next_in_row(void);
void rand_next_cursor(void);
unsigned int rand_bit(unsigned int mask);
int count_bits(unsigned int x);
void battle_set_quadra(int v);
void battle_actor_hit(int attacker, int actor, int again);
void battle_support_procs(int member, int mode);
void battle_find_spell(int member);
int battle_member_command0(int member);
int battle_enemy_item(BattleEnemy *e, int kind, int sure, int factor);
void archive_open(unsigned char *p);
int archive_entry_id(void);
int archive_unpack_next(unsigned char *dst);
void load_tim(unsigned int *tim);
int highest_bit(unsigned int x);
int battle_ask_continue(void);
void battle_timer_step(void);
void battle_store_party_hp(void);
void battle_limit_ready(int member);
void battle_add_won_items(void);
unsigned char *battle_text(int index);
int battle_store_text(unsigned char *src, unsigned short *args);
void battle_show_message(short a);
int rand_u16(void);
int battle_atb_ticks(int actor);
unsigned char rand_below(int n);
int battle_random_command(int actor);
int battle_random_magic(int actor);
int battle_random_summon(int actor);
int battle_resolve_command(int actor, int kind, int id, int *out);
int battle_fill_text(unsigned char *dst, unsigned char *src, unsigned short *args);
unsigned char *battle_ai_script(unsigned char *ai, int off, int slot);
void battle_ai_setup_masks(int actor, int prio, int x);
void battle_run_ai_script(int actor, unsigned char *script, int arg);
void battle_queue_action(int attacker, int a, int script, int b);
void battle_retarget_records(int actor, int from, int to, int a);
void battle_ai_queue_attack(short actor, short command, short attack);
void battle_clear_record_flag(int actor);
void battle_limit_clear(int member);
void battle_clear_atb(int a);
void battle_empty_limit(int member);
void battle_reset_turn(int actor, int a);
int battle_take_item(int i);
void battle_add_eskill_entry(int member, int id);
void battle_set_atb_speed(int actor);
int battle_queue_next(int i);
void battle_pairs_remove(short a, short b);
int battle_random_item(void);
int battle_type_normal(void);
void battle_show_text_all(int text);
void battle_resolve_targets(void);
void battle_set_x50(int v);
void battle_set_x80(unsigned int v, int w);
void battle_set_special(int a, int b);
void battle_end_records(void);
unsigned short battle_random_bit(unsigned short mask);
int battle_first_affinity(int actor, unsigned int elements, unsigned int statuses);
void battle_set_last_action(int command, int effect);
void battle_command_call_b10f0(int a);
int battle_special_effect(int phase);
void battle_attack_setup(void);
unsigned char rand_byte(void);
void battle_restore_counts(void);
void battle_add_command_byte(int a);
int battle_command_element(void);
void battle_setup_extra_attack(void);
void battle_vincent_transform(void);
void battle_damage_by_statuses(void);
void battle_damage_near_death(void);
void battle_damage_by_fallen(void);
void battle_power_from_ap(void);
void battle_slots_summon(void);
void battle_merge_party(void);
void battle_add_percent(int actor, int delta, int mask);
int battle_hp_critical(int actor);
void battle_physical_damage(void);
int battle_random_variance(int n);
void battle_queue_drain(int actor, int target, int n, int flags);
int battle_stat_percent(int actor, int stat, int n);
void battle_magic_hit(void);
void battle_physical_hit(void);
void battle_critical(void);
void battle_hit_none(void);
void battle_manipulate(void);
void battle_hit_every_nth(void);
void battle_clear_statuses(void);
BattleShown *battle_ring_add(BattleHit *hit);
int battle_untouchable(int actor);
void battle_apply_damage(void);
void battle_show_hit(BattleHit *hit, short damage, unsigned short flags, short a, short b);
void battle_apply_change(int actor, int mp);
int battle_roll_hit(void);
unsigned int battle_status_immune(int actor, int a, int b);
void battle_action_message(int a);
int battle_out_of_reach(int actor);
unsigned int step_clamped(unsigned int value, unsigned int step, unsigned int max, int up);
void battle_morph(void);
int battle_sadness(int n);
int battle_split_damage(int n, int all);
int battle_barriers(int n);
void battle_affinities(unsigned int elements, unsigned int statuses, int actor, unsigned int *out, int a, int b);
void battle_command_flags(int f);
void battle_drop_far_targets(void);
void battle_save_counts(void);
void battle_queue_calc_action(int targets);
void battle_hit_one_target(int actor, int target);
void battle_queue_change(int actor, int mp);
void battle_cover(signed char *hit);
void battle_setup_target(int target);
void battle_clear_last_camera(void);
void battle_target_affinities(void);
void battle_affinity_statuses(void);
void battle_run_formula(void);
void battle_affinity_damage(void);
int battle_sides_differ(int a, int b);
unsigned short battle_random_foe(int actor);
void battle_steal(void);
void battle_pick_reaction(int a);
void battle_show_statuses_only(BattleHit *hit);
void battle_queue_damage(void);
void battle_learn_enemy_skill(void);
void battle_status_speed(int actor, int status, int set);
void battle_timer_start(int actor, int status, int set);
void battle_timer_stop(int actor, int status, int set);
void battle_status_stop_turn(int actor, int status, int set);
void battle_status_set_timed(int actor, int status, int set);
void battle_status_clear_timed(int actor, int status, int set);
void battle_status_regen(int actor, int status, int set);
void battle_actor_refresh(int actor);
int battle_timer_index(int status);
void battle_ai_push(int size, unsigned int v);
unsigned int battle_ai_pop(int size);
int battle_ai_pop_operand(int n);
int battle_evade_term(int actor);
int battle_hit_less30(int hit);
int battle_rand_percent(void);
void battle_rows(void);
void battle_turn_target(void);
void battle_clear_menu_actor(int actor);
unsigned char *battle_text_unpacked(int index);
int battle_ai_address(int actor, int addr, void **base);
unsigned short battle_ai_read_u16(void);
int battle_ai_load(int actor, int size, int addr);
void battle_ai_store(int actor, int size, int addr, int value);
void battle_ai_push_operand(int type);
int battle_ai_peek_operand(int n);
unsigned int battle_ai_arith(int i, int j);
int battle_ai_compare(int i, int j);
int battle_ai_any(int n);
int battle_ai_first(int n);
void battle_copy_actor(int dst, int src);
void battle_save_byte(int dir, int i);
void battle_affinities_for(int actors, unsigned int elements, unsigned int statuses);
void battle_set_ai_character(int i, int v);
int battle_attack_x4(int id);
int battle_count_bits16(unsigned short mask);
unsigned short battle_rand_u16(void);
int battle_faces_enemies(int actor);
BattleAttack *battle_attack_record(int id);
unsigned char battle_rand_byte(void);
void battle_main(void);
int battle_run_next_request(int n);
void battle_find_programs(void);
void battle_check_lucky7(void);
void battle_last_records(void);
void battle_drop_action(void);
void battle_flush_actions(void);
void battle_ring_restore(int unused, short n);
int battle_should_stop_wait(void);
void battle_atb_frame(void);
void battle_loop_frame(void);
void battle_copy_hp_mp(void);
void battle_update_masks(void);
void battle_set_answer(int a);
void battle_materia_gain_ap(short a, unsigned short ap);
void battle_wait_effects(void);
int battle_model_bone(int actor, int bone);
void battle_nothing_4B9C(void);
void battle_setup_attack(int member);
short battle_menu_list_first(void);
void battle_menu_list_rotate(void);
void battle_check_commands(int member, int kind);
void battle_pairs_clear(void);
unsigned char *battle_text_entry(int i);
void battle_leave_menu(int a);
void battle_cancel_wait(int actor);
void battle_gain_item(int a, short b);
void battle_drop_turn(int actor);
void battle_set_wait_state(int a, int b);
void battle_hold_turn(int actor);
void battle_release_turn(int actor);
void battle_hold_atb(int actor, int on);
void battle_take_random_item(int actor);
void battle_slot_flags_or(int actor, int bits);
void battle_eskill_learned(int actor, int id);
void battle_clear_enemy_bits(void);
void battle_member_turns(void);
void battle_use_item(int unused, int id);
void battle_queue1_none(void);
void battle_member_text(int member);
void battle_set_x52(int actor, int v);
void battle_clear_status(int actor, int i);
void battle_death_sentence_ends(int actor);
void battle_slow_numb_ends(int actor);
void battle_poison_tick(int actor);
void battle_timer_none(void);
void battle_queue2_none_10(void);
void battle_clear_limit(int member);
void battle_pass_eskill(int actor, int v);
void battle_remove_members(int unused, int mask);
void battle_text_53(int actor, short v);
void battle_pass_slot_flags(int actor, int v);
void battle_slot_flag40(int actor);
void battle_spell_effect(int actor, int spell);
void battle_store_max_hp_mp(int member, int from_actor);
void battle_queue2_none_19(void);
void battle_clear_queues(void);
void battle_cmd_magic(void);
void battle_cmd_summon(void);
void battle_cmd_item(void);
void battle_cmd_throw(void);
void battle_cmd_coin(void);
void battle_cmd_eskill(void);
void battle_cmd_change(void);
void battle_cmd_defend(void);
void battle_cmd_limit(void);
void battle_enemy_attack(void);
void battle_manipulate_setup(void);
void battle_cmd_text(void);
void battle_resolve_targets_op(void);
void battle_target_self(void);
void battle_item_setup(void);
void battle_physical_setup(void);
void battle_queue_self_action(void);
void battle_four_hits(void);
void battle_run_target_ai(void);
void battle_two_hits(void);
void battle_poison_setup(void);
void battle_take_over(void);
void battle_sense(void);
void battle_mimic(void);
void battle_flash_setup(void);
void battle_deathblow_setup(void);
void battle_morph_setup(void);
void battle_weapon_x50(void);
void battle_run_action(void);
int battle_pay_mp(void);
void battle_index_formulas(void);
void battle_decode_formula(void);
void battle_set_x218_2(void);
void battle_magic_damage(void);
void battle_damage_hp_share(void);
void battle_damage_max_hp_share(void);
void battle_cure_amount(void);
void battle_damage_power_x20(void);
void battle_damage_item(void);
void battle_affinity_absorb_or_cure(void);
void battle_physical_double(void);
void battle_damage_shared(void);
void battle_damage_own_hp(void);
void battle_damage_hp_lost(void);
void battle_damage_none_12(void);
void battle_damage_none_13(void);
void battle_damage_none_14(void);
void battle_damage_none_15(void);
void battle_damage_none_16(void);
void battle_damage_none_17(void);
void battle_dice(void);
void battle_damage_save_word(void);
void battle_damage_leave_one(void);
void battle_damage_play_time(void);
void battle_damage_kills(void);
void battle_damage_materia(void);
void battle_status_death(int actor, int status, int set);
void battle_status_life(int actor, int status, int set);
void battle_status_tell_8(int actor, int status, int set);
void battle_status_stop_unless(int actor, int status, int set);
void battle_status_tell_15(int actor, int status, int set);
void battle_status_x28(int actor, int status, int set);
void battle_status_by_mode(int actor, int status, int set);
void battle_status_manipulate(int actor, int status, int set);
void battle_status_refresh(int actor, int status, int set);
int battle_damage_spread(int x);

/* Tables between battle_pay_mp's jump tables and battle_run_formula's (file scope in the source; read on both sides). */
static const unsigned char D_800A04B0[12];
static const unsigned char D_800A04BC[20];
static const unsigned char D_800A04D0[16];

/* end of declarations */

#ifdef NON_MATCHING
/* Register allocation; where GCC keeps &scene.x15E / &battle.outcome (the game hoists them as loop invariants into
 * s7/s5). */
void battle_main(void)
{
    void (*setup)(int);
    void (*start)(void);
    void (*idle)(void);
    unsigned short *outcome = &battle.outcome;
    unsigned int id;
    unsigned short targets, mask;
    int i, n, done, *p;


    for (i = 0; i < 4; i++)
        D_80163790[i] = D_8009CBDC[i];
    id = D_800707BC;
    battle_error = -1;
    D_801517B8 = 0;
    scene.x15E = D_800707BE;
    n = 0;
    while (id != 0xFFFF) {
        n++;
        D_80062F54 = id;
        D_800707BE = 0;
        if (n != 1) {
            start = battle_next_stage;
            idle = battle_run_actions;
            setup = D_801B0490;
        } else {
            start = battle_setup;
            setup = func_801B0050;
            idle = 0;
        }
        read_disc_file(6, (void *)0x801C0000, 0);
        wait_disc_read(idle);
        unpack_module((void *)0x801C0000, (void *)0x801B0000);
        setup(id);
        battle.flags &= ~2;
        for (i = 0; i < 10; i++) {
            scene.places[i].x8 = scene.places[i].xC = battle.actors[i].status & 0x0FFFFFFF;
            units.slots[i].xE |= 0xF;
        }
        start();
        for (i = 4; i < 10; i++) {
            if (battle.actors[i].x4F != 0xFF)
                battle_model_bone(i, battle.actors[i].x4F);
            units.slots[i].x2B = scene.places[i].x4;
        }
        for (i = 0; i < 3; i++)
            if (units.slots[i].speed)
                battle_queue_push(0, i, 6, 0);
        targets = scene.targets;
        *outcome = 0;
        battle_flush_actions();
        do {
            done = battle_run_next_request(battle.outcome & 0x25 ? 1 : 7);
            units.data.last_kind = -1;
            for (i = 0; i < 10; i++)
                scene.places[i].x8 = battle.actors[i].status & 0x0FFFFFFF;
            battle_run_actions();
            battle_atb_spend();
            battle_queue_run(2);
            while (battle_status_update())
                ;
            battle_pairs_flush(10);
            for (i = 0; i < 3; i++)
                units.members[i].limit_bar2 = units.members[i].limit_bar;
            for (i = 0; i < 10; i++)
                scene.places[i].x8 = scene.places[i].xC = battle.actors[i].status & 0x0FFFFFFF;
            battle_flush_actions();
            battle_queue_run(2);
            battle_update_masks();
            battle_copy_hp_mp();
            if (units.data.last_kind != -1)
                done = 0;
            for (i = 0; i < 3; i++) {
                if (units.members[i].mp != battle.actors[i].mp)
                    battle_queue_push(0, i, 0xC, 0xF);
                units.members[i].mp = battle.actors[i].mp;
            }
            *outcome &= ~0x22;
            mask = scene.targets & ~units.data.x1E8A;
            if (!(mask & 0xF))
                *outcome |= 0x22;
            else if (!(mask & 0x3F0))
                *outcome |= 0x20;
            if (scene.x15E & 2) {
                p = &D_8009D268;
                if (!*p) {
                    *outcome |= 0x30;

                    D_800707BE |= 2;
                    scene.setup.flags &= ~8;
                }
            }
            if (battle.flags & 4 && units.data.issued[0] == units.data.served[0]) {
                mask = scene.targets & targets;
                if ((targets & 0x3F0) != (mask & 0x3F0) && mask & 0x3F0 && battle_ask_stage())
                    break;
                targets = scene.targets;
            }
            if (battle.outcome & 8)
                break;
        } while (!battle.outcome || !done);
        if (scene.x15E & 0x40 && *outcome & 4)
            *outcome = (*outcome & ~4) | 2;
        id = 0xFFFF;
        if (!(battle.outcome & 0x1E)) {
            id = scene.setup.next;
            if (scene.x15E & 0x40)
                id = battle_next_in_row();
        }
    }
    read_disc_file(8, (void *)0x801C0000, 0);
    wait_disc_read(battle_run_actions);
    unpack_module((void *)0x801C0000, (void *)0x801B0000);
    func_801B0000();
    for (i = 0; i < 4; i++)
        D_8009CBDC[i] = D_80163790[i];
    game_mode = 1;
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle", battle_main);
#endif

#ifdef NON_MATCHING
/* Each command's script, flags and starting command flags (BATTLE.X's first rodata), then each command's program
 * (bytes, 0x1F ends one; battle_find_programs finds where each starts), then the W-commands and the single ones they
 * repeat. */
static const struct {
    unsigned char script, flags;
    unsigned short x2;
} D_800A0000[38] = {
    {0x00, 0x00, 0x0000}, {0x14, 0x11, 0x0000}, {0x1D, 0x00, 0x0000}, {0x1F, 0x00, 0x0000}, {0x21, 0x37, 0x0000}, {0x22, 0x00, 0x0006},
    {0x26, 0x00, 0x0412}, {0x21, 0x0A, 0x0000}, {0x21, 0x09, 0x0000}, {0x28, 0xB1, 0x2000}, {0x2A, 0x11, 0x0000}, {0x2C, 0x90, 0x0000},
    {0x00, 0x00, 0x0000}, {0x1E, 0x00, 0x0000}, {0x00, 0x00, 0x0000}, {0x00, 0x00, 0x0000}, {0x00, 0x00, 0x0000}, {0x24, 0x11, 0x0004},
    {0x00, 0x11, 0x0002}, {0x00, 0x00, 0x0000}, {0x00, 0x00, 0x0000}, {0x1D, 0x00, 0x0000}, {0x1F, 0x00, 0x0000}, {0x21, 0x00, 0x0000},
    {0x15, 0x11, 0x0000}, {0x16, 0x11, 0x1000}, {0x1C, 0x11, 0x0002}, {0x18, 0x11, 0x1000}, {0x00, 0x00, 0x0000}, {0x00, 0x00, 0x0000},
    {0x00, 0x00, 0x0000}, {0x00, 0x00, 0x0000}, {0x00, 0x00, 0x0000}, {0x00, 0x00, 0x0000}, {0x00, 0x00, 0x0000}, {0x2E, 0x04, 0x0000},
    {0x00, 0x00, 0x0000}, {0x00, 0x00, 0x0000},
};
static const unsigned char D_800A0098[0x6D] = {
    0x1F, 0x0E, 0x09, 0x1F, 0x00, 0x0C, 0x09, 0x1F, 0x01, 0x0C, 0x09, 0x1F, 0x02, 0x0D, 0x09, 0x1F,
    0x1E, 0x09, 0x1F, 0x0A, 0x16, 0x09, 0x1F, 0x1D, 0x09, 0x1F, 0x19, 0x09, 0x1F, 0x0E, 0x1C, 0x09,
    0x1F, 0x0E, 0x1B, 0x09, 0x1F, 0x1A, 0x09, 0x1F, 0x17, 0x1F, 0x03, 0x0C, 0x09, 0x1F, 0x1F, 0x1F,
    0x1F, 0x0E, 0x09, 0x1F, 0x04, 0x0B, 0x0F, 0x1F, 0x05, 0x1F, 0x06, 0x0C, 0x09, 0x1F, 0x00, 0x0C,
    0x09, 0x1F, 0x01, 0x0C, 0x09, 0x1F, 0x02, 0x0D, 0x09, 0x1F, 0x0E, 0x09, 0x1F, 0x12, 0x0E, 0x09,
    0x1F, 0x0E, 0x18, 0x09, 0x1F, 0x10, 0x0E, 0x09, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x07, 0x0C, 0x09,
    0x1F, 0x08, 0x1F, 0x11, 0x1F, 0x13, 0x09, 0x1F, 0x14, 0x1F, 0x15, 0x0F, 0x1F,
};
static const int D_800A0108[3][2] = {{0x15, 2}, {0x16, 3}, {0x17, 4}};
/* Register allocation, frame 72 vs 88 (the game spills one mask); rodata (D_800A0000, D_800A0098, D_800A0108, its
 * jump table) comes out byte-exact. */
void battle_run_command(BattleQueue *q)
{
    BattleCalc *c;
    MemberCommand *mc;
    const unsigned char *prog;
    unsigned short *p;
    int actor, i, op, serial, bit, pending = -1;
    int hit, hit2, x7C, mask;
    short arg;

    units.data.x1E74 = 0;
    rand_next_cursor();
    if (q->kind >= 2)
        units.data.hit = 1 << q->actor;
    battle.x0 = q->command & 0x3F;
    battle.x1 = q->attack;
    if (q->kind)
        for (i = 0; i < 10; i++)
            battle_run_ai_section(i, 7, 0);
    for (i = 255; i >= 0; i--)
        ((int *)D_80063014)[i] = 0;
    actor = q->actor;
    if (q->command & 0x40) {
        p = units.members[actor].pending;
        for (i = 0; i < 2; i++, p++) {
            if (*p != 0xFFFF) {
                pending = *p;
                *p = 0xFFFF;
                break;
            }
        }
    }
    q->command &= 0x3F;
    if (actor < 3 && battle.actors[actor].status & 0x800 && battle_member_command0(actor) == q->command) {
        q->command = 1;
        q->targets = VIEW(rand_bit, unsigned short (*)(unsigned short))(q->targets);
    }
    c = D_80063014;
    c->attacker = actor;
    c->command = q->command;
    c->choice = q->attack;
    c->targets = q->targets;
    c->x4 = battle.actors[actor].level;
    c->x1C = 1;
    c->flags = D_800A0000[c->command].x2;
    c->script = D_800A0000[c->command].script;
    c->index = -1;
    c->x54[0] = c->x54[1] = c->x54[2] = c->x68 = c->x8 = c->x6C = c->x60 = c->x64 = c->xBC = c->xDC = -1;
    c->xC8 = battle.actors[actor].status;
    c->formula = D_800A0000[c->command].flags;
    c->xE4 = -1;
    c->x30 = 1 << actor;
    c->xB4 = 1;
    c->hit = 0xFF;
    c->x94 = c->targets;
    c->x98 = c->choice;
    for (i = 0; i < 8; i++)
        D_80063014->xD0[i] = 0xFF;
    c = D_80063014;
    if (c->x94 ? count_bits(c->x94) >= 2 : actor < 3)
        c->flags |= 0x200;
    c->x50 = 0xFF;
    if (c->command < 0x20)
        c->x50 = command_data[c->command].targets;
    if (pending != -1) {
        if (pending >> 8)
            battle_set_quadra(pending >> 8);
        D_80063014->xF0 = pending & 0xFF;
        D_80063014->flags |= 0x400000;
    }
    if (actor < 3) {
        battle_find_spell(actor);
        mc = members[actor].commands;
        if (!(D_80063014->flags & 0x400000)) {
            for (i = 0; i < 16; i++, mc++) {
                if (mc->id != D_80063014->command)
                    continue;
                if (units.data.cur.kind >= 5)
                    D_80063014->xF0 = mc->flags;
                switch (D_80063014->command) {
                case 5:
                case 6:
                case 9:
                case 10:
                case 11:
                case 0x11:
                    if (D_80063014->flags & 0x200) {
                        if (mc->uses) {
                            mc->uses--;
                            battle_queue_push(2, actor, 0x15, 1);
                        } else {
                            D_80063014->flags |= 0x100000;
                        }
                    }
                    D_80063014->x50 = mc->targets;
                }
                break;
            }
        }
    }
    if (units.slots[actor].flags1 & 0x80) {
        units.slots[actor].flags1 &= 0x7F;
        if (units.slots[actor].hp == 7777) {
            units.data.text = 0x51;
            units.data.text_time = 0x2F;
        }
    }
    c = D_80063014;
    c->kind = c->command;
    for (i = 0; i < 3; i++)
        if (c->kind == D_800A0108[i][0])
            c->kind = D_800A0108[i][1];
    c = D_80063014;
    if (c->command < 0x20) {
        c->x60 = command_data[c->command].camera[0];
        c->x64 = command_data[c->command].camera[1];
    }
    if (actor >= 4)
        D_80063014->x8 = scene.formation[actor - 4].id;
    if (units.slots[actor].flags1 & 4) {
        arg = actor;
        battle_show_text(actor, 0x7A, 1, &arg);
        units.slots[actor].flags1 &= ~4;
    }
    prog = &D_800A0098[D_800F38AC[D_80063014->command]];
    for (op = *prog++; op != 0x1F; op = *prog++) {
        D_800E7B28[op]();
        if (battle_error >= 0)
            return;
    }
    battle_last_records();
    if (actor < 3 && D_80063014->command != 0xC && D_80063014->command < 0x20) {
        serial = units.slots[actor].x2A;
        for (i = 0; i < 2; i++) {
            if (q->kind == 3)
                continue;
            if (units.data.held[10 + i].actor == actor && units.data.held[10 + i].serial == serial
                && D_80063014->command >= 0x15)
                continue;
            units.data.held[10 + i].actor = actor;
            units.data.held[10 + i].serial = serial;
            units.data.held[10 + i].command = D_80063014->command;
            units.data.held[10 + i].attack = D_80063014->choice;
            units.data.held[10 + i].targets = D_80063014->x94;
            units.data.x1E96[i] = D_80063014->xF0;
            if (D_80063014->xF8)
                units.data.x1E96[i] = D_80063014->xF0 | D_80063014->xF8 << 8;
            if (i + 1 < 2)
                units.data.held[10 + i + 1].actor = -1;
            break;
        }
    }
    if (D_80063014->flags & 0x800)
        battle_request(actor, 3, 1, 0, D_80063014->x94);
    c = D_80063014;
    if (c->kind == 6) {
        c->x78 = 0;
        c->xA8 = 0;
    }
    c = D_80063014;
    battle.x2E = c->x6C;
    battle.x0 = c->command;
    battle.x1 = c->choice;
    battle.x2A = c->attack;
    battle.x24 = c->x44;
    mask = ~(units.data.left | units.data.x1E9C);
    hit = c->x78 & mask;
    hit2 = c->xA8 & mask;
    x7C = c->x7C & mask;
    bit = 1 << actor;
    for (i = 0; i < 10; i++) {
        if ((x7C >> i) & 1) {
            battle.actors[i].x1A = bit;
            battle_actor_hit(actor, i, 0);
            continue;
        }
        if (!((hit >> i) & 1) || (units.data.hit >> i) & 1 || battle.actors[i].status & 0x02404404)
            continue;
        units.data.hit |= 1 << i;
        battle.actors[i].x1A = bit;
        battle_run_ai_section(i, 2, 0);
        if (!((hit2 >> i) & 1))
            continue;
        if (actor >= 4)
            battle_support_procs(i, 2);
        if (battle.x2E & 4) {
            battle.actors[i].x1E = bit;
            battle_run_ai_section(i, 5, 0);
        } else {
            battle.actors[i].x1C = bit;
            battle_run_ai_section(i, 4, 0);
        }
    }
    battle_check_lucky7();
    if (D_801517B8) {
        D_801517B8--;
        return;
    }
    if (q->kind < 3)
        units.slots[actor].x2A++;
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle", battle_run_command);
#endif

void battle_set_menu_actor(int actor)
{
    int i;

    if (D_800E7A38 != -1) {
        if (D_800E7A38 == actor)
            return;
        for (i = 0; i < 0x40; i++)
            if (units.data.queue[i].kind == 6 && units.data.queue[i].actor == D_800E7A38)
                break;
        if (i == 0x40) {
            units.slots[D_800E7A38].x2A++;
            battle_pairs_flush(D_800E7A38);
            battle_queue_push(0, D_800E7A38, 0, 0);
        }
    }
    D_800E7A38 = actor;
}

void battle_clear_menu_actor(int actor)
{
    if (D_800E7A38 == actor)
        D_800E7A38 = -1;
}

#ifdef NON_MATCHING
/* Statement order/registers; same logic. */
int battle_run_next_request(int n)
{
    BattleQueue *cur = &units.data.cur;
    int again, kind, i, actor, ai, attack, j;
    unsigned int status;
    BattleEnemy *e;

    do {
        again = 0;
        for (kind = 0; kind < n; kind++) {
            units.data.x1E76 = kind;
            if (units.data.served[kind] == units.data.issued[kind])
                continue;
            for (i = 0; i < 0x40; i++) {
                if (units.data.queue[i].kind == kind && units.data.queue[i].serial == units.data.served[kind]) {
                    *cur = units.data.queue[i];
                    units.data.queue[i].kind = 0xFF;
                    break;
                }
            }
            units.data.served[kind]++;
            if (i == 0x40)
                continue;
            actor = cur->actor;
            if (actor == -1)
                break;
            if (actor != 3) {
                if (battle.actors[actor].present == -1)
                    break;
                if (kind > 0 && battle.actors[actor].status & 1)
                    break;
                if (kind >= 5) {
                    if (!units.slots[actor].speed) {
                        units.data.held[actor] = *cur;
                        break;
                    }
                    battle_set_menu_actor(actor);
                }
            }
            if (cur->command == -1) {
                ai = 0;
                attack = 0;
                if (actor >= 4) {
                    status = battle.actors[actor].status;
                    e = units.slots[actor].enemy;
                    if (status & 0x80)
                        ai = !(e->x9A & 1);
                    if (status & 0x800000)
                        ai = 1;
                    if (ai)
                        attack = e->attacks[0];
                }
                if (battle.actors[actor].status & 0x400000)
                    break;
                if (ai) {
                    battle_request(actor, 2, 0x20, battle_attack_index(attack), 0);
                } else if (battle.actors[actor].flags4 & 0x10) {
                    battle_signal_menu(1);
                    battle_run_ai_section(actor, 1, 2);
                    again = 1;
                    if (units.data.served[2] == units.data.issued[2])
                        battle_set_menu_actor(actor);
                }
            } else {
                if (battle.flags & 8)
                    for (j = 0; j < 3; j++)
                        battle_queue_push(0, j, 4, 0);
                if (actor < 3 && cur->kind >= 5 && battle.actors[actor].status & 0x800000) {
                    cur->command = battle_member_command0(actor);
                    cur->attack = 0;
                    cur->targets = 0;
                    battle_drop_queued(actor, 6);
                }
                battle_run_command(cur);
            }
            battle_run_setup_ai();
            break;
        }
    } while (again);
    if (kind == n)
        battle_set_menu_actor(-1);
    return kind == n;
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle", battle_run_next_request);
#endif

void battle_find_programs(void)
{
    int n = 0;
    unsigned int i, start;

    for (i = 0, start = 0; i < 0x6D; i++) {
        if (i == start)
            D_800F38AC[n++] = i;
        if (D_800A0098[i] == 0x1F)
            start = i + 1;
    }
}

void battle_check_lucky7(void)
{
    int i = 0;
    unsigned short *count = &units.data.lucky;

    for (; i < 3; i++) {
        if (battle.actors[i].hp == 7777 && !(units.slots[i].flags1 & 0x80) && (*count)++ < 0x40) {
            units.slots[i].flags1 |= 0x80;
            battle_request(i, 1, 1, 0, 0);
        }
    }
}

void battle_steal(void)
{
    BattleEnemy *e;
    int x = D_80063014->x20C, target = D_80063014->target, msg = 0x31, chance;
    unsigned short item = 0;

    if (x != -1) {
        e = &units.data.enemies[x];
        if (VIEW(battle_enemy_item, unsigned short (*)(BattleEnemy *, int, int, int))(e, 0x80, 1, 0) != 0xFFFF) {
            if (units.slots[target].flags1 & 1)
                goto done;
            chance = D_80063014->x4 + 40 - D_80063014->x254;
            if (units.slots[D_80063014->attacker].special == 4 && chance < 100)
                chance = 100;
            item = VIEW(battle_enemy_item, unsigned short (*)(BattleEnemy *, int, int, int))(e, 0x80, 0, chance * 512 / 100);
            if (item == 0xFFFF) {
                msg = 0x30;
            } else {
                battle_queue_push(0, D_80063014->attacker, 3, item);
                msg = 0x2F;
                units.slots[target].flags1 |= 1;
            }
        }
    }
done:
    battle_show_text(D_80063014->attacker, msg, 1, &item);
}

void battle_command_flags(int f)
{
    if (f & 1)
        D_80063014->flags |= 0x80;
    if (f & 2)
        D_80063014->flags |= 0x40;
    if (f & 8)
        D_80063014->flags |= 4;
    if (f & 0x10)
        D_80063014->flags |= 0x800;
    if (f & 0xE0)
        D_80063014->xE8 = (f >> 5) * 10;
}

void battle_find_spell(int member)
{
    MemberSpell *spells = members[member].spells;
    int start = 0, n = 0, i;

    switch (D_80063014->command) {
    case 2:
    case 0x15:
        n = 0x38;
        break;
    case 3:
    case 0x16:
        start = 0x38;
        n = 0x10;
        break;
    case 0xD:
        start = 0x48;
        n = 0x18;
        break;
    }
    if (n) {
        for (i = 0; i < n; i++) {
            if (spells[i + start].id == D_80063014->choice) {
                D_80063014->index = i + start;
                return;
            }
        }
    }
}

void battle_command_call_b10f0(int a)
{
    BattleCalc *c = D_80063014;

    battle_queue_own_action(c->attacker, a, c->kind, c->x24, c->x98, 0, 0);
}

int battle_command_element(void)
{
    static const unsigned char D_800A01A8[8] = {5, 6, 7, 0x12, 0xF, 0, 3, 0xA6};
    BattleCalc *c = D_80063014;
    int r;

    if (c->target < 3)
        r = D_800A01A8[c->xCC];
    else
        r = battle.actors[c->target].x11;
    return r;
}

void battle_add_command_byte(int a)
{
    int i;

    for (i = 0; i < 8; i++) {
        if (D_80063014->xD0[i] == 0xFF) {
            D_80063014->xD0[i] = a;
            return;
        }
    }
}

void battle_morph(void)
{
    BattleCalc *c = D_80063014;
    unsigned short item;

    if (c->target < 4)
        return;
    if (units.slots[c->target].flags1 & 0x10)
        return;
    item = units.data.enemies[scene.formation[c->target - 4].id].morph;
    if (item == 0xFFFF)
        return;
    if (scene.places[c->target].x4 < 0x11)
        scene.places[c->target].x4 = 7;
    battle_queue_push(0, D_80063014->attacker, 3, item);
    battle_show_text(D_80063014->attacker, 0x56, 1, &item);
    units.slots[D_80063014->target].flags1 |= 0x10;
}

void battle_save_counts(void)
{
    D_800F3950 = D_800F3944;
    D_800F3954 = D_800F3948;
}

void battle_restore_counts(void)
{
    D_800F3944 = D_800F3950;
    D_800F3948 = D_800F3954;
}

BattleAction *battle_new_action(void)
{
    BattleAction *a = &D_80163798[D_800F3944];

    a->command = 0;
    a->effect = 0;
    a->xA = D_800F3948;
    if (D_800F3944 < 0x40)
        D_800F3944++;
    else
        battle_set_error(0x28);
    return a;
}

BattleHit *battle_new_record(void)
{
    BattleHit *r = &D_800FA9D0[D_800F3948];

    r->x3 = -1;
    if (D_800F3948 < 0x80)
        D_800F3948++;
    else
        battle_set_error(0x28);
    return r;
}

void battle_last_records(void)
{
    int last[10];
    int i, a, none = -1;

    for (i = 9; i >= 0; i--)
        last[i] = none;
    for (i = 0; i < D_800F3948; i++) {
        a = D_800FA9D0[i].actor;
        if (a != -1 && D_800FA9D0[i].flags & 4) {
            if (last[a] != -1)
                D_800FA9D0[last[a]].flags &= ~4;
            last[a] = i;
        }
    }
}

/* The next shown record for a hit: its index into the hit, the actor, no HP or MP yet. */
BattleShown *battle_ring_add(BattleHit *hit)
{
    BattleShown *r = &D_800F9F3C[D_800F394C];

    hit->x3 = D_800F394C;
    r->actor = hit->actor;
    r->hp = 0xFFFF;
    r->mp = 0xFFFF;
    D_800F394C = (D_800F394C + 1) & 0x7F;
    return r;
}

void battle_end_records(void)
{
    battle_new_record()->actor = -1;
}

void battle_queue_action(int attacker, int a, int script, int b)
{
    BattleAction *act = battle_new_action();

    act->attacker = attacker;
    act->kind = a;
    act->script = script;
    act->x6 = b;
    act->camera = -1;
    act->xA = -1;
}

void battle_set_last_action(int command, int effect)
{
    BattleAction *a;

    if (D_800F3944) {
        a = &D_80163798[D_800F3944 - 1];
        a->command = command;
        a->effect = effect;
    }
}

void battle_clear_last_camera(void)
{
    if (D_800F3944)
        D_80163798[D_800F3944 - 1].camera = -1;
}

void battle_clear_actions(void)
{
    D_800F3944 = 0;
    D_800F3948 = 0;
    D_80163798[0].attacker = -1;
}

void battle_drop_action(void)
{
    if (D_800F3944)
        D_800F3944--;
}

void battle_signal_menu(int queued)
{
    if (!units.data.x1E66)
        return;
    if (queued) {
        if (units.data.x1E76 == 6)
            battle_queue_push(0, 0, 7, units.data.served[6] != units.data.issued[6] ? 3 : 1);
    } else if (battle_wait_state(-1)) {
        battle_queue_push(0, 0, 7, 0);
    }
}

void battle_run_actions(void)
{
    int i, a;

    battle_signal_menu(D_800F3944);
    if (D_800F3944)
        battle_new_action()->attacker = -1;
    battle_error_halt();
    for (i = 0; i < 0x40; i++) {
        a = D_80163798[i].attacker;
        if (a == -1)
            break;
        if (a >= 4 && a < 10)
            scene.places[a].x1 = battle.actors[a].x10;
    }
    battle_run_action_queue();
    battle_clear_actions();
    for (i = 4; i < 10; i++)
        scene.places[i].x1 = battle.actors[i].x10;
}

void battle_flush_actions(void)
{
    if (D_800F3944)
        battle_run_actions();
}

void battle_clear_record_flag(int actor)
{
    BattleHit *r;
    int i;

    for (i = 0; i < 0x80; i++) {
        r = &D_800FA9D0[i];
        if (r->actor == actor)
            r->flags &= ~4;
    }
}

void battle_retarget_records(int actor, int from, int to, int a)
{
    BattleHit *r;
    int i;

    for (i = 0; i < 0x80; i++) {
        r = &D_800FA9D0[i];
        if (r->actor == actor && r->x2 == from && (a != 1 || r->flags & 4))
            r->x2 = to;
    }
}

void battle_ring_restore(int unused, short n)
{
    int actor;

    if (n < 0)
        return;
    actor = D_800F9F3C[n].actor;
    if ((unsigned int)actor >= 3)
        return;
    if (D_800F9F3C[n].hp <= battle.actors[actor].max_hp)
        units.slots[actor].hp = D_800F9F3C[n].hp;
    if (D_800F9F3C[n].mp <= battle.actors[actor].max_mp)
        units.slots[actor].mp = D_800F9F3C[n].mp;
}

int battle_next_in_row(void)
{
    int r = 0xFFFF;
    int mask = 0, i, k, id, pick, ch;
    unsigned short *in_row;
    void *dest;

    for (i = 0; i < 4; i++)
        if (scene.setup.battles[i] != 0xFFFF)
            mask |= 1 << i;
    if (!mask)
        return r;
    read_disc_file(9, (void *)0x801C0000, 0);
    wait_disc_read(battle_run_actions);
    archive_open((void *)0x801C0000);
    while ((id = archive_entry_id() & 0xFFFF) != 0xFFFF) {
        dest = (void *)((id << 15) + 0x801B0000);
        archive_unpack_next(dest);
        if (id == 1)
            load_tim(dest);
    }
    pick = highest_bit(rand_bit(mask));
    for (i = 0; i < 3; i++) {
        ch = D_8009CBDC[i];
        for (k = 0; k < 9; k++) {
            if (D_8009C738[k].id == ch) {
                D_8009C738[k].hp = battle.actors[i].hp;
                D_8009C738[k].mp = battle.actors[i].mp;
                break;
            }
        }
    }
    in_row = &scene.in_row;
    if (++*in_row < 8) {
        if (battle_ask_continue())
            r = scene.setup.battles[pick];
        else
            battle.outcome |= 4;
    }
    return r;
}

int battle_wait_state(int a)
{
    if (a >= 0) {
        D_800F39E0 = a;
        D_800F39E4 = 0;
        return 0;
    }
    return D_800F39E0;
}

int battle_should_stop_wait(void)
{
    int r = 0;

    if (D_800F39E0 == 3)
        D_800F39E4 += units.data.speed;
    if (units.data.x1E66 == 2) {
        switch (D_800F3896) {
        case 0:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
        case 0x18:
        case 0x1A:
        case 0x1B:
            r = 1;
        }
    }
    r |= battle_menu_busy();
    r |= (battle.flags & 3) != 0;
    if (D_800F39E4 > 0x4000)
        r = 1;
    return r;
}

#ifdef NON_MATCHING
/* Registers, some statement order. */
void battle_atb_frame(void)
{
    unsigned short pad = field_pad1.held;
    BattleSlot *s;
    int i, atb, inc, need, bar;
    PartyMember *pm;

    battle_queue_run(0);
    units.data.x1EA4 |= 1;
    if (!battle_should_stop_wait()) {
        units.data.x1EA4 &= ~1;
        if (units.data.x1E6E && units.data.x1E6E == units.data.x1E72) {
            if ((pad & 0xC) == 0xC)
                units.data.x1E6A++;
            units.data.x1E6C++;
            units.data.x1E70 += units.data.speed;
            if (units.data.x1E70 > 0x2000) {
                units.data.x1E70 -= 0x2000;
                if (units.data.x1E6C < units.data.x1E6A * 2
                    && (units.data.x1E8C < 0x4000 || units.data.type == 1 || units.data.type == 3))
                    units.data.x1E6E--;
                units.data.x1E6C = 0;
                units.data.x1E6A = 0;
            }
        }
        battle_timer_step();
        for (i = 0; i < 10; i++) {
            s = &units.slots[i];
            if (!((((scene.targets | 0x3F0) & (scene.x15C | 7)) >> i) & 1))
                continue;
            atb = s->atb;
            inc = s->speed;
            if (atb == 0xFFFF)
                continue;
            if (s->x8 & 1)
                inc <<= 2;
            if ((units.data.x1E86 >> i) & 1)
                inc = 0;
            atb += inc;
            if (atb > 0xFFFF)
                atb = 0xFFFF;
            s->atb = atb;
            if (atb != 0xFFFF)
                continue;
            if (i < 3 && !(battle.actors[i].flags4 & 0x10)) {
                if ((units.data.x1E80 >> i) & 1) {
                    battle_request_turn(i, battle_member_command0(i), 0, 0);
                } else {
                    battle_menu_list_add(i);
                    units.data.waiting |= 1 << i;
                }
            } else {
                battle_request_turn(i, -1, 0, 0);
            }
            s->x8 &= ~1;
            D_800F39E0 |= 2;
        }
    }
    battle_store_party_hp();
    for (i = 0; i < 3; i++) {
        pm = &members[i];
        need = units.members[i].limit_bar2;
        bar = pm->limit_bar >> 8;
        if (battle.flags & 8) {
            need = D_800F39E8 * 255 / battle.stage;
            if (need >= 0x100)
                need = 0xFF;
        }
        if (bar < need) {
            bar += 4;
            if (bar > need)
                bar = need;
            if (bar == 0xFF) {
                battle_limit_ready(i);
                battle_queue_push(1, i, 1, 0);
            }
            pm->limit_bar = bar << 8;
        }
    }
    for (i = 0; i < 3; i++)
        members[i].atb = units.slots[i].atb;
    battle_add_won_items();
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle", battle_atb_frame);
#endif

void battle_queue_request(BattleQueue *q)
{
    int kind = q->kind;
    int i;

    for (i = 0; i < 0x40; i++) {
        if (units.data.queue[i].kind == 0xFF) {
            q->serial = units.data.issued[kind];
            units.data.queue[i] = *q;
            units.data.issued[kind]++;
            units.data.last_kind = kind;
            if (q->kind >= 2) {
                battle.actors[q->actor].flags4 &= ~0x20;
                if ((q->command & 0x3F) == 0x13)
                    battle.actors[q->actor].flags4 |= 0x20;
            }
            return;
        }
    }
}

void battle_request(int actor, int kind, int a, int b, int c)
{
    BattleQueue q;

    q.actor = actor;
    q.kind = kind;
    q.command = a;
    q.attack = b;
    q.targets = c;
    battle_queue_request(&q);
}

#ifdef NON_MATCHING
/* Registers, statement order. */
void battle_loop_frame(void)
{
    int escaping = (field_pad1.held & 0xC) == 0xC;
    int stopped = 0;
    short args[2];
    int i, n, pose, critical, v;
    unsigned int status;

    D_800F39E8++;
    if (battle_error >= 0x100) {
        n = D_80062F60++;
        args[1] = battle_error & 0xFF;
        args[0] = D_80062F54;
        battle_show_message(battle_store_text(battle_text((n / 32) % 3 + 0x6E), args) + 0x100);
        return;
    }
    units.data.x1E8C = VIEW(rand_u16, unsigned short (*)(void))();
    battle_queue_run(1);
    for (i = 0; i < 3; i++)
        if (battle.party & (1 << i) && !units.slots[i].speed)
            stopped |= 1 << i;
    if (!battle.outcome && escaping) {
        if (!(scene.x15E & 8) && stopped != battle.party && scene.x174 < 2) {
            if (units.data.x1E72 != units.data.x1E6E && !units.data.x1E6E) {
                battle.outcome |= 4;
                for (i = 2; i >= 0; i--)
                    battle.actors[i].state16 = 0xD;
            }
            units.data.x1E72 = units.data.x1E6E;
        } else {
            battle_show_message(0x36);
        }
    }
    if (units.data.text_time) {
        battle_show_message(units.data.text);
        units.data.text_time--;
    }
    while (D_800F39D8 != D_800F39DC) {
        battle_queue_request(&D_800F3958[D_800F39D8]);
        D_800F39D8 = (D_800F39D8 + 1) & 0xF;
    }
    for (i = 0; i < 3; i++) {
        pose = battle.actors[i].state16;
        critical = members[i].hp * 4 < members[i].max_hp;
        status = scene.places[i].xC;
        if (status & 1) {
            pose = 2;
        } else if (!battle.outcome && !pose) {
            if (critical || status & 0x0E20008C)
                pose = 1;
            if (escaping && !((stopped >> i) & 1))
                pose = 0xD;
        }
        battle.actors[i].x10 = pose;
    }
    for (i = 0; i < 10; i++) {
        v = 0xFF;
        if (scene.places[i].xC & 0x200000) {
            v = units.slots[i].x10[2];
            if (v != 0xFF)
                v -= battle_atb_ticks(i);
            if (v < 0)
                v = 0;
        }
        scene.places[i].x2 = v;
        v = 0xFF;
        if (scene.places[i].xC & 0x2000) {
            v = units.slots[i].x10[3] - battle_atb_ticks(i);
            if (v < 0)
                v = 0;
        }
        scene.places[i].x3 = v;
    }
    for (i = 0; i < 3; i++)
        scene.places[i].x1 = battle.actors[i].x10;
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle", battle_loop_frame);
#endif

void battle_request_turn(actor, kind, a, b)
short actor, kind, a, b;
{
    BattleQueue *r;
    unsigned short *waiting;
    int bit;

    if (D_800F39D8 == ((D_800F39DC + 1) & 0xF))
        return;
    r = &D_800F3958[D_800F39DC];
    r->kind = kind == 0x14 ? 5 : 6;
    r->actor = actor;
    r->command = kind;
    r->attack = a;
    r->targets = b;
    switch (kind) {
    case 4:
    case 8:
    case 0x17:
        battle_pairs_add(actor, a);
    }
    battle_menu_list_remove(battle_actor_to_member(actor));
    waiting = &units.data.waiting;
    bit = 1 << actor;
    *waiting &= ~bit;
    units.data.ready |= bit;
    D_800F39DC = (D_800F39DC + 1) & 0xF;
}

void battle_copy_hp_mp(void)
{
    int i;

    for (i = 0; i < 10; i++) {
        units.slots[i].hp = battle.actors[i].hp;
        units.slots[i].mp = battle.actors[i].mp;
    }
}

int battle_actor_to_member(int a)
{
    int i;

    if (a >= 4 && (units.data.x1E86 >> a) & 1) {
        for (i = 0; i < 3; i++) {
            if (units.members[i].x6 == a) {
                a = i;
                break;
            }
        }
    }
    return a;
}

#ifdef NON_MATCHING
/* Register allocation, one register copy of the bit. */
void battle_update_masks(void)
{
    unsigned short active = 0;
    int covered = 0, x10 = 0, x4000 = 0, dead = 0;
    unsigned int status, flags;
    int i, j, bit, cover, front, targets;
    unsigned short row;

    for (i = 0; i < 10; i++) {
        flags = battle.actors[i].flags4;
        status = battle.actors[i].status;
        bit = 1 << i;
        if (flags & 8)
            active |= bit;
        if (flags & 0x10)
            x10 |= bit;
        if (status & 0x4000)
            x4000 |= bit;
        if (status & 1)
            dead |= bit;
        if (status & 0x80000000) {
            unsigned short *mode = &units.data.mode;

            switch (*mode) {
            case 0:
            case 3:
                dead |= bit;
            }
        }
    }
    front = 0xFFFF;
    units.data.x1E8A = x4000;
    scene.active = active;
    scene.x15C = x10;
    scene.dead = dead;
    for (i = 0; i < 6; i++) {
        bit = 1 << (i + 4);
        if (!(unsigned short)(active & bit))
            continue;
        cover = 0;
        row = battle.actors[i + 4].row;
        battle.actors[i + 4].flags4 &= ~0x841;
        for (j = 0; j < 6; j++)
            if ((active >> (j + 4)) & 1 && battle.actors[j + 4].row < row)
                cover |= scene.formation[j].cover;
        if (scene.formation[i].cover & cover) {
            covered |= bit;
            battle.actors[i + 4].flags4 |= 0x800;
        }
        if (row < front)
            front = row;
    }
    for (j = 0; j < 6; j++)
        if ((active >> (j + 4)) & 1 && battle.actors[j + 4].row != front)
            battle.actors[j + 4].flags4 |= 0x40;
    scene.uncovered = active ^ covered;
    targets = battle.present & ((~dead & 0xF) | ((x10 | active) & 0x3F0));
    scene.active2 = active;
    scene.targets = targets;
    if (units.data.type == 4) {
        targets &= 0x3F0;
        for (j = 0; j < 2; j++)
            if (!(targets & scene.sides[j * 2]))
                break;
        scene.x174 = j;
    }
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle", battle_update_masks);
#endif

void battle_set_answer(int a)
{
    D_800F39EC = a ? 3 : 1;
}

int battle_ask_continue(void)
{
    int r = 0, i;

    D_800F39EC = 0;
    battle.flags |= 2;
    for (i = 0; i < 3; i++)
        battle_queue_push(0, i, 4, 0);
    for (i = 0; i < 4; i++)
        battle_run_actions();
    D_800F3896 = 0x1C;
    VIEW(battle_window_open, void (*)(int, int, int))(-1, -1, 0x1C);
    while (!D_800F39EC)
        battle_run_actions();
    if (D_800F39EC & 2) {
        battle_cait_payout();
        r = 1;
    }
    return r;
}

int battle_ask_stage(void)
{
    int r = 0, i;

    D_800F39EC = 0;
    battle.flags |= 2;
    for (i = 0; i < 3; i++)
        battle_queue_push(0, i, 4, 0);
    for (i = 0; i < 4; i++)
        battle_run_actions();
    D_800F3896 = 9;
    VIEW(battle_window_open, void (*)(int, int, int))(-1, -1, 9);
    while (!D_800F39EC)
        battle_run_actions();
    battle.flags &= ~2;
    for (i = 0; i < 3; i++)
        battle_queue_push(0, i, 6, 0);
    if (D_800F39EC & 2)
        r = 1;
    return r;
}

int battle_menu_busy(void)
{
    int r = 1;

    if (D_80163C7C == 4 || D_80163C7C == 5)
        if (!(D_800F9DA4 & 1))
            r = D_800FAFDC != 0;
    return r;
}

void battle_materia_gain_ap(short a, unsigned short ap)
{
    materia_gain_ap(a, ap);
}

void battle_wait_effects(void)
{
    while (D_800F9DA4 & 2)
        battle_run_action_queue();
}

int battle_model_bone(int actor, int bone)
{
    if (bone != -1)
        D_801518E4[actor].bone[0] = bone;
    return D_801518E4[actor].bone[0];
}

void battle_nothing_4B9C(void)
{
}

void battle_setup_attack(int member)
{
    D_800F39F0[member] = members[member].commands[0];
    D_800F3A04[member] = D_800F39F0[member];
    D_800F3A04[member].id = 1;
    D_800F3A04[member].cursor = units.slots[member].flags1 & 2 ? 0 : 7;
    D_800F3A04[member].targets = units.extra[member].weapon0;
}

int battle_member_command0(int member)
{
    return D_800F39F0[member].id;
}

int battle_member_to_actor(int a)
{
    int b;

    if (a < 3) {
        b = units.members[a].x6;
        if (b >= 4 && (units.data.x1E86 >> b) & 1)
            a = b;
    }
    return a;
}

#ifdef NON_MATCHING
/* Li 0xFF placed after the list address instead of before. */
void battle_menu_list_add(int actor)
{
    unsigned char *p;

    if (battle.outcome)
        return;
    p = D_800E7A48;
    do {
        if (*p == actor)
            return;
        if (*p == 0xFF) {
            *p = actor;
            return;
        }
    } while (++p < D_800E7A48 + 16);
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle", battle_menu_list_add);
#endif

void battle_menu_list_remove(int actor)
{
    unsigned int i;

    for (i = 0; i < 16; i++) {
        if (D_800E7A48[i] == actor) {
            for (; i < 15; i++) {
                D_800E7A48[i] = D_800E7A48[i + 1];
                if (D_800E7A48[i] == 0xFF)
                    return;
            }
            return;
        }
    }
}

#ifdef NON_MATCHING
/* The game re-masks the byte (andi 0xFF) before comparing, result in a1. */
short battle_menu_list_first(void)
{
    int r = -1;
    unsigned char a = D_800E7A48[0];

    if (a != 0xFF)
        r = battle_member_to_actor(a);
    return r;
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle", battle_menu_list_first);
#endif

void battle_menu_list_rotate(void)
{
    int actor = D_800E7A48[0];

    if (actor != 0xFF) {
        battle_menu_list_remove(actor);
        battle_menu_list_add(actor);
    }
}

void battle_limit_ready(int member)
{
    unsigned short *limits;

    if (units.members[member].limit_level == 0xFF)
        return;
    limits = &scene.limits;
    *limits |= 1 << member;
    units.slots[member].x8 |= 1;
    units.slots[member].xE |= 1;
}

void battle_limit_clear(int member)
{
    units.slots[member].x8 &= ~1;
    units.slots[member].xE |= 1;
}

void battle_check_commands(int member, int kind)
{
    unsigned int status;

    if (member >= 3)
        return;
    if (!((units.slots[member].xE >> kind) & 1))
        return;
    status = scene.places[member].x8;
    units.slots[member].xE &= ~(1 << kind);
    switch (kind) {
    case 0:
        battle_setup_commands(member, status);
        break;
    case 1:
        units.slots[member].xE &= ~0x20;
        if (battle_check_spells(member, status, 0, 0x38))
            units.slots[member].xE |= 0x20;
        break;
    case 2:
        units.slots[member].xE &= ~0x40;
        if (battle_check_spells(member, status, 0x38, 0x10))
            units.slots[member].xE |= 0x40;
        break;
    case 3:
        units.slots[member].xE &= ~0x80;
        if (battle_check_spells(member, status, 0x48, 0x18))
            units.slots[member].xE |= 0x80;
        break;
    }
}

int battle_check_spells(int member, unsigned int status, int start, int n)
{
    int none = 1;
    int can_cast = !(status & 0x80);
    int x800 = !(status & 0x800);
    int mp = units.slots[member].mp;
    MemberSpell *list = &members[member].spells[start];

    int i, flags, id, targets, used_up;

    for (i = 0; i < n; i++) {

        flags = 2;
        if (list[i].id != 0xFF) {
            id = list[i].id + start;
            targets = spell_data[id].targets;
            used_up = 0;
            if (id < 0x38) {
                if (targets & 8) {
                    if (!list[i].uses && !list[i].quadra_uses)
                        targets &= 0xF3;
                    if (targets & 8)
                        flags |= 0x10;
                }
                if (list[i].quadra_uses) {
                    flags |= 0x10;
                    targets &= ~8;
                    targets |= 4;
                }
            } else if (id < 0x48 && !list[i].uses) {
                used_up = 1;
            }
            list[i].targets = targets;
            if (list[i].mp <= mp && !used_up && can_cast && (x800 || id == 10)) {
                flags &= ~2;
                none = 0;
            }
        }
        list[i].pad6 = flags;
    }
    return none;
}

void battle_setup_commands(int member, unsigned int status)
{
    int x800 = (status & 0x800) != 0;
    MemberCommand *c = members[member].commands;
    int i, id, flags;

    c[0].pad3 = 0;
    if (((scene.limits >> member) & 1 && !x800) || battle.flags & 8) {
        c[0].id = 0x14;
        c[0].cursor = command_data[0x14].cursor;
        c[0].targets = command_data[0x14].targets;
        c[0].flags = 0;
    } else if (c[0].uses && !x800) {
        c[0].id = D_800F39F0[member].id;
        c[0].cursor = D_800F39F0[member].cursor;
        c[0].targets = D_800F39F0[member].targets;
        c[0].flags = D_800F39F0[member].flags;
    } else {
        c[0].id = D_800F3A04[member].id;
        c[0].cursor = D_800F3A04[member].cursor;
        c[0].targets = D_800F3A04[member].targets;
        c[0].flags = D_800F3A04[member].flags;
    }
    for (i = 1; i < 16; i++) {
        id = c[i].id;
        if (id == 0xFF)
            continue;
        flags = c[i].pad3;
        flags &= 0xED;
        switch (id) {
        case 2:
        case 0x15:
            battle_check_commands(member, 1);
            if (units.slots[member].xE & 0x20)
                flags |= 2;
            break;
        case 3:
        case 0x16:
            battle_check_commands(member, 2);
            if (units.slots[member].xE & 0x40)
                flags |= 2;
            break;
        case 0xD:
            battle_check_commands(member, 3);
            if (units.slots[member].xE & 0x80)
                flags |= 2;
            break;
        case 4:
        case 0x17:
            if (D_800F9DA0 & 0x20)
                flags |= 2;
            break;
        case 5:
        case 0x11:
            if (!c[i].uses)
                c[i].cursor = 7;
            break;
        }
        if (x800) {
            switch (id) {
            case 2:
            case 4:
            case 0x15:
            case 0x17:
                break;
            default:
                flags |= 2;
            }
        }
        if (c[i].targets & 8 && !c[i].uses)
            c[i].targets &= 0xF3;
        if ((c[i].targets & 0xC) == 0xC)
            flags |= 0x10;
        c[i].pad3 = flags;
    }
}

void battle_add_eskill_entry(int member, int id)
{
    MemberSpell *s = &members[member].spells[id];

    s->pad6 = 2;
    s->targets = spell_data[id].targets;
    s->mp = spell_data[id].mp;
    s->id = id - 0x48;
}

void battle_pairs_clear(void)
{
    int i;

    for (i = 0; i < 16; i++) {
        D_800F3A40[i].a = -1;
        D_800F3A40[i].b = -1;
    }
}

void battle_pairs_remove(short a, short b)
{
    int i;

    for (i = 0; i < 16; i++) {
        if (D_800F3A40[i].a == a && D_800F3A40[i].b == b) {
            D_800F3A40[i].a = -1;
            D_800F3A40[i].b = -1;
            return;
        }
    }
}

void battle_pairs_add(int a, int b)
{
    int i;

    for (i = 0; i < 16; i++) {
        if (D_800F3A40[i].b == -1) {
            D_800F3A40[i].a = a;
            D_800F3A40[i].b = b;
            return;
        }
    }
}

void battle_pairs_flush(short a)
{
    int i;

    for (i = 0; i < 16; i++) {
        short b = D_800F3A40[i].b;

        if (b != -1 && D_800F3A40[i].a == a) {
            D_800F3A20[D_800F3A1C++] = b;
            D_800F3A1C &= 0xF;
            D_800F3A40[i].a = -1;
            D_800F3A40[i].b = -1;
        }
    }
}

#ifdef NON_MATCHING
/* One register more (the item id kept in a third register); logic the same. */
void battle_add_won_items(void)
{
    BattleItem *it;
    int i, free, rows;

    while (D_800F3A1C != D_800F3A18) {
        short id = D_800F3A20[D_800F3A18++];

        free = -1;
        if (id < 0x180) {
            rows = 0;
            for (i = 0; i < 320; i++) {
                it = &battle_items[i];
                if (it->id == id) {
                    if (it->count < 99)
                        it->count++;
                    break;
                }
                if (it->id == 0xFFFF && free == -1)
                    free = i;
            }
            if (i == 320 && free != -1) {
                it = &battle_items[free];
                it->count = 1;
                it->kind = 3;
                it->id = id;
                if (id < 0x80) {
                    it->kind = item_table[id].pad0C[0];
                    it->targets = item_table[id].usable;
                } else if (id < 0x100) {
                    it->kind = weapon_table[id - 0x80].pad0[0];
                    it->targets = weapon_table[id - 0x80].usable;
                } else if (id < 0x120) {
                    it->targets = armor_table[id - 0x100].usable;
                } else if (id < 0x140) {
                    it->targets = accessory_table[id - 0x120].usable;
                }
                it->targets &= 0xB;
                rows = (free + 1) / 2;
            }
            D_80166F75 = 0xFF;
            if (battle_items_rows < rows)
                battle_items_rows = rows;
        }
        D_800F3A18 &= 0xF;
    }
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle", battle_add_won_items);
#endif

int battle_random_item(void)
{
    unsigned short ids[320];
    int n, i, id, ret, item, targets;

    ret = 0xFFFF;
    n = 0;
    for (i = 0; i < 320; i++) {
        item = battle_items[i].id;
        targets = battle_items[i].targets;
        if (item != 0xFFFF && !(targets & 9))
            ids[n++] = item;
    }
    if (!n)
        return ret;
    id = ids[VIEW(rand_below, int (*)(int))(n)];
    if (id >= 0x80 && id < 0x100) {
        battle_queue_push(0, 0, 0x10, id);
        ret = id;
    }
    return ret;
}

int battle_random_command(int actor)
{
    static const unsigned char D_800A0278[] = {5, 6, 8, 9, 10, 11, 12};

    return D_800A0278[VIEW(rand_below, int (*)(int))(7)];
}

int battle_random_magic(int actor)
{
    return VIEW(rand_below, int (*)(int))(0x36);
}

int battle_random_summon(int actor)
{
    return VIEW(rand_below, int (*)(int))(16) + 0x38;
}

int battle_resolve_command(int actor, int kind, int id, int *out)
{
    static int (*const random[])(int) = {battle_random_command, battle_random_magic, battle_random_summon};
    static const unsigned char kinds[] = {2, 0xFF, 1, 0x86};
    int targets;

    out[0] = kinds[kind];
    out[1] = -1;
    targets = 3;
    if (out[0] != 1) {
        out[1] = id;
        if (id >= 0xFD)
            out[1] = random[id - 0xFD](actor);
        if (out[0] == 2) {
            targets = spell_data[out[1]].targets;
            if (out[1] >= 0x38) {
                out[0] = 3;
                out[1] -= 0x38;
            }
        } else {
            out[0] = out[1];
            out[1] = -1;
            targets = command_data[out[0]].targets;
        }
    }
    return targets;
}

#ifdef NON_MATCHING
/* Register allocation: the game keeps mode*3+1 and the slot's member*12 differently (one spill fewer). */
void battle_support_procs(int member, int mode)
{
    MemberSupport *s;
    int out[2];
    int i, j, chance, all, targets, first;

    if (mode && battle.actors[member].status & 0x82804C44)
        return;
    if (member >= 3 || battle.actors[member].flags4 & 0x10)
        return;
    first = mode * 3 + 1;
    for (i = 0; i < 8; i++) {
        s = &members[member].support[i];
        for (j = 0; j < 3; j++) {
            if (s->kind != first + j)
                continue;
            chance = s->param;
            if (!chance)
                continue;
            if (!mode) {
                chance = 100;
                s->param--;
            }
            if (VIEW(rand_below, int (*)(int))(100) >= chance)
                continue;
            if (battle_resolve_command(member, j, s->value, out) & 2)
                targets = battle.actors[member].x1A;
            else
                targets = 1 << member;
            switch (mode) {
            case 0:
                all = 0;
                targets &= 0xF;
                break;
            case 1:
                all = 1;
                units.slots[member].flags1 |= 4;
                targets = 0;
                break;
            case 2:
                all = 1;
                break;
            }
            battle_request(member, all, out[0], out[1], targets);
        }
    }
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle", battle_support_procs);
#endif

#ifdef NON_MATCHING
/* The FF end test: the game branches straight to the return, GCC emits move+j; hi/lo registers swapped. */
int battle_fill_text(unsigned char *dst, unsigned char *src, unsigned short *args)
{
    unsigned char c, hi;
    unsigned int lo;
    int n;

    n = 0;
    while (1) {
        c = *src++;
        n++;
        *dst++ = c;
        if (c == 0xFF)
            return n;
        if (c == 0xF9) {
            *dst++ = *src++;
            n++;
            continue;
        }
        if (c >= 0xEA && c < 0xF2) {
            hi = *src++;
            lo = *src++;
            if (hi == 0xFF && lo == 0xFF) {
                lo = *args++;
                hi = lo >> 8;
            }
            *dst++ = hi;
            *dst++ = lo;
            n += 2;
        }
    }
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle", battle_fill_text);
#endif

int battle_store_text(unsigned char *src, unsigned short *args)
{
    unsigned char text[256];
    int n, i, id;

    n = battle_fill_text(text, src, args);
    if (D_800F4300 + n > 0x800)
        D_800F4300 = 0;
    id = D_800F4304++;
    D_800F4280[id] = D_800F4300;
    D_800F4304 &= 0x3F;
    for (i = 0; i < n; i++)
        D_800F3A80[D_800F4300 + i] = text[i];
    D_800F4300 += n;
    return id;
}

unsigned char *battle_text_entry(int i)
{
    return D_800F3A80 + D_800F4280[i];
}

unsigned char *battle_ai_script(unsigned char *ai, int off, int slot)
{
    unsigned char *script;

    script = 0;
    if (off != -1) {
        off = ((unsigned short *)ai)[off];
        if (off != 0xFFFF) {
            ai += off & 0xFFFE;
            off = ((unsigned short *)ai)[slot];
            if (off != 0xFFFF)
                script = ai + off;
        }
    }
    return script;
}

void battle_run_ai_section(int actor, int slot, int a)
{
    struct {
        unsigned char x13, x10, x11, pad3[2];
    } was[10];
    unsigned char *script;
    int i, id;

    script = 0;
    id = -1;
    units.data.setup_slots |= 1 << slot;
    if (actor >= 4)
        script = battle_ai_script(units.data.enemy_ai, scene.formation[actor - 4].id, slot);
    else if (actor < 3) {
        id = scene.places[actor].id;
        if (id != -1 && D_800E7A58[id] != 0xFF)
            id = D_800E7A58[id];
        script = battle_ai_script(D_80082884, id, slot);
    }
    if (!script)
        return;
    for (i = 0; i < 10; i++) {
        was[i].x13 = battle.actors[i].x13;
        was[i].x10 = battle.actors[i].x10;
        was[i].x11 = battle.actors[i].x11;
    }
    VIEW_ARGS(battle_ai_setup_masks, void (*)(int, int))(actor, a);
    battle_run_ai_script(actor, script, id);
    for (i = 0; i < 10; i++) {
        if (was[i].x13 != battle.actors[i].x13)
            battle_queue_action(i, 4, battle.actors[i].x13, 0x10);
        if (was[i].x11 != battle.actors[i].x11)
            battle_retarget_records(i, was[i].x11, battle.actors[i].x11, 0);
    }
}

void battle_run_setup_ai(void)
{
    unsigned char *script;
    int i;

    VIEW_ARGS(battle_ai_setup_masks, void (*)(int, int))(-1, 0);
    for (i = 0; i < 8; i++) {
        if (units.data.setup_slots >> i & 1) {
            units.data.setup_slots &= ~(1 << i);
            script = battle_ai_script(units.data.setup_ai, battle.id & 3, i);
            if (script)
                battle_run_ai_script(3, script, -1);
        }
    }
}

void battle_actor_hit(int attacker, int actor, int again)
{
    int queued;
    int acted;

    acted = 0;
    if (actor >= 4 && !(units.slots[actor].flags1 & 0x20)) {
        units.slots[actor].flags1 |= 0x20;
        if (attacker < 3)
            units.members[attacker].kills++;
    }
    if (!(battle.actors[actor].flags4 & 0x2000)) {
        queued = units.data.issued[0];
        battle.actors[actor].flags4 |= 0x2000;
        if (attacker >= 4)
            battle_support_procs(actor, 0);
        if (attacker != actor)
            battle.actors[actor].x1A = 1 << attacker;
        else
            battle.actors[actor].x1A = 0;
        battle_run_ai_section(actor, 3, 0);
        if (units.data.issued[0] != queued || again) {
            if (!(battle.actors[actor].flags4 & 0x1000)) {
                battle.xE = 1 << actor;
                VIEW(battle_ai_queue_attack, void (*)(int, int, int))(actor, 0x25, 0);
            }
            acted = 1;
        }
    }
    if (battle.actors[actor].flags4 & 0x1000)
        acted = 1;
    if (acted && !again)
        battle_clear_record_flag(actor);
}

void battle_set_ai_character(int i, int v)
{
    D_800E7A58[i] = v;
}

int battle_take_item(int i)
{
    int id;

    id = 0xFFFF;
    if (battle_items[i].count) {
        battle_items[i].count--;
        id = battle_items[i].id;
        if (!battle_items[i].count) {
            battle_items[i].id = 0xFFFF;
            battle_items[i].targets = 0xA;
        }
        D_80166F75 = 0xFF;
    }
    return id;
}

void battle_clear_atb(int a)
{
    int i;

    i = battle_actor_to_member(a);
    units.slots[i].atb = 0;
    units.data.ready &= ~(1 << i);
}

void battle_leave_menu(int a)
{
    battle_menu_list_remove(a);
}

void battle_empty_limit(int member)
{
    if (member >= 3)
        return;
    battle_limit_clear(member);
    members[member].limit_bar = 0;
    scene.limits &= ~(1 << member);
}

void battle_cancel_wait(int actor)
{
    battle_menu_list_remove(actor);
    if (!(units.data.waiting >> actor & 1))
        return;
    if (units.slots[actor].atb == 0xFFFF)
        battle_menu_list_add(actor);
    else
        units.data.waiting &= ~(1 << actor);
}

void battle_reset_turn(int actor, int a)
{
    battle_clear_atb(actor);
    VIEW_ARGS(battle_empty_limit, void (*)(int, int))(actor, a);
    battle_menu_list_remove(actor);
    units.data.waiting &= ~(1 << actor);
    units.data.x1E80 &= ~(1 << actor);
}

void battle_gain_item(int a, short b)
{
    battle_pairs_add(10, b);
}

void battle_drop_turn(int actor)
{
    battle_clear_atb(actor);
    battle_menu_list_remove(actor);
    units.data.waiting &= ~(1 << actor);
}

void battle_set_wait_state(int a, int b)
{
    battle_wait_state(b);
}

void battle_hold_turn(int actor)
{
    battle_menu_list_remove(actor);
    units.data.x1E80 |= 1 << actor;
    if (units.data.waiting >> actor & 1)
        VIEW(battle_request_turn, void (*)(short, short, int, int))(actor, battle_member_command0(actor), 0, 0);
}

void battle_release_turn(int actor)
{
    units.data.x1E80 &= ~(1 << actor);
}

void battle_hold_atb(int actor, int on)
{
    if (on) {
        battle_reset_turn(actor, on);
        units.data.x1E86 |= 1 << actor;
    } else {
        units.data.x1E86 &= ~(1 << actor);
        if (units.data.waiting >> actor & 1) {
            battle_menu_list_remove(actor);
            VIEW(battle_request_turn, void (*)(short, short, int, int))(actor, -1, 0, 0);
        }
    }
}

void battle_take_random_item(int actor)
{
    unsigned short id;
    int n, i;

    n = 0;
    id = 0xFFFF;
    for (i = 0; i < 320; i++) {
        if (battle_items[i].id != 0xFFFF && !(battle_items[i].targets & 1))
            n++;
    }
    if (!n)
        return;
    n = units.data.x1E8C % n;
    for (i = 0; i < 320; i++) {
        if (battle_items[i].id != 0xFFFF && !(battle_items[i].targets & 1) && --n < 0) {
            id = battle_take_item(i);
            break;
        }
    }
    if (id != 0xFFFF)
        battle_queue_push(1, actor, 2, id);
}

void battle_slot_flags_or(int actor, int bits)
{
    units.slots[actor].xE |= bits;
}

/* A handler of the table at 0x800E7A64: (actor, the handler's argument). */
void battle_eskill_learned(int actor, int id)
{
    battle_add_eskill_entry(actor, id);
    units.slots[actor].xE |= 9;
}

void battle_clear_enemy_bits(void)
{
    units.data.x1E80 &= 0xFC0F;
    units.data.x1E86 &= 0xFC0F;
    units.data.waiting &= 0xFC0F;
    units.data.ready &= 0xFC0F;
}

void battle_member_turns(void)
{
    int i;

    for (i = 0; i < 3; i++) {
        if (!(units.data.x1E80 >> i & 1) && units.data.ready >> i & 1) {
            units.data.ready &= ~(1 << i);
            units.data.waiting |= 1 << i;
        }
    }
}

void battle_use_item(int unused, int id)
{
    int i;

    for (i = 0; i < 320; i++) {
        if (battle_items[i].id == id) {
            if (!(battle_items[i].targets & 9))
                battle_take_item(i);
            return;
        }
    }
}

void battle_queue1_none(void)
{
}

void battle_member_text(int member)
{
    short args[1];
    int id;

    id = scene.places[member].id;
    args[0] = id;
    units.data.text = battle_store_text(battle_text(0x26), args) + 0x100;
    units.data.text_time = 0xF;
}

void battle_set_x52(int actor, int v)
{
    battle_queue_push(2, actor, 0x14, v);
    battle.actors[actor].x52 = v;
}

void battle_clear_status(int actor, int i)
{
    unsigned int bit;

    bit = 1 << D_800A04D0[i];
    battle.actors[actor].status &= ~bit;
}

void battle_death_sentence_ends(int actor)
{
    battle_request(actor, 3, 2, 0x36, 0);
}

void battle_slow_numb_ends(int actor)
{
    if (battle.actors[actor].status & 0x2000)
        battle.actors[actor].status = (battle.actors[actor].status & ~0x2000) | 0x4000;
}

void battle_poison_tick(int actor)
{
    if (battle.actors[actor].status & 8) {
        units.slots[actor].x10[6] = 10;
        battle_request(actor, 3, 0x23, 0, 0);
    }
}

void battle_timer_none(void)
{
}

void battle_queue2_none_10(void)
{
}

void battle_clear_limit(int member)
{
    if (member >= 3)
        return;
    units.members[member].limit_bar2 = 0;
    units.members[member].limit_bar = 0;
    battle_queue_push(0, member, 1, 0);
}

void battle_pass_eskill(int actor, int v)
{
    battle_queue_push(0, actor, 0xD, v);
}

void battle_remove_members(int unused, int mask)
{
    int i, j, bit;

    for (i = 0; i < 3; i++) {
        bit = 1 << i;
        if (!(mask & bit))
            continue;
        battle.present &= ~bit;
        battle.party &= ~bit;
        D_8009CBDC[i] = 0xFF;
        scene.places[i].id = -1;
        battle.actors[i].present = -1;
        battle.actors[i].xC = 0xFF;
        battle.actors[i].status = 0;
        battle.actors[i].flags4 = 0;
        units.slots[i].x6 = 0;
        for (j = 15; j >= 0; j--)
            units.slots[i].x10[j] = 0;
        for (j = 0; j < 64; j++) {
            if (units.data.queue[j].actor == i)
                units.data.queue[j].actor = -1;
        }
        battle_set_atb_speed(i);
        battle_pairs_flush(i);
        battle_queue_push(0, i, 2, 0);
    }
}

void battle_text_53(int actor, short v)
{
    unsigned short args[1];

    args[0] = v;
    battle_show_text(actor, 0x53, 1, args);
}

void battle_pass_slot_flags(int actor, int v)
{
    battle_queue_push(0, actor, 0xC, v);
}

void battle_slot_flag40(int actor)
{
    units.slots[actor].flags1 |= 0x40;
}

void battle_spell_effect(int actor, int spell)
{
    battle_queue_own_action(actor, 0x34, 2, spell_data[spell].xD, 0, 9, battle.actors[actor].status);
}

void battle_store_max_hp_mp(int member, int from_actor)
{
    if (member >= 3)
        return;
    if (from_actor) {
        members[member].max_hp = battle.actors[member].max_hp;
        members[member].max_mp = battle.actors[member].max_mp;
    } else {
        members[member].max_hp = units.members[member].max_hp;
        members[member].max_mp = units.members[member].max_mp;
    }
}

void battle_queue2_none_19(void)
{
}

int battle_queue_next(int i)
{
    return (i + 1) & 0x7F;
}

void battle_clear_queues(void)
{
    int i, j;

    for (i = 0; i < 3; i++) {
        for (j = 127; j >= 0; j--)
            D_800F4308[i][j].actor = 0xFF;
        D_800F4908[i] = 0;
        D_800F4914[i] = 0;
    }
}

void battle_queue_push(int q, int actor, int kind, int value)
{
    QueueEntry *e;
    int i;

    i = D_800F4914[q];
    e = &D_800F4308[q][i];
    if (e->actor == 0xFF) {
        e->value = value;
        e->kind = kind;
        e->actor = actor;
        D_800F4914[q] = battle_queue_next(i);
    }
}

#ifdef NON_MATCHING
/* GCC hoists &D_800F4908[q] and &D_800E7B1C[q] out of the loop; the game indexes them each time. */
void battle_queue_run(int q)
{
    QueueEntry *e;
    int i;

    i = D_800F4908[q];
    e = &D_800F4308[q][i];
    while (e->actor != 0xFF) {
        D_800E7B1C[q][e->kind](e->actor, e->value);
        e->actor = 0xFF;
        i = battle_queue_next(i);
        e = &D_800F4308[q][i];
        D_800F4908[q] = i;
    }
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle", battle_queue_run);
#endif

void battle_cmd_magic(void)
{
    D_80063014->attack = D_80063014->choice;
}

void battle_cmd_summon(void)
{
    D_80063014->attack = D_80063014->choice + 0x38;
}

void battle_cmd_item(void)
{
    D_80063014->attack = D_80063014->choice;
    D_80063014->x24 = D_80063014->choice;
    battle_pairs_remove(D_80063014->attacker, D_80063014->attack);
    if (D_80063014->targets & 0xF)
        D_80063014->script = 0x20;
    else
        D_80063014->script = 0x21;
}

void battle_cmd_throw(void)
{
    int weapon;

    if (D_80063014->choice == 0xFFFF)
        D_80063014->choice = battle_random_item() & 0xFFFF;
    if (D_80063014->choice != 0xFFFF) {
        D_80063014->attack = D_80063014->choice;
        D_80063014->x98 = D_80063014->choice;
        D_80063014->x24 = D_80063014->choice - 0x80;
        battle_pairs_remove(D_80063014->attacker, D_80063014->attack);
        D_80063014->power = 0x10;
        weapon = D_80063014->x24;
        D_80063014->xD8 = weapon_table[weapon].power + members[D_80063014->attacker].primary[0];
        D_80063014->x68 = weapon_table[weapon].pad24[3];
    } else
        D_80063014->script = -1;
}

void battle_cmd_coin(void)
{
    int top, n, i, bits, gil;

    gil = D_80063014->choice * 10;
    if (D_80063014->choice == 0xFFFF) {
        top = 0;
        n = 0;
        bits = scene.active & 0x3F0;
        for (i = 4; i < 10; i++) {
            if (bits >> i & 1) {
                if (top < battle.actors[i].hp)
                    top = battle.actors[i].hp;
                n++;
            }
        }
        if (top > 10000)
            top = 10000;
        gil = top * n * 10;
    }
    if (gil > 600000)
        gil = 600000;
    if (!(D_80063014->flags & 0x400000)) {
        if (save_gil.gil < gil)
            gil = save_gil.gil;
        save_gil.gil -= gil;
    }
    D_80063014->choice = gil / 10;
    D_80063014->power = gil / 10;
    D_80063014->x98 = D_80063014->choice;
}

void battle_cmd_eskill(void)
{
    D_80063014->attack = D_80063014->choice + 0x48;
}

void battle_cmd_change(void)
{
    D_80063014->script = -1;
    if (!battle_type_normal())
        return;
    D_80063014->script = battle.actors[D_80063014->attacker].flags4 & 0x40 ? 3 : 4;
    battle.actors[D_80063014->attacker].flags4 ^= 0x40;
}

void battle_cmd_defend(void)
{
}

void battle_cmd_limit(void)
{
    BattleCalc *a;
    int actor, choice;

    a = D_80063014;
    actor = a->attacker;
    if (actor >= 4) {
        battle_set_error(0x25);
        return;
    }
    choice = a->choice;
    a->attack = choice;
    if (choice < 0x60) {
        a->attack = choice + 0x80;
        units.members[actor].limit_bar = 0;
        units.members[actor].uses++;
        if (!(battle.flags & 8))
            battle_queue_push(2, actor, 0x11, 0);
    }
}

void battle_enemy_attack(void)
{
    D_80063014->attack = units.data.attack_ids[D_80063014->choice];
    if (D_80063014->command == 0x20) {
        unsigned short starts[5] = {0, 0x38, 0x48, 0x60, 0x100};
        unsigned char kinds[4] = {2, 3, 0xD, 0x14};
        unsigned int i;

        for (i = 0; i < 4; i++) {
            if (D_80063014->attack < starts[i + 1]) {
                D_80063014->kind = kinds[i];
                D_80063014->x98 = D_80063014->attack - starts[i];
                return;
            }
        }
    }
}

void battle_manipulate_setup(void)
{
    D_80063014->x80[0] = 0x400000;
    D_80063014->xE4 = 0x59;
}

void battle_cmd_text(void)
{
    battle_show_text_all(D_80063014->choice);
}

void battle_resolve_targets_op(void)
{
    battle_resolve_targets();
}

void battle_target_self(void)
{
    D_80063014->x50 = 0;
    D_80063014->targets = 1 << D_80063014->attacker;
}

#ifdef NON_MATCHING
/* Block placement (GCC orders some branches differently), the sub_800B11B4 result register; standalone 153 lines
 * (the 0x800A02A0 table is then twice). */
void battle_attack_setup(void)
{
    static const unsigned char scripts[32] = {
        0xFF, 0xFF, 0x3C, 0x3D, 0x3E, 0x3F, 0x40, 0x41, 0x42, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
        0x40, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x43, 0x48, 0x44, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    };
    BattleAttack *rec;
    MemberSpell *spell;
    EnemyRec *enemy;
    unsigned char *limits;
    int camera, special, character, id, n, i, j, v;

    camera = 0xFFFF;
    rec = 0;
    special = 0;
    D_80063014->mp_cost = -1;
    if (D_80063014->kind == 0x20) {
        i = battle_attack_index(D_80063014->attack);
        rec = (BattleAttack *)&units.data.attacks[i];
        D_80063014->x98 = i;
    } else if (D_80063014->attack < 0x80) {
        rec = &spell_data[D_80063014->attack];
        if (D_80063014->attack >= 0x60) {
            if (scripts[D_80063014->attack - 0x60] != 0xFF)
                D_80063014->script = scripts[D_80063014->attack - 0x60];
            D_80063014->index = -1;
        }
    } else if (D_80063014->attacker < 3) {
        character = scene.places[D_80063014->attacker].id;
        limits = members[D_80063014->attacker].limits;
        for (i = 0; i < 3; i++) {
            id = limits[i];
            if (id + 0x80 == D_80063014->attack) {
                n = 0;
                for (j = 0; j < 12; j++) {
                    v = limit_id(character, j);
                    if (v == 0x7F)
                        continue;
                    if (v == id)
                        break;
                    n++;
                }
                rec = (BattleAttack *)(limits + 8) + i; /* the limits' records follow their ids */
                D_80063014->script = n + 0x3C;
                break;
            }
        }
    }
    if (!rec)
        goto fail;
    if (D_80063014->command == 2 && D_80063014->attack == 0x36)
        special = 1;
    if (D_80063014->index != -1 && !(D_80063014->flags & 0x400000)) {
        spell = &members[D_80063014->attacker].spells[D_80063014->index];
        D_80063014->mp_cost = spell->mp;
        if (spell->quadra_uses && spell->quadra) {
            spell->quadra_uses--;
            battle_set_quadra(spell->quadra);
            battle_queue_push(2, D_80063014->attacker, 0x15, 6);
        } else if (D_80063014->kind == 3) {
            if (spell->uses) {
                if (spell->uses != 0xFF) {
                    spell->uses--;
                    battle_queue_push(2, D_80063014->attacker, 0x15, 4);
                }
            } else
                D_80063014->xDC = 0x79;
        } else if (D_80063014->flags & 0x200) {
            if (spell->uses) {
                if (spell->uses != 0xFF) {
                    spell->uses--;
                    battle_queue_push(2, D_80063014->attacker, 0x15, 2);
                }
            } else if (rec->targets & 8)
                D_80063014->flags |= 0x100000;
        }
        if (units.data.cur.kind >= 5 && !(D_80063014->flags & 0x400000))
            D_80063014->xF0 = spell->flags;
    }
    if (special)
        D_80063014->script = 0x34;
    else if (D_80063014->attacker >= 4) {
        enemy = (EnemyRec *)&units.data.enemies[D_80063014->x8];
        for (i = 0; i < 16; i++) {
            if (D_80063014->attack == enemy->attacks[i]) {
                D_80063014->script = enemy->animations[i];
                camera = enemy->cameras[i];
                break;
            }
        }
        if (i == 16) {
        fail:
            battle_set_error(0x20);
            return;
        }
    }
    if (D_80063014->mp_cost < 0)
        D_80063014->mp_cost = rec->mp;
    if (units.data.cur.kind == 3 || D_80063014->flags & 0x400000)
        D_80063014->mp_cost = 0;
    D_80063014->x3C = rec->x0;
    D_80063014->formula = rec->xE;
    D_80063014->x44 = rec->x18 == 0xFFFF ? 0 : rec->x18;
    D_80063014->power = rec->xF;
    D_80063014->xCC = rec->x2;
    battle_set_x50(rec->targets);
    if (D_80063014->kind == 0x14)
        camera = rec->camera[battle.flags >> 3 & 1];
    if (camera == 0xFFFF) {
        D_80063014->x60 = rec->camera[0];
        D_80063014->x64 = rec->camera[1];
    } else {
        D_80063014->x60 = camera;
        D_80063014->x64 = camera;
    }
    if (rec->x1 != 0xFF)
        D_80063014->x68 = rec->x1;
    D_80063014->x24 = rec->xD;
    D_80063014->x6C = rec->x1A;
    D_80063014->x54[0] = rec->x6;
    D_80063014->x54[1] = rec->x6;
    D_80063014->x54[2] = rec->x6;
    if (!(D_80063014->x6C & 4) && battle.actors[D_80063014->attacker].status & 0x4000000)
        D_80063014->x3C >>= 1;
    battle_set_x80(rec->x11, rec->x14);
    if (special)
        battle.actors[D_80063014->attacker].status &= ~0x200000;
    battle_set_special(rec->x12, rec->x13);
}
#else
/* The asm reads its limit script table (the C's static `scripts`, indexed from 0x60) as splat named the address:
 * from the jump table before, which battle_setup_commands's C now emits without a name. */
__asm__(".set jtbl_800A0220, 0x800A0220");
static const unsigned char D_800A02A0[32] = {
    0xFF, 0xFF, 0x3C, 0x3D, 0x3E, 0x3F, 0x40, 0x41, 0x42, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0x40, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x43, 0x48, 0x44, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
};
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle", battle_attack_setup);
#endif

void battle_item_setup(void)
{
    ItemRecord *item;

    D_80063014->x3C = 0xFF;
    item = (ItemRecord *)&item_table[D_80063014->attack];
    D_80063014->formula = item->xE;
    D_80063014->power = item->xF;
    if (item->x18 != 0xFFFF)
        D_80063014->x44 = item->x18;
    D_80063014->x60 = item->x8;
    D_80063014->x64 = item->x8;
    D_80063014->x24 = item->xD;
    D_80063014->x6C = item->x1A;
    battle_set_x50(item->xC);
    battle_set_x80(item->x11, item->x14);
    battle_set_special(item->x12, item->x13);
}

void battle_physical_setup(void)
{
    BattleExtra *e;
    int i;

    D_80063014->power = 0x10;
    if (D_80063014->attacker < 3) {
        e = &units.extra[D_80063014->attacker];
        D_80063014->x24 = e->weapon1;
        D_80063014->formula = e->weapon2;
        D_80063014->x3C = e->hit;
        D_80063014->x68 = e->crit;
        D_80063014->x44 = e->elements;
        battle_set_x80(5, e->statuses);
        if (D_80063014->x60 == 0xFFFF)
            D_80063014->x60 = e->x10;
        if (D_80063014->x64 == 0xFFFF)
            D_80063014->x64 = e->x10;
        D_80063014->x6C = e->x12;
        battle_set_x50(e->weapon0);
        for (i = 0; i < 3; i++)
            D_80063014->x54[i] = (short)e->x8[i];
        D_80063014->x44 |= members[D_80063014->attacker].elements[0];
    }
    if (battle.actors[D_80063014->attacker].status & 0x4000000)
        D_80063014->x3C >>= 1;
    if (battle.actors[D_80063014->attacker].status & 0x800) {
        D_80063014->x54[0] = 0x16B;
        D_80063014->x54[1] = 0x16C;
        D_80063014->x54[2] = 5;
        D_80063014->x68 = 0;
    }
    if (units.slots[D_80063014->attacker].hp == 0x1E61) {
        D_80063014->x44 = 0;
        D_80063014->x80[0] = 0;
        D_80063014->x80[1] = 0;
        D_80063014->x80[2] = 0;
    }
}

void battle_queue_self_action(void)
{
    BattleAction *r;
    BattleHit *r2;

    if (D_80063014->script < 0)
        return;
    r = battle_new_action();
    r->attacker = D_80063014->attacker;
    r->kind = D_80063014->x1C;
    r->script = D_80063014->script;
    r->command = D_80063014->kind;
    r->effect = D_80063014->x24;
    r->camera = D_80063014->x60;
    r->x4 = 0;
    r2 = battle_new_record();
    r2->actor = D_80063014->attacker;
    r2->x1 = D_80063014->attacker;
    r2->x2 = 0;
    r2->flags = 0;
    battle_end_records();
}

void battle_four_hits(void)
{
    D_80063014->xB4 = 4;
}

void battle_run_target_ai(void)
{
    int i;

    for (i = 0; i < 10; i++) {
        if (D_80063014->targets >> i & 1)
            battle_run_ai_section(i, D_80063014->choice, 0);
    }
}

void battle_two_hits(void)
{
    D_80063014->xB4 = 2;
}

void battle_poison_setup(void)
{
    D_80063014->x44 = 0x10;
    D_80063014->power = 1;
    D_80063014->x50 = 0;
    if (!(scene.targets >> D_80063014->attacker & 1))
        D_80063014->script = -1;
}

void battle_take_over(void)
{
    if (D_80063014->attacker < 3) {
        D_80063014->script = -1;
        return;
    }
    D_80063014->command = 1;
    D_80063014->x50 = 0;
    D_80063014->targets = VIEW(battle_random_bit, unsigned int (*)(unsigned short))(D_80063014->targets) & 0xFFFF;
    D_80063014->attacker = highest_bit(D_80063014->targets);
    D_80063014->script = 0x2F;
}

void battle_sense(void)
{
    int found[10];
    int ids[3];
    unsigned short args[4];
    int flag;
    int targets;
    int i, j, id, count, total, wait, text;

    flag = 0x20;
    total = 0;
    count = 0;
    targets = D_80063014->targets;
    for (i = 0; i < 3; i++)
        ids[i] = -1;
    for (i = 0; i < 10; i++) {
        if (targets >> i & 1 && battle.actors[i].max_hp >= 30000)
            targets &= ~(1 << i);
    }
    if (!targets) {
        battle_show_text(D_80063014->attacker, 0x76, flag, args);
        return;
    }
    for (i = 0; i < 10; i++) {
        found[i] = 0;
        if (!(targets >> i & 1))
            continue;
        id = battle.actors[i].id;
        for (j = 0; j < 3; j++) {
            if (id == ids[j])
                break;
        }
        if (j == 3) {
            for (j = 0; j < 3; j++) {
                if (ids[j] == -1) {
                    ids[j] = id;
                    break;
                }
            }
            for (j = 0; j < 16; j++) {
                if (battle_first_affinity(i, 1 << j, 0) < 3) {
                    found[i] |= 1 << j;
                    total++;
                }
            }
        }
        count++;
    }
    wait = count >= 2 ? 0x5A : 0x3C;
    if (count * 2 + total)
        wait /= count * 2 + total;
    if (wait < 4)
        wait = 4;
    for (i = 0; i < 10; i++) {
        if (!(targets >> i & 1))
            continue;
        battle_queue_push(2, i, 0x16, 0);
        args[0] = i;
        args[1] = 0xFFFF;
        if (units.slots[i].xF != 0xFF)
            args[1] = units.slots[i].xF;
        args[2] = battle.actors[i].level;
        battle_show_text(D_80063014->attacker, 0x74, flag, args);
        battle_set_last_action(wait, 0x2D7);
        args[0] = battle.actors[i].hp;
        args[1] = battle.actors[i].max_hp;
        args[2] = battle.actors[i].mp;
        args[3] = battle.actors[i].max_mp;
        if (battle.actors[i].max_mp)
            text = 0x75;
        else
            text = 0x72;
        battle_show_text(D_80063014->attacker, text, 1, args);
        battle_set_last_action(wait, 0);
        for (j = 0; j < 16; j++) {
            if (found[i] >> j & 1) {
                args[0] = j + 0x5D;
                battle_show_text(D_80063014->attacker, 0x6D, 1, args);
                battle_set_last_action(wait, 0);
            }
        }
        flag = 1;
    }
}

void battle_mimic(void)
{
    short args[2];
    int character, text, sound;
    int actor, i, j, n, kind, id, x, mode;

    n = 0;
    text = -1;
    sound = 3;
    actor = D_80063014->attacker;
    args[0] = actor;
    character = scene.places[actor].id;
    for (i = 0; i < 2; i++) {
        units.members[actor].pending[i] = 0xFFFF;
        if (D_800F6B86[i].actor == -1)
            continue;
        kind = D_800F6B86[i].kind & 0x3F;
        id = D_800F6B86[i].id;
        x = D_800F6B86[i].x4;
        if (kind == 0xC)
            continue;
        if (kind == 0x14) {
            for (j = 0; j < 12; j++) {
                if (limit_id(character, j) == id)
                    break;
            }
            if (j == 12) {
                text = 0x57;
                sound = 0x35;
                D_80063014->x98 = id;
                args[1] = id + 0x80;
                continue;
            }
        }
        mode = units.data.x1E76;
        if (mode != 1)
            mode = 4;
        D_801517B8++;
        battle_request(actor, mode, kind | 0x40, id, x);
        units.members[actor].pending[i] = units.data.x1E96[i];
        n++;
    }
    if (n)
        return;
    if (text == -1)
        text = 0x58;
    battle_command_call_b10f0(sound);
    battle_show_text(actor, text, 1, args);
    if (sound == 3) {
        battle_command_call_b10f0(0x3B);
        battle_command_call_b10f0(4);
    }
}

void battle_flash_setup(void)
{
    D_80063014->hit = 0xFF;
    D_80063014->formula = 0xB0;
    D_80063014->x80[0] |= 1;
    D_80063014->x3C >>= 1;
}

void battle_deathblow_setup(void)
{
    D_80063014->x3C /= 3;
    D_80063014->x6C &= ~0x2000;
}

void battle_morph_setup(void)
{
    D_80063014->power = 2;
}

void battle_weapon_x50(void)
{
    battle_set_x50(units.extra[D_80063014->attacker].weapon0);
}

void battle_set_x50(int v)
{
    if (D_80063014->x50 == 0xFF)
        D_80063014->x50 = v;
}

void battle_set_special(int a, int b)
{
    D_80063014->xBC = -1;
    if (a != 0xFF) {
        D_80063014->xBC = a;
        D_80063014->xC0 = b;
        battle_special_effect(2);
    }
}

#ifdef NON_MATCHING
/* Register allocation (the game's 8-byte frame is unused; kept by an unused local). */
void battle_set_x80(unsigned int v, int w)
{
    int k, x;
    int unused[2]; /* the game's frame has 8 bytes it never uses */

    k = v >> 6;
    D_80063014->x80[0] = 0;
    D_80063014->x80[1] = 0;
    D_80063014->x80[2] = 0;
    if (k >= 3)
        return;
    x = (v & 0x3F) * 4;
    if (w < 0) {
        D_80063014->x80[0] = 0x80000000;
        units.data.mode = w & 3;
    } else {
        D_80063014->hit = x;
        D_80063014->x80[k] = w;
    }
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle", battle_set_x80);
#endif

void battle_setup_extra_attack(void)
{
    battle_attack_setup();
}

void battle_set_quadra(int v)
{
    D_80063014->xF8 = v;
    v += 3;
    D_80063014->xAC = v;
    if (v > 8)
        D_80063014->xAC = 8;
}

#ifdef NON_MATCHING
/* GCC cross-jumps the shared phase blocks differently (case order of the bodies), register choices; logic case by
 * case as the asm. */
int battle_special_effect(int phase)
{
    static const unsigned short phases[36] = {
        0x04, 0x3C, 0x04, 0x20, 0x01, 0x24, 0x10, 0x10, 0x04, 0x02, 0x02, 0x02,
        0x02, 0x01, 0x20, 0x04, 0x24, 0x10, 0x10, 0x04, 0x20, 0x10, 0x10, 0x10,
        0x30, 0x10, 0x20, 0x10, 0x10, 0x14, 0x01, 0x01, 0x01, 0x01, 0x01, 0x18,
    };
    BattleMember *m;
    unsigned short args[1];
    int actor, i, j, n, sum, bit, character, learned, first, uses, id, mask;

    if (D_80063014->xBC == -1)
        return 0;
    if (!(phases[D_80063014->xBC] >> phase & 1))
        return 0;
    actor = D_80063014->attacker;
    m = &units.members[actor];
    switch (D_80063014->xBC) {
    case 0:
        D_80063014->xB0 = D_80063014->xC0;
        break;
    case 1:
        switch (phase) {
        case 2:
            D_80063014->flags |= 0x40000;
            break;
        case 3:
            if (D_80063014->x230 & 0x80)
                D_80063014->x218 |= 1;
            break;
        case 4:
            if (D_80063014->target >= 4)
                units.data.x1E9C |= 1 << D_80063014->target;
            break;
        case 5:
            if (D_80063014->xE0)
                return 0;
            D_80063014->x98 = 0x61;
            D_80063014->xB4++;
            battle_restore_counts();
            battle_add_command_byte(D_80063014->x98);
            return 0;
        }
        break;
    case 2:
        if ((rand_byte() & 0xFF) < D_80063014->xC0) {
            D_80063014->attack = 0x60;
            D_80063014->x98 = 0x60;
            battle_setup_extra_attack();
            return 0;
        }
        break;
    case 3:
        battle_vincent_transform();
        return 0;
    case 4:
        D_80063014->x234 &= ~1;
        D_80063014->x220 &= ~2;
        if ((battle.actors[D_80063014->target].flags4 >> 7 & 1) == D_80063014->xC0)
            D_80063014->x234 |= 1;
        break;
    case 5:
        if (phase == 2) {
            if (!(scene.setup.flags & 4))
                D_80063014->xDC = 0x36;
        } else if (phase == 5)
            battle.outcome |= 8;
        break;
    case 6:
        if (D_80063014->target < 3) {
            args[0] = D_80063014->x4 * 20;
            if (save_gil.gil < args[0])
                args[0] = save_gil.gil;
            if (args[0] && battle.actors[actor].x50 + args[0] <= 0xFFFE) {
                battle.actors[actor].x50 += args[0];
                save_gil.gil -= args[0];
                battle_show_text(actor, 0x55, 1, args);
            }
        }
        goto hit;
    case 7:
        if (battle.actors[actor].x52 == 0xFFFF && D_80063014->target < 3)
            battle_queue_push(0, actor, 0xB, 0);
    hit:
        if (D_80063014->power)
            return 0;
        D_80063014->x218 |= 2;
        D_80063014->x224 = battle.actors[D_80063014->target].x11;
        break;
    case 8:
        i = VIEW(rand_below, int (*)(int))(7) & 0xFF;
        D_80063014->power = i;
        D_80063014->x24 += i;
        D_80063014->power = (D_80063014->power + 4) * 8;
        break;
    case 9:
        if (D_80063014->x4 != D_80063014->x254)
            return 0;
        D_80063014->damage <<= 3;
        break;
    case 10:
        battle_damage_by_statuses();
        return 0;
    case 11:
        battle_damage_near_death();
        return 0;
    case 12:
        battle_damage_by_fallen();
        return 0;
    case 13:
        sum = 0;
        n = 0;
        for (i = 4; i < 10; i++) {
            if (D_80063014->targets >> i & 1) {
                n++;
                sum += battle.actors[i].level;
            }
        }
        if (n)
            sum /= n;
        D_80063014->power = sum;
        break;
    case 14:
        for (i = 0; i < 3; i++) {
            if (battle.actors[i].status & 1) {
                battle.actors[i].status &= ~1;
                battle.actors[i].hp = battle.actors[i].max_hp;
            }
        }
        return 0;
    case 15:
        battle_slots_summon();
        return 0;
    case 16:
        if (phase == 2) {
            n = 0;
            for (i = 0; i < 3; i++) {
                if (battle.actors[i].present != -1)
                    n++;
            }
            if (n < 2)
                D_80063014->xDC = 0x50;
        } else if (phase == 5) {
            battle_merge_party();
            return 0;
        }
        break;
    case 17:
        if (D_80063014->target < 3)
            battle_queue_push(2, D_80063014->target, 0x13, 1 << D_80063014->target);
        goto text;
    case 18:
        bit = 1 << D_80063014->target;
        if (D_80063014->target < 3)
            battle_queue_push(2, D_80063014->target, 0x13, bit);
        units.data.left |= bit;
    text:
        D_80063014->x224 = battle_command_element();
        break;
    case 19:
        D_80063014->targets = 0;
        D_80063014->xB4 = 0;
        character = scene.places[actor].id;
        learned = m->character->limits;
        first = limit_id(character, 0);
        for (i = 0; i < 7; i++) {
            uses = scene.x16C[i];
            id = 0x7F;
            for (j = 0; j < 12; j++) {
                if (learned >> j & 1) {
                    id = limit_id(character, j);
                    learned &= ~(1 << j);
                    break;
                }
            }
            id -= first;
            if (uses && id < 7) {
                id += 0x62;
                if (uses >= 2)
                    id |= 0x80;
                battle_add_command_byte(id);
                D_80063014->xB4++;
            }
        }
        D_80063014->flags |= 0x10000;
        break;
    case 20:
        for (i = 0; i < 3; i++) {
            if (actor != i)
                units.members[i].limit_bar = 0xFF;
        }
        return 0;
    case 21:
        battle_add_percent(D_80063014->target, D_80063014->xC0 - 100, 0xF);
        return 0;
    case 22:
        battle_add_percent(actor, D_80063014->xC0 - 100, 0x10);
        return 0;
    case 23:
        battle_add_percent(actor, D_80063014->xC0 - 100, 1);
        return 0;
    case 24:
        if (phase == 4) {
            if (D_80063014->target >= 4)
                units.data.x1E9C |= 1 << D_80063014->target;
        } else if (phase == 5) {
            D_80063014->x98 = D_80063014->xC0;
            D_80063014->xEC = D_80063014->targets;
            D_80063014->xB4++;
            battle_add_command_byte(D_80063014->x98);
            D_80063014->flags |= 0x81000;
        }
        break;
    case 25:
        if (!battle_type_normal())
            return 0;
        if (D_80063014->target < 3) {
            D_80063014->x224 = battle.actors[D_80063014->target].flags4 & 0x40 ? 0x32 : 0x31;
            battle.actors[D_80063014->target].flags4 ^= 0x40;
            return 0;
        }
        break;
    case 26:
        mask = D_80063014->targets & 0xF ? 0x3F0 : 0xF;
        D_80063014->xEC = scene.active & ~scene.dead & mask & ~D_80063014->targets;
        D_80063014->xB4++;
        D_80063014->x98 = D_80063014->xC0;
        battle_add_command_byte(D_80063014->xC0);
        D_80063014->flags |= 0x281000;
        break;
    case 27:
        if (D_80063014->target >= 4)
            units.data.left |= 1 << D_80063014->target;
        break;
    case 28:
        battle_add_percent(D_80063014->target, D_80063014->xC0 - 100, 0xC);
        return 0;
    case 29:
        if (phase == 2)
            D_80063014->flags |= 0x1000000;
        else if (phase == 4)
            D_80063014->x224 = 0x33;
        break;
    case 30:
        D_80063014->power = (unsigned int)(D_80063014->xC4 * (units.slots[actor].hp * 3)) /
                              battle.actors[actor].max_hp + 1;
        break;
    case 31:
        D_80063014->power = D_80063014->xC4 * (units.slots[actor].mp * 3) / battle.actors[actor].max_mp + 1;
        break;
    case 32:
        battle_power_from_ap();
        return 0;
    case 33:
        D_80063014->power = (m->character->kills >> 7) * D_80063014->xC4 / 16 + 10;
        break;
    case 34:
        D_80063014->power = (m->limit_bar2 * (m->limit_level + 1) >> 4) * D_80063014->xC4 / 16 + 1;
        break;
    case 35:
        if (phase == 3) {
            if (D_80063014->x230 & 0x80)
                D_80063014->x218 |= 1;
        } else if (phase == 4 && D_80063014->target >= 4) {
            units.data.x1E9C |= 1 << D_80063014->target;
            units.slots[D_80063014->target].flags1 |= 1;
            battle.actors[D_80063014->target].gil = 0;
        }
        break;
    }
    return 0;
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle", battle_special_effect);
#endif

#ifdef NON_MATCHING
/* s0/s1 swapped between the counter and the sum. */
void battle_slots_summon(void)
{
    int i, n, script;

    for (i = 0; i < 7; i++) {
        if (scene.dice[0] == D_800E7BA4[i][0] && scene.dice[1] == D_800E7BA4[i][1] &&
            scene.dice[2] == D_800E7BA4[i][2])
            break;
    }
    if (i)
        D_80063014->attack = i + 0x68;
    else {
        n = 4;
        for (i = 0; i < 4; i++) {
            n += VIEW(rand_below, int (*)(int))(10) & 0xFF;
            rand_next_cursor();
        }
        n = (n + D_80063014->x4 / 21) / 2 - 4;
        if (n < 0)
            n = 0;
        if (n >= 16)
            n = 15;
        D_80063014->attack = n + 0x38;
        D_80063014->kind = 3;
    }
    script = D_80063014->script;
    D_80063014->x50 = 0xFF;
    D_80063014->x98 = D_80063014->attack;
    battle_setup_extra_attack();
    D_80063014->script = script;
    D_80063014->mp_cost = 0;
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle", battle_slots_summon);
#endif

void battle_merge_party(void)
{
    static const signed char D_800A0398[] = {100, 20, 20, 20, -20, -50, -50, 0};
    int sums[8];
    int actor, i, n, hp_cap, mp_cap;
    int hp, mp, max_hp, max_mp;

    n = 0;
    hp = 0;
    mp = 0;
    max_hp = 0;
    max_mp = 0;
    actor = D_80063014->attacker;
    hp_cap = units.members[actor].hp_cap;
    mp_cap = units.members[actor].mp_cap;
    for (i = 0; i < 8; i++)
        sums[i] = 0;
    for (i = 0; i < 3; i++) {
        if (battle.actors[i].present == -1)
            continue;
        sums[0] += battle.actors[i].attack;
        sums[1] += battle.actors[i].mattack;
        sums[2] += battle.actors[i].defense;
        sums[3] += battle.actors[i].mdefense;
        sums[4] += battle.actors[i].defense_pct;
        sums[5] += battle.actors[i].x4D;
        sums[6] += battle.actors[i].dex;
        sums[7] += battle.actors[i].luck;
        hp += battle.actors[i].hp;
        mp += battle.actors[i].mp;
        max_hp += battle.actors[i].max_hp;
        max_mp += battle.actors[i].max_mp;
        if (actor != i)
            battle_queue_push(2, i, 0x13, 1 << i);
        n++;
        units.data.given |= 1 << i;
    }
    for (i = 0; i < 8; i++) {
        sums[i] /= n;
        sums[i] += sums[i] * D_800A0398[i] / 100;
        if (sums[i] >= 256)
            sums[i] = 255;
    }
    if (hp > hp_cap)
        hp = hp_cap;
    if (max_hp > hp_cap)
        max_hp = hp_cap;
    if (mp > mp_cap)
        mp = mp_cap;
    if (max_mp > mp_cap)
        max_mp = mp_cap;
    battle.actors[actor].attack = sums[0];
    battle.actors[actor].mattack = sums[1];
    battle.actors[actor].defense = sums[2];
    battle.actors[actor].mdefense = sums[3];
    battle.actors[actor].defense_pct = sums[4];
    battle.actors[actor].x4D = sums[5];
    battle.actors[actor].dex = sums[6];
    battle.actors[actor].luck = sums[7];
    battle.actors[actor].hp = hp;
    battle.actors[actor].mp = mp;
    battle.actors[actor].max_hp = max_hp;
    battle.actors[actor].max_mp = max_mp;
    battle_queue_push(2, actor, 0x18, 1);
    units.members[actor].limit_level = 0xFF;
}

void battle_vincent_transform(void)
{
    int a = D_80063014->attacker;
    battle.actors[a].flags4 |= 0x10;
    battle.actors[a].status &= 0xFF7FF7BF;
    units.slots[a].flags1 |= 8;
    battle_request(a, 0, -1, 0, 0);
    battle.x7 = D_80063014->xC0;
    switch (D_80063014->xC0) {
    case 0:
        battle_add_percent(a, 20, 0x10);
        battle_add_percent(a, 50, 0x20);
        battle.actors[a].max_hp = battle.actors[a].max_hp * 13 / 10;
        break;
    case 1:
        battle_add_percent(a, 50, 4);
        battle_add_percent(a, -70, 8);
        battle_add_percent(a, -20, 0x20);
        battle.actors[a].max_hp *= 2;
        break;
    case 2:
        battle_add_percent(a, 50, 4);
        battle_add_percent(a, 50, 0x10);
        break;
    case 3:
        battle_add_percent(a, 100, 4);
        battle_add_percent(a, 100, 8);
        break;
    }
    if (battle.actors[a].max_hp > units.members[a].hp_cap)
        battle.actors[a].max_hp = units.members[a].hp_cap;
    battle.actors[a].hp = battle.actors[a].max_hp;
    battle_set_atb_speed(a);
    battle_queue_push(2, a, 0x18, 1);
}

void battle_damage_by_statuses(void)
{
    BattleCalc *c = D_80063014;
    unsigned int status = c->xC8;
    int n;
    if (battle_hp_critical(c->attacker))
        status |= 2;
    n = count_bits(status & 0x400029A);
    n += count_bits(status & 0x202000) * 2;
    D_80063014->damage *= n + 1;
}

void battle_damage_near_death(void)
{
    int n = 1;
    if (battle_hp_critical(D_80063014->attacker))
        n = 2;
    if (D_80063014->xC8 & 0x200000)
        n <<= 2;
    D_80063014->damage *= n;
}

void battle_power_from_ap(void)
{
    int total = 0, i, j, ap, need;
    unsigned int m;
    Character *ch = units.members[D_80063014->attacker].character;
    for (i = 0; i < 8; i++) {
        m = ch->weapon_materia[i];
        if (m != -1) {
            ap = m >> 8;
            need = 0;
            for (j = 0; j < 4; j++) {
                if (materia_data[m & 0xFF].ap[j] != 0xFFFF)
                    need = materia_data[m & 0xFF].ap[j] * 100;
            }
            if (need < ap)
                ap = need;
            total += ap;
        }
    }
    D_80063014->power = total / 10000 * D_80063014->xC4 / 16 + 1;
}

void battle_damage_by_fallen(void)
{
    int n = 1, i;
    for (i = 0; i < 3; i++) {
        if (battle.actors[i].status & 1)
            n++;
    }
    D_80063014->damage *= n;
}

int battle_sides_differ(int a, int b)
{
    int same = a < 4;
    if (b < 4)
        same++;
    return same & 1;
}

unsigned short battle_random_foe(int actor)
{
    int mask = 0xF;
    if (actor < 4)
        mask = 0x3F0;
    return VIEW(battle_random_bit, int (*)(int))(scene.active & mask);
}

void battle_queue_calc_action(int targets)
{
    BattleAction *q = battle_new_action();
    int i;
    D_80063014->target_count = count_bits(targets);
    q->attacker = D_80063014->attacker;
    q->kind = D_80063014->x1C;
    q->script = D_80063014->script;
    if (D_80063014->attacker >= 4 && D_80063014->xC8 & 0x800 && q->script != 0x34) {
        if (D_80063014->kind == 0x20 && D_80063014->x24 == 0xFF)
            q->script = 0x14;
        else if (D_80063014->kind < 0x21)
            q->script = 0x1D;
    }
    if (D_80063014->attacker < 3 && (D_80063014->target_count >= 2 || D_80063014->flags & 0x20000)) {
        int s = q->script;
        for (i = 0; i < 14; i += 2) {
            if (s == D_800E7BBC[i]) {
                q->script = D_800E7BBC[i + 1];
                break;
            }
        }
    }
    q->command = D_80063014->kind;
    q->effect = D_80063014->x24;
    q->camera = D_80063014->target_count >= 2 ? D_80063014->x64 : D_80063014->x60;
    q->x6 = D_80063014->x98;
    q->x4 = 0;
}

void battle_cover(signed char *hit)
{
    int i, j, target, cover, covers, mask;
    unsigned int status;
    target = hit[0];
    for (j = 0; j < 3; j++) {
        mask = scene.sides[j];
        if (mask >> target & 1)
            break;
    }
    if (target >= 3 || !D_80063014->power || target == D_80063014->attacker || D_80063014->target_count != 1)
        return;
    status = D_80063014->x80[0] | D_80063014->x80[1] | D_80063014->x80[2];
    if (D_80063014->x6C & 4 || status & 0x800)
        return;
    if (D_80063014->kind == 0x20 && D_80063014->x24 != 0xFF)
        return;
    covers = 0;
    for (i = 0; i < 3; i++) {
        if (units.slots[i].flags1 & 8 || !(mask >> i & 1))
            continue;
        cover = members[i].misc[1];
        if (!cover || D_80063014->attacker == i || target == i || battle.actors[i].status & 0x86805C45)
            continue;
        if ((VIEW(rand_below, int (*)(int))(100) & 0xFF) < cover)
            covers |= 1 << i;
    }
    covers = rand_bit(covers & battle.party);
    if (!covers)
        return;
    hit[0] = highest_bit(covers);
    hit[1] = target;
    battle.actors[hit[0]].x17 = battle.actors[target].xC;
}

#ifdef NON_MATCHING
/* The constant 1 (for 1 << i in two loops) sits in s7, hoisted out of the outer loop in the game; here each loop
 * loads it (frame 0x30 vs 0x38); the rest lines up. */
void battle_run_action(void)
{
    int i, j, msg, all;
    unsigned int b, t;
    int targets;
    D_800F4920 = 0;
    if (D_80063014->script == -1)
        return;
    msg = D_80063014->xDC;
    if (msg != -1) {
        battle_action_message(msg);
        return;
    }
    if (D_80063014->kind < 0x21 && battle_pay_mp())
        return;
    if (D_80063014->xF0)
        battle_command_flags(D_80063014->xF0);
    D_80063014->xEC = D_80063014->targets;
    D_80063014->xC4 = D_80063014->power;
    if (--D_80063014->xB4 == -1)
        goto done;
    do {
        for (i = 0; i < 8; i++) {
            b = D_80063014->xD0[i];
            if (b != 0xFF) {
                D_80063014->xD0[i] = 0xFF;
                D_80063014->attack = b & ~0x80;
                D_80063014->x98 = b & ~0x80;
                D_80063014->x50 = 0xFF;
                battle_setup_extra_attack();
                if (b & 0x80)
                    D_80063014->x6C &= ~0x2000;
                break;
            }
        }
        D_800F4958 = 0;
        D_80063014->targets = D_80063014->xEC;
        D_80063014->xFC = D_80063014->xB0;
        battle_resolve_targets();
        battle_drop_far_targets();
        if (D_80063014->flags & 0x80000) {
            for (i = 0; i < 10; i++) {
                if (D_80063014->targets >> i & 1 && battle.actors[i].status & 1)
                    D_80063014->targets &= ~(1 << i);
            }
            if (!D_80063014->targets) {
                battle_command_call_b10f0(D_80063014->script);
                goto done;
            }
        } else if (!D_80063014->targets) {
            battle_action_message(D_80063014->xDC);
            goto done;
        }
        for (i = 0; i < 10; i++) {
            D_800F4938[i] = 0;
            D_800F494C[i] = -1;
        }
        battle_decode_formula();
        D_800F4920 |= 9;
        D_800F4938[D_80063014->attacker] = D_80063014->targets;
        if (D_800F4920 & 1) {
            do {
                if (D_800F4920 & 6) {
                    D_800F4920 &= ~2;
                    if (D_80063014->kind != 3)
                        D_80063014->x1C = 3;
                }
                for (i = 0; i < 10; i++) {
                    D_800F4924[i] = D_800F4938[i];
                    D_800F4938[i] = 0;
                }
                for (i = 0; i < 10; i++) {
                    targets = D_800F4924[i];
                    if (!targets)
                        continue;
                    D_80063014->xF4 = i;
                    D_80063014->xE0 = 0;
                    D_80063014->xB0 = D_80063014->xFC;
                    battle_save_counts();
                    battle_queue_calc_action(targets);
                    do {
                        D_80063014->targets = targets;
                        all = D_80063014->xB0 != 0;
                        if (D_80063014->xAC && (D_80063014->x50 & 0xC) != 4)
                            all = 1;
                        if (D_80063014->x50 & 0x80)
                            all = 1;
                        if (D_80063014->kind == 3)
                            all = 0;
                        if (all)
                            D_80063014->targets = rand_bit(D_80063014->targets);
                        for (j = 0; j < 10; j++) {
                            if (D_80063014->targets >> j & 1)
                                battle_hit_one_target(i, j);
                        }
                    } while (D_80063014->xB0 && --D_80063014->xB0);
                    battle_end_records();
                    battle_special_effect(5);
                }
                for (i = 0; i < 10; i++) {
                    if (units.slots[i].hp_change)
                        battle_queue_change(i, 0);
                    if (units.slots[i].mp_change)
                        battle_queue_change(i, 1);
                }
                if (!(D_800F4920 & 2)) {
                    if (D_80063014->xAC && --D_80063014->xAC) {
                        t = D_80063014->targets;
                        if (D_80063014->kind == 3)
                            t = scene.active & 0x3F0;
                        if (t) {
                            for (j = 0; j < 10; j++) {
                                if (battle.actors[j].status & 1)
                                    t &= ~(1 << j);
                            }
                            D_800F4938[D_80063014->attacker] = t;
                            if (!t)
                                D_80063014->xAC = 0;
                        }
                        if (D_80063014->xAC)
                            D_800F4920 |= 4;
                        else
                            D_800F4920 &= ~1;
                    } else {
                        D_800F4920 &= ~1;
                    }
                }
                if (D_80063014->flags & 0x1000)
                    D_80063014->x60 = -4;
                else
                    D_80063014->x60 = -1;
                D_80063014->x64 = D_80063014->x60;
            } while (D_800F4920 & 1);
        }
        if (D_80063014->script == 0x18) {
            D_80063014->script = 0x19;
        } else if (D_80063014->script == 0x19) {
            D_80063014->script = 0x1A;
        } else if (D_80063014->script == 0x1A) {
            D_80063014->script = 0x1B;
        } else if (D_80063014->script == 0x16) {
            D_80063014->script = 0x17;
            D_80063014->xEC = D_80063014->targets;
        }
    } while (--D_80063014->xB4 != -1);
done:
    if (D_80063014->flags & 0x10000)
        battle_command_call_b10f0(0x47);
    if (D_80063014->xE4 != -1)
        battle_show_text_all(D_80063014->xE4);
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle", battle_run_action);
#endif

void battle_affinity_statuses(void)
{
    int t;
    if (D_80063014->x230 & 0x40) {
        t = D_80063014->x238[1];
        D_80063014->x238[1] = D_80063014->x238[0];
        D_80063014->x238[0] = t;
        if (t & 1) {
            D_80063014->x238[0] = t & ~1;
            D_80063014->x230 = 1;
        }
        if (D_80063014->x238[1] & 1) {
            D_80063014->x238[1] &= ~1;
            D_80063014->x230 = 0x80;
        }
    }
    if (D_80063014->x230 & 1) {
        switch (D_80063014->modifier) {
        case 3:
        case 4:
            if ((VIEW(rand_below, int (*)(int))(32) & 0xFF) >= D_80063014->power)
                D_80063014->x230 = (D_80063014->x230 & ~1) | 0x20;
        }
    }
    if (!D_80063014->power) {
        if (D_80063014->x230 & 4)
            D_80063014->x260 <<= 1;
        if (D_80063014->x230 & 0x10)
            D_80063014->x260 >>= 1;
    }
}

void battle_affinity_damage(void)
{
    BattleCalc *c;
    unsigned int f;
    BattleCalc *d = D_80063014;
    unsigned int g = d->x230;
    if (g & 0x40) {
        d->x220 ^= 1;
    } else {
        if (g & 4)
            d->damage *= 2;
        if (D_80063014->x230 & 0x10)
            D_80063014->damage = (D_80063014->damage + 1) >> 1;
    }
    c = D_80063014;
    f = c->x230;
    if (f & 1) {
        if (c->x228 & 1) {
            c->x218 |= 3;
            battle_clear_statuses();
        } else {
            c->x250 = -2;
            c->x238[0] |= 1;
            c->x238[1] &= ~1;
            c->x218 &= ~2;
            c->x220 &= ~1;
        }
    } else if (f & 0x80) {
        battle.actors[c->target].hp = battle.actors[c->target].max_hp;
        battle.actors[c->target].mp = battle.actors[c->target].max_mp;
        c->x220 = 1;
        c->x250 = -3;
        c->x218 &= ~2;
        c->x238[0] &= ~1;
    } else if (f & 0x20) {
        if (c->x244 || c->x44 & 8)
            c->x218 |= 1;
        battle_clear_statuses();
    }
}

void battle_drop_far_targets(void)
{
    BattleCalc *c = D_80063014;
    unsigned int t;
    int i;
    if (c->flags & 0x10 || c->attacker >= 3)
        return;
    if (!(c->x44 & 0x1C00) && c->kind != 5)
        return;
    t = c->targets;
    for (i = 4; i < 10; i++) {
        if (battle.actors[i].row >= 16)
            t &= ~(1 << i);
    }
    c = D_80063014;
    if (t == c->targets)
        return;
    if (members[c->attacker].flags23 & 4) {
        c->flags |= 0x20000;
        return;
    }
    c->targets = t;
    if (!t)
        c->xDC = 0x77;
}

void battle_learn_enemy_skill(void)
{
    BattleCalc *c = D_80063014;
    unsigned int bit = 1 << (c->attack - 0x48);
    BattleMember *m;
    unsigned short attack;
    if (scene.x15E & 0x40)
        return;
    m = c->member;
    if (m->materia & bit)
        return;
    m->materia |= bit;
    attack = c->attack;
    battle_show_text(c->target, 0x73, 1, &attack);
    battle_queue_push(2, D_80063014->target, 0x12, attack);
    D_80063014->x224 = 10;
}

void battle_apply_change(int actor, int mp)
{
    int n, flags = 1;
    BattleHit *hit;
    if (mp) {
        n = units.slots[actor].mp_change;
        units.slots[actor].mp_change = 0;
    } else {
        n = units.slots[actor].hp_change;
        units.slots[actor].hp_change = 0;
    }
    D_80063014->target = actor;
    if (mp)
        D_80063014->x220 = 4;
    else
        D_80063014->x220 = 0;
    if (n < 0) {
        D_80063014->x220 |= 1;
        n = -n;
    }
    if (battle_untouchable(actor))
        n = 0;
    D_80063014->damage = n;
    battle_apply_damage();
    if (battle.actors[actor].status & 1) {
        flags |= 4;
        D_80063014->x7C |= 1 << actor;
    }
    hit = battle_new_record();
    hit->actor = actor;
    hit->x1 = actor;
    hit->x2 = 0x2E;
    hit->flags = flags;
    hit->status = battle.actors[actor].status;
    battle_show_hit(hit, D_80063014->damage, D_80063014->x220, -1, -1);
}

void battle_queue_change(int actor, int mp)
{
    BattleAction *q;
    if (battle.actors[actor].status & 1)
        return;
    q = battle_new_action();
    q->kind = 1;
    q->script = 0x2E;
    q->attacker = actor;
    q->command = 0;
    q->effect = 0;
    q->camera = -1;
    q->x6 = 0;
    q->x4 = 0;
    battle_apply_change(actor, mp);
    battle_end_records();
}

void battle_show_hit(BattleHit *hit, short damage, unsigned short flags, short a, short b)
{
    int actor = hit->actor;
    BattleShown *s = battle_ring_add(hit);
    s->damage = damage;
    s->flags = flags;
    s->xA = a;
    s->xC = b;
    s->hp = battle.actors[actor].hp;
    s->mp = battle.actors[actor].mp;
}

#ifdef NON_MATCHING
/* The status-pair loop's registers (old in a0 kept through the loop) and the cap block's registers; structure and
 * order match. */
void battle_hit_one_target(int actor, int target)
{
    /* inflicting one of a pair takes the other off; Sadness doesn't go on over Fury and the other way round */
    static const unsigned int pairs[2][2] = {{0x200, 0x100}, {0x10, 0x20}};
    BattleHit *hit = battle_new_record();
    int reflect, r, k, m, cap, mp_cap;
    unsigned int old, status, keep;
    hit->actor = target;
    hit->x1 = actor;
    hit->flags = 0;
    battle.actors[target].x17 = 0xFF;
    battle_cover((signed char *)hit);
    battle_setup_target(hit->actor);
    if (hit->actor != target) {
        battle_clear_last_camera();
        D_80063014->x218 |= 0x20;
    }
    target = D_80063014->target;
    battle_target_affinities();
    battle_affinity_statuses();
    if (D_80063014->x44 & 0x200)
        D_80063014->x220 |= 1;
    if (!(D_80063014->x6C & 1))
        D_80063014->x220 |= 4;
    if (battle.actors[target].flags4 & 0x4000)
        D_80063014->x218 |= 1;
    if (!(D_80063014->x218 & 1))
        battle_run_formula();
    battle_special_effect(3);
    if (!D_80063014->power)
        D_80063014->x218 |= 2;
    if (battle_out_of_reach(target))
        D_80063014->x230 = 0x20;
    battle_affinity_damage();
    reflect = 0;
    if (!(D_80063014->x6C & 0x200) && !(D_800F4958 >> target & 1))
        reflect = D_80063014->x228 >> 18 & 1;
    if (!(D_80063014->x6C & 0x100) && !reflect && !(D_80063014->x228 & 1) && !(D_80063014->x230 & 0xC1))
        D_80063014->x218 |= 1;
    if (!(D_80063014->x218 & 1)) {
        D_80063014->xE0++;
        hit->flags |= 1;
        battle_special_effect(4);
        if (D_80063014->attacker != target)
            D_80063014->x78 |= 1 << target;
        if (D_80063014->x218 & 4 && D_80063014->xB0 < 9)
            battle_steal();
        if (reflect) {
            if (battle_sides_differ(actor, target)) {
                r = actor;
            } else {
                if (D_800F494C[target] == -1)
                    /* called undeclared: its result not cut to 16 bits */
                    D_800F494C[target] = highest_bit(((int (*)(int))battle_random_foe)(target));
                r = D_800F494C[target];
            }
            D_800F4920 |= 2;
            D_800F4938[target] |= 1 << r;
            battle_clear_statuses();
            if (D_80063014->slot->x34 & 0x40000)
                D_800F4958 |= 1 << target;
            else if (D_80063014->slot->reflects)
                D_80063014->slot->reflects--;
            else
                D_80063014->x238[1] |= 0x40000;
            D_80063014->x218 |= 2;
            hit->flags |= 2;
            if (target < 3)
                D_80063014->x224 = 10;
        }
        if (D_80063014->x218 & 0x4000)
            hit->flags |= 0x10;
        if (D_80063014->x218 & 0x8000)
            hit->flags |= 0x20;
    } else {
        battle_clear_statuses();
    }
    if (target < 3) {
        cap = units.members[target].hp_cap;
        mp_cap = units.members[target].mp_cap;
    } else {
        cap = 9999;
        mp_cap = 999;
    }
    if (D_80063014->x220 & 4)
        cap = mp_cap;
    if (cap < D_80063014->damage)
        D_80063014->damage = cap;
    if (battle_untouchable(target))
        D_80063014->damage = 0;
    if (D_80063014->damage && units.slots[D_80063014->attacker].hp == 7777)
        D_80063014->damage = 7777;
    if (!(D_80063014->x218 & 3)) {
        if (!(D_80063014->x220 & 1) && D_80063014->attacker != target)
            D_80063014->xA8 |= 1 << target;
        if (D_80063014->x250 == -1)
            D_80063014->x250 = D_80063014->damage;
        D_80063014->x24C = D_80063014->x68;
        if (D_80063014->x220 & 2)
            D_80063014->x248 = D_80063014->x54[1];
        else
            D_80063014->x248 = D_80063014->x54[0];
        if (D_80063014->x220 & 1 || !D_80063014->x250)
            D_80063014->x224 = 0x33;
        else
            battle_pick_reaction(0);
    } else if (D_80063014->x218 & 1) {
        D_80063014->x248 = D_80063014->x54[2];
    } else {
        D_80063014->x248 = D_80063014->x54[0];
        if (D_80063014->x230 & 1)
            battle_pick_reaction(0);
    }
    if (!(D_80063014->x218 & 1)) {
        BattleCalc *e = D_80063014;
        keep = ~e->x22C;
        old = e->x228;
        status = old;
        for (k = 0; k < 2; k++) {
            for (m = 0; m < 2; m++) {
                if (e->x238[0] & pairs[k][m]) {
                    if (k == 1 && status & pairs[1][m ^ 1])
                        e->x238[0] &= ~pairs[1][m];
                    e->x238[1] |= pairs[k][m ^ 1];
                }
            }
        }
        if (D_80063014->x250 == -2)
            keep |= 1;
        status = ((status | (D_80063014->x238[0] & keep)) & ~(D_80063014->x238[1] & keep)) ^ (D_80063014->x238[2] & keep);
        D_80063014->x228 = status;
        battle.actors[target].status = status;
        if (old != status) {
            if (status & D_80063014->x244 && D_80063014->attacker != target)
                D_80063014->xA8 |= 1 << target;
            if ((old ^ status) & 1)
                battle_pick_reaction(old & 1);
            else
                hit->flags |= 8;
        } else {
            D_80063014->x218 |= 0x800000;
        }
    } else {
        D_80063014->x218 |= 0x800000;
    }
    battle_apply_damage();
    if ((D_80063014->x218 & 0x40001) == 0x40001)
        D_80063014->x218 &= ~2;
    if (!(D_80063014->x218 & 2))
        battle_show_hit(hit, D_80063014->x250, D_80063014->x220, D_80063014->x248, D_80063014->x24C);
    else if (D_80063014->x218 & 0x800000)
        battle_show_statuses_only(hit);
    if (!(D_80063014->x6C & 0x10))
        battle_queue_damage();
    if (D_80063014->flags & 0x80)
        battle_queue_drain(D_80063014->xF4, D_80063014->target, D_80063014->damage / 100, 1);
    if (D_80063014->flags & 0x40)
        battle_queue_drain(D_80063014->xF4, D_80063014->target, D_80063014->damage / 10, 2);
    if (target < 3 && D_80063014->attacker >= 4 && D_80063014->member->materia && D_80063014->kind == 13)
        battle_learn_enemy_skill();
    hit->status = battle.actors[target].status;
    hit->x2 = D_80063014->x224;
    if (D_80063014->x218 & 0x20)
        hit->x2 = 9;
    if (battle.actors[target].status & 1) {
        hit->flags = (hit->flags | 4) & ~8;
        D_80063014->x7C |= 1 << target;
        if (D_80063014->kind == 0x1A) {
            if (scene.places[target].x4 < 17)
                scene.places[target].x4 = 8;
            battle_show_hit(hit, -2, 0, D_80063014->x248, D_80063014->x68);
        }
    }
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle", battle_hit_one_target);
#endif

void battle_pick_reaction(int a)
{
    unsigned int f;
    if (a) {
        if (D_80063014->target >= 4)
            D_80063014->x224 = 0x39;
        return;
    }
    f = D_80063014->x228;
    if (f & 0x400)
        D_80063014->x224 = 0x30;
    else if (f & 0x800)
        D_80063014->x224 = 5;
    else
        D_80063014->x224 = battle_command_element();
}

#ifdef NON_MATCHING
/* The loop over the three status words: the game copies D_80063014's load into two registers (one more move); 8
 * lines. */
void battle_setup_target(int target)
{
    BattleCalc *c;
    int i;
    D_80063014->target = target;
    D_80063014->x20C = -1;
    D_80063014->x21C = 0;
    D_80063014->x220 = 0;
    D_80063014->x210 = 0;
    D_80063014->damage = 0;
    D_80063014->x234 = 0;
    D_80063014->x218 = D_80063014->flags;
    D_80063014->x260 = D_80063014->x3C;
    D_80063014->x224 = battle.actors[target].x56;
    D_80063014->x228 = battle.actors[target].status;
    D_80063014->x254 = battle.actors[target].level;
    D_80063014->x258 = battle.actors[target].hp;
    D_80063014->x25C = battle.actors[target].mp;
    D_80063014->slot = &units.slots[target];
    if (target < 3)
        D_80063014->member = &units.members[target];
    else
        D_80063014->member = (BattleMember *)-1;
    D_80063014->x248 = -1;
    D_80063014->x24C = -1;
    D_80063014->x250 = -1;
    battle_clear_statuses();
    if (!D_80063014->power)
        D_80063014->x224 = 0x33;
    if (battle_roll_hit()) {
        BattleCalc *d = D_80063014;
        c = d;
        d->x244 = 0;
        for (i = 0; i < 3; i++) {
            c->x238[i] = c->x80[i];
            if (!i && d->x228 & 0x4000)
                d->x238[0] = 0;
            d->x244 |= c->x238[i];
        }
    } else if (!D_80063014->power) {
        D_80063014->x218 |= 1;
    }
    D_80063014->x22C = battle_status_immune(D_80063014->target, 1, D_80063014->x238[1] & 1);
    c = D_80063014;
    if (c->x6C & 0x400) {
        if (!(c->x6C & 4))
            D_80063014->x210 = battle_stat_percent(target, battle.actors[target].defense, 2);
        else
            D_80063014->x210 = battle_stat_percent(target, battle.actors[target].mdefense, 3);
    }
    if (D_80063014->x210 > 0x200)
        D_80063014->x210 = 0x200;
    if (target >= 4)
        D_80063014->x20C = (short)scene.formation[target - 4].row;
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle", battle_setup_target);
#endif

void battle_clear_statuses(void)
{
    BattleCalc *c = D_80063014;
    c->x238[0] = 0;
    c->x238[1] = 0;
    c->x238[2] = 0;
    c->x244 = 0;
    c->x230 = 0;
    c->damage = 0;
}

void battle_action_message(int a)
{
    int s = 3;
    unsigned short buf[2];
    switch (D_80063014->kind) {
    case 2:
        s = 0x38;
        break;
    case 3:
        s = 0x36;
        break;
    case 13:
        s = 0x37;
        break;
    case 20:
        s = 0x35;
        break;
    }
    if (D_80063014->attacker < 3) {
        battle_command_call_b10f0(s);
        if (a != -1) {
            battle_show_text_all(a);
            battle_command_call_b10f0(0x3B);
        }
        if (s == 3)
            battle_command_call_b10f0(4);
    } else if (a != -1) {
        unsigned char b;
        buf[0] = D_80063014->attacker;
        buf[1] = 0xFFFF;
        b = units.slots[D_80063014->attacker].xF;
        if (b != 0xFF)
            buf[1] = b;
        battle_show_text(D_80063014->attacker, a, 1, buf);
    }
}

int battle_pay_mp(void)
{
    BattleCalc *c = D_80063014;
    int failed = 0, fail, mp;
    if (!(battle.actors[c->attacker].flags4 & 0x400) && c->script != 0x34) {
        fail = 0;
        if (c->xC8 & 0x80) {
            switch (c->kind) {
            case 2:
            case 3:
            case 13:
            case 21:
            case 22:
                fail = 1;
                break;
            case 32:
                if (D_80063014->mp_cost)
                    fail = 1;
                break;
            }
        }
        if (D_80063014->xC8 & 0x800) {
            switch (D_80063014->kind) {
            case 1:
            case 4:
                break;
            case 2:
            case 21:
                if (D_80063014->attack != 10)
                    fail = 1;
                break;
            case 32:
                if (D_80063014->mp_cost)
                    fail = 1;
                break;
            default:
                fail = 1;
            }
        }
        if (fail) {
            battle_action_message(-1);
            failed = 1;
        } else {
            int a = D_80063014->attacker;
            int cost;
            mp = battle.actors[a].mp;
            cost = D_80063014->mp_cost;
            if (mp >= cost) {
                battle.actors[a].mp = mp - cost;
            } else {
                battle_action_message(a < 3 ? 0x5B : 0x5C);
                failed = 1;
            }
        }
    }
    D_80063014->mp_cost = 0;
    return failed;
}

int battle_out_of_reach(int actor)
{
    int r = 0;
    if (D_80063014->x6C & 4) {
        if (battle.actors[actor].flags4 & 0x200)
            r = 1;
    } else if (battle.actors[actor].flags4 & 0x100)
        r = 1;
    return r;
}

int battle_untouchable(int actor)
{
    int r = 0;
    if (battle_out_of_reach(actor) || battle.actors[actor].status & 0x1004000)
        r = 1;
    return r;
}

#ifdef NON_MATCHING
/* The game works out mattack - mdefense (dead) and reloads D_80063014 after it: the draft keeps both with a dead
 * if/else on the difference; left: the hit chance load is scheduled later and D_80063014 goes to a1 not a0. */
int battle_roll_hit(void)
{
    BattleCalc *c = D_80063014;
    int hit = 1, chance = c->hit;
    int level = battle.actors[c->attacker].mattack - battle.actors[c->target].mdefense;
    unsigned int status = c->x80[0] | c->x80[1] | c->x80[2];
    if (level < 0)
        level = 0;
    else if (level > 0)
        level = 0;
    c = D_80063014;
    if ((c->x228 & 0x800) == status)
        chance = 0xFC;
    if ((c->x228 & 0x1000) == status)
        chance = 0xFC;
    if (c->target < 3 && status & 0x900100)
        chance = 0xFC;
    if (chance < 0xFC) {
        chance += chance * D_80063014->xE8 / 100;
        if ((D_80063014->x50 & 0xC) != 4 && D_80063014->target_count >= 2)
            chance = chance * 2 / 3;
        if (D_80063014->xAC)
            chance >>= 1;
        if ((VIEW(rand_below, int (*)(int))(100) & 0xFF) + 1 >= chance)
            hit = 0;
    }
    if (status & 1 && units.data.left >> D_80063014->target & 1)
        hit = 0;
    return hit;
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle", battle_roll_hit);
#endif

void battle_show_statuses_only(BattleHit *hit)
{
    BattleCalc *c = D_80063014;
    if ((c->x80[0] | c->x80[1] | c->x80[2]) & ~c->x22C && hit->x3 == -1)
        battle_show_hit(hit, -1, 0, -1, -1);
}

void battle_apply_damage(void)
{
    unsigned int old;
    BattleCalc *c;
    BattleActor *t = &battle.actors[D_80063014->target];
    unsigned int f = D_80063014->x220;
    int heal = f & 1;
    int bar;
    unsigned int n, mult;
    BattleMember *m;
    if (!D_80063014->damage)
        return;
    if (f & 4) {
        old = t->mp;
        t->mp = step_clamped(old, D_80063014->damage, t->max_mp, heal);
        return;
    }
    old = t->hp;
    t->hp = step_clamped(old, D_80063014->damage, t->max_hp, heal);
    if (!t->hp && old) {
        t->status |= 1;
        if (D_80063014->flags & 0x2000)
            battle_morph();
    }
    c = D_80063014;
    if (c->target >= 3 || c->attacker < 4 || heal || c->member->limit_level >= 4 ||
        units.slots[c->target].flags1 & 8)
        return;
    m = c->member;
    bar = m->limit_bar;
    mult = 0x100;
    if (!m->limit_need) {
        battle_set_error(0x22);
        return;
    }
    n = (unsigned int)c->damage * 300 / t->max_hp;
    if (c->x228 & 0x20)
        mult = 0x200;
    else if (c->x228 & 0x10)
        mult = 0x80;
    bar += n * mult / D_80063014->member->limit_need;
    if (bar >= 0x100)
        bar = 0xFF;
    D_80063014->member->limit_bar = bar;
}

void battle_queue_drain(int actor, int target, int n, int flags)
{
    int heal = D_80063014->x220 & 1;
    if (flags & 1) {
        if (target == D_80063014->target && D_80063014->x25C < n)
            n = D_80063014->x25C;
        if (heal)
            n = -n;
        units.slots[actor].mp_change -= n;
    }
    if (flags & 2) {
        if (target == D_80063014->target && D_80063014->x258 < n)
            n = D_80063014->x258;
        if (heal)
            n = -n;
        units.slots[actor].hp_change -= n;
    }
}

void battle_queue_damage(void)
{
    BattleCalc *c = D_80063014;
    int f = 2;
    int g;
    if (c->x220 & 4)
        f = 1;
    g = c->x6C & 0x20 ? 0 : 3;
    battle_queue_drain(c->xF4, c->target, c->damage, f | g);
}

void battle_index_formulas(void)
{
    unsigned int i;
    int n, start;
    for (n = 0, i = 0, start = 0; i < 30; i++) {
        if (n < 16) {
            if (i == start)
                D_800F495C[n++] = i;
            if (D_800E7BCC[i] == 8)
                start = i + 1;
        }
    }
}

static const unsigned char D_800A04B0[12] = {0x0A, 0x0B, 0x0C, 0x0D, 0x1E, 0x1F, 0x20, 0x21, 0x22, 0x7F, 0x03, 0x34};
static const unsigned char D_800A04BC[20] = {0x1E, 0x14, 0x3C, 0x1E, 0x7F, 0x7F, 0x0A, 0x64, 0x7F, 0x7F, 0x40, 0x40, 0x00, 0x00, 0x00, 0x00, 0x8B, 0x0D, 0x00, 0x00};
static const unsigned char D_800A04D0[16] = {0x0A, 0x19, 0x15, 0x0D, 0x10, 0x11, 0x03, 0x02, 0x0F, 0x1B, 0x14, 0x18, 0xFF, 0xFF, 0xFF, 0xFF};
void battle_run_formula(void)
{
    static void (*const ops[])(void) = {battle_magic_hit, battle_physical_hit, battle_critical, battle_hit_none,
                                        battle_hit_none, battle_hit_none, battle_manipulate, battle_hit_every_nth};
    BattleCalc *c = D_80063014;
    int i = D_800F495C[c->calc];
    void (*after)(void) = D_800E7BFC[c->modifier];
    int op;
    for (op = D_800E7BCC[i++]; op != 8; op = D_800E7BCC[i++])
        ops[op]();
    if (D_80063014->power && after) {
        battle_special_effect(0);
        after();
        battle_special_effect(1);
    }
}

void battle_decode_formula(void)
{
    BattleCalc *c = D_80063014;
    int f = c->formula;
    int kind;
    c->calc = (f & 0xF0) >> 4;
    c->modifier = f & 0xF;
    kind = D_800E7BEC[c->calc];
    if (kind & 1)
        c->x6C &= ~4;
    if (kind & 2)
        D_80063014->modifier |= 0x10;
    if (kind & 4) {
        D_80063014->xBC = D_800A04B0[D_80063014->modifier];
        D_80063014->modifier = 1;
    }
    c = D_80063014;
    if (c->x6C & 4)
        D_80063014->x4C = battle_stat_percent(c->attacker, battle.actors[c->attacker].mattack, 1);
    else
        D_80063014->x4C = battle_stat_percent(c->attacker, battle.actors[c->attacker].attack, 0);
}

int battle_barriers(int n)
{
    BattleCalc *c = D_80063014;
    if (c->x6C & 4) {
        if (c->x228 & 0x20000)
            c->x218 |= 0x8000;
    } else if (c->x228 & 0x10000) {
        c->x218 |= 0x4000;
    }
    if (D_80063014->x218 & 0xC000)
        n /= 2;
    if (D_80063014->xE8)
        n += n * D_80063014->xE8 / 100;
    return n;
}

int battle_split_damage(int n, int all)
{
    if (!all && (D_80063014->target_count < 2 || D_80063014->x50 & 0x80))
        all = 1;
    if (D_80063014->xAC)
        n >>= 1;
    else if (!all)
        n = n * 2 / 3;
    return n;
}

int battle_sadness(int n)
{
    if (D_80063014->x228 & 0x10)
        n -= n * 3 / 10;
    return n;
}

int battle_random_variance(int n)
{
    n = n * (VIEW(rand_byte, int (*)(void))() + 0xF01) >> 12;
    if (!n)
        n = 1;
    return n;
}

void battle_set_x218_2(void)
{
    D_80063014->x218 |= 2;
}

void battle_physical_damage(void)
{
    BattleCalc *c;
    int n, half;
    if (!(D_80063014->x6C & 0x2000))
        D_80063014->x220 |= 2;
    {
        BattleCalc *c = D_80063014;
        int atk = c->x4C;
        n = (c->x4 * atk / 32 * ((c->x4 + atk) / 32) + atk) * (0x200 - c->x210) * c->power / 8192;
        if (c->x220 & 2)
            n *= 2;
        if (c->xC8 & 0x800000) {
            n += n * 2;
            n >>= 1;
        }
        half = 0;
        if (battle.actors[c->target].flags4 & 0x40)
            half = 1;
        if (c->x50 & 0x20 || c->kind == 0x20) {
            if (battle.actors[c->attacker].flags4 & 0x40)
                half = 1;
        } else {
            half = 0;
        }
    }
    if (half)
        n /= 2;
    c = D_80063014;
    if (battle.actors[c->target].flags4 & 0x20)
        n /= 2;
    if (c->x234 & 1)
        n = n * battle.actors[c->target].x12 >> 3;
    if (c->xC8 & 0x800)
        n >>= 2;
    n = battle_sadness(n);
    n = battle_split_damage(n, 0);
    n = battle_barriers(n);
    if (D_80063014->xC8 & 0x1000)
        n = 0;
    D_80063014->damage = battle_random_variance(n);
}

void battle_magic_damage(void)
{
    BattleCalc *c = D_80063014;
    int single, n, base;
    base = (c->x4C + c->x4) * 6;
    single = (c->x50 & 0xC) == 4;
    n = base * (0x200 - c->x210) * c->power / 8192;
    n = battle_sadness(n);
    n = battle_split_damage(n, single);
    n = battle_barriers(n);
    D_80063014->damage = battle_random_variance(n);
}

void battle_damage_hp_share(void)
{
    BattleCalc *c;
    int n;
    if (D_80063014->x6C & 1)
        n = battle.actors[D_80063014->target].hp;
    else
        n = battle.actors[D_80063014->target].mp;
    c = D_80063014;
    n = n * c->power / 32;
    if (c->xAC)
        n >>= 1;
    c->damage = n;
}

void battle_damage_max_hp_share(void)
{
    BattleCalc *c;
    int n;
    if (D_80063014->x6C & 1)
        n = battle.actors[D_80063014->target].max_hp;
    else
        n = battle.actors[D_80063014->target].max_mp;
    c = D_80063014;
    n = n * c->power / 32;
    if (c->xAC)
        n >>= 1;
    c->damage = n;
}

void battle_cure_amount(void)
{
    BattleCalc *c = D_80063014;
    int n = 6 * (c->x4C + c->x4) + 22 * c->power;
    n = battle_split_damage(n, 0);
    n = battle_barriers(n);
    D_80063014->damage = battle_random_variance(n);
}

void battle_damage_power_x20(void)
{
    BattleCalc *c = D_80063014;
    c->damage = c->power * 20;
}

void battle_damage_item(void)
{
    BattleCalc *c = D_80063014;
    D_80063014->damage = battle_random_variance(c->power * (0x200 - c->x210) / 32);
}

void battle_affinity_absorb_or_cure(void)
{
    BattleCalc *c = D_80063014;
    if (c->x230 & 0x40)
        c->x230 = 1;
    else
        c->x230 = 0x80;
}

void battle_physical_double(void)
{
    BattleCalc *c = D_80063014;
    c->x4C = c->xD8 * 2;
    battle_physical_damage();
}

void battle_damage_shared(void)
{
    int n = count_bits(D_80063014->targets), r;
    r = 0;
    if (n)
        r = (D_80063014->power + (n - 1)) / n;
    D_80063014->damage = r;
}

void battle_damage_own_hp(void)
{
    BattleCalc *c = D_80063014;
    c->damage = units.slots[c->attacker].hp;
}

void battle_damage_hp_lost(void)
{
    BattleCalc *c = D_80063014;
    c->damage = battle.actors[c->attacker].max_hp - units.slots[c->attacker].hp;
}

void battle_damage_none_12(void)
{
}

void battle_damage_none_13(void)
{
}

void battle_damage_none_14(void)
{
}

void battle_damage_none_15(void)
{
}

void battle_damage_none_16(void)
{
}

void battle_damage_none_17(void)
{
}

#ifdef NON_MATCHING
/* The fill loop's two constants (0xFF, 3) loaded in the other order. */
void battle_dice(void)
{
    int dice[8];
    int count = D_80063014->x4 / 10;
    int i, k, sum, best, same, r;
    unsigned char *p;
    if (count < 2)
        count = 2;
    if (count >= 7)
        count = 6;
    for (i = 3, p = &scene.dice[3]; i >= 0; i--)
        *p-- = 0xFF;
    for (i = 0, sum = 0; i < count; i++) {
        r = VIEW(rand_below, int (*)(int))(6);
        dice[i] = r;
        sum += r + 1;
        if (i & 1)
            scene.dice[i / 2] = r << 4 | (scene.dice[i / 2] & 0xF);
        else
            scene.dice[i / 2] = r | 0xF0;
        rand_next_cursor();
    }
    best = 0;
    for (i = 0; i < 6; i++) {
        same = 0;
        for (k = 0; k < count; k++) {
            if (dice[k] == i)
                same++;
        }
        if (best < same)
            best = same;
    }
    sum = sum * (100 * best);
    D_80063014->damage = sum;
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle", battle_dice);
#endif

void battle_damage_save_word(void)
{
    D_80063014->damage = D_8009D2A2 + (D_8009D2A3 << 8);
}

void battle_damage_leave_one(void)
{
    BattleCalc *c = D_80063014;
    c->damage = battle.actors[c->target].hp - 1;
}

void battle_damage_play_time(void)
{
    volatile unsigned int *time = &D_8009D264;
    int minutes = *time / 60;
    D_80063014->damage = minutes / 60 * 100 + minutes % 60;
}

void battle_damage_kills(void)
{
    BattleCalc *c = D_80063014;
    int kills = 0;
    if (c->target < 3)
        kills = units.members[c->target].character->kills;
    c->damage = kills * 10;
}

void battle_damage_materia(void)
{
    int n = 0, i;
    int target = D_80063014->target;
    if (target < 3) {
        Character *ch = units.members[target].character;
        for (i = 0; i < 8; i++) {
            if (ch->weapon_materia[i] != -1)
                n++;
            if (ch->armor_materia[i] != -1)
                n++;
        }
    }
    D_80063014->damage = n * 1111;
}

#ifdef NON_MATCHING
/* The enemy loop's counter and rate registers swapped (a1/a2). */
void battle_affinities(unsigned int elements, unsigned int statuses, int actor, unsigned int *out, int a, int b)
{
    int i, e, r;
    unsigned int j;
    BattleEnemy *enemy;
    for (i = 0; i < 8; i++) {
        out[i] = 0;
        out[i + 8] = 0;
    }
    if (actor < 3) {
        PartyMember *m = &members[actor];
        out[4] = m->elements[1];
        out[5] = m->elements[2];
        out[6] = m->elements[3];
    } else if (actor >= 4) {
        enemy = &units.data.enemies[(short)scene.formation[actor - 4].row];
        for (j = 0; j < 8; j++) {
            e = enemy->elements[j];
            r = enemy->element_rates[j];
            if (e != 0xFF)
                out[e / 32 * 8 + r] |= 1 << e % 32;
        }
    }
    out[13] |= battle_status_immune(actor, a, b);
    if (a && battle.actors[actor].status & 0x100000) {
        out[6] |= 0x1FF;
        out[5] |= 0x7E00;
    }
    out[6] |= battle.actors[actor].x26;
    out[5] |= battle.actors[actor].x54;
    if (out[5] & 0x10 || out[13] & 8) {
        out[5] |= 0x10;
        out[13] |= 8;
    }
    for (i = 0; i < 8; i++) {
        out[i] &= elements;
        out[i + 8] &= statuses;
        if (i == 5 && out[13] != statuses)
            out[13] = 0;
    }
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle", battle_affinities);
#endif

int battle_first_affinity(int actor, unsigned int elements, unsigned int statuses)
{
    unsigned int out[16];
    int i;
    battle_affinities(elements, statuses, actor, out, 0, 0);
    for (i = 0; i < 8; i++) {
        if (out[i] & elements || out[i + 8] & statuses)
            break;
    }
    if (i == 8)
        i = 3;
    return i;
}

void battle_affinities_for(int actors, unsigned int elements, unsigned int statuses)
{
    unsigned int unused[16]; /* the game's frame holds 64 bytes it never touches */
    int i, found = 0, r;
    for (i = 0; i < 10; i++) {
        battle.actors[i].xB = 3;
        if (actors >> i & 1) {
            r = battle_first_affinity(i, elements, statuses);
            if (r != 3) {
                battle.actors[i].xB = r;
                found |= 1 << i;
            }
        }
    }
    battle.xE = found;
}

void battle_target_affinities(void)
{
    unsigned int out[16];
    unsigned short bits = 0;
    unsigned int statuses = 0, elements;
    int i;
    elements = D_80063014->x44;
    for (i = 0; i < 3; i++)
        statuses |= D_80063014->x80[i];
    {
        BattleCalc *e = D_80063014;
        int b = e->x80[1] & 1;
        battle_affinities(elements, statuses, e->target, out, e->command != 4, b);
    }
    if (D_80063014->power && out[13])
        out[13] = 0;
    for (i = 0; i < 16; i++) {
        if (out[i])
            bits |= 1 << i % 8;
    }
    {
        BattleCalc *d = D_80063014;
        d->x230 = bits;
        if (!(d->x6C & 0x80))
            d->x230 = 0;
    }
}

#ifdef NON_MATCHING
/* The dex+50 value in v1, not v0 (registers only). */
void battle_set_atb_speed(int actor)
{
    unsigned int status = battle.actors[actor].status;
    int speed = 0;
    int step = 0;
    int fill;
    unsigned short atb;

    if ((int)status < 0) {
        switch (units.data.mode) {
        case 0:
        case 3:
            status |= 0x400;
            break;
        case 1:
            status |= 0x2000000;
            break;
        }
    }
    if (!(status & 0x401)) {
        speed = units.data.speed;
        step = 0x22;
        if (!(status & 0x200)) {
            speed <<= 1;
            step = 0x44;
            if (status & 0x100) {
                speed <<= 1;
                step = 0x88;
            }
        }
    }
    if (actor < 3)
        fill = battle_stat_percent(actor, battle.actors[actor].dex, 5) + 0x32;
    else
        fill = battle.actors[actor].dex;
    fill = speed * fill / units.data.speed_div;
    atb = fill;
    if (status & 0x2004004)
        atb = 0;
    units.slots[actor].x0 = speed;
    units.slots[actor].speed = atb;
    units.slots[actor].xA = step;
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle", battle_set_atb_speed);
#endif

void battle_timer_start(int actor, int status, int set)
{
    int i = battle_timer_index(status);

    if (i >= 0)
        units.slots[actor].x10[i] = D_800A04BC[i];
}

void battle_timer_stop(int actor, int status, int set)
{
    int i = battle_timer_index(status);

    if (i < 0)
        return;
    units.slots[actor].x10[i] = 0;
    if (0xD8B >> i & 1)
        battle_actor_refresh(actor);
}

void battle_status_speed(int actor, int status, int set)
{
    battle_set_atb_speed(actor);
}

#ifdef NON_MATCHING
/* `sh t0,34(sp)` scheduled before the call's setup, not in the jal delay slot. */
void battle_status_death(int actor, int status, int set)
{
    unsigned short got[2];
    unsigned short n;
    int other;

    if (actor >= 3) {
        battle.actors[actor].flags4 &= ~0x18;
    } else {
        units.members[actor].limit_bar = 0;
        if (units.slots[actor].flags1 & 8) {
            units.slots[actor].flags1 &= ~8;
            battle.actors[actor].flags4 &= ~0x10;
            battle_queue_own_action(actor, 3, 0, 0, 0, 0, 0);
        }
        battle.actors[actor].max_hp = units.members[actor].max_hp;
        battle_queue_push(2, actor, 0x18, 0);
    }
    other = units.members[actor].x6;
    if (other >= 4)
        battle.actors[other].status &= ~0x400000;
    battle.actors[actor].hp = 0;
    battle_status_speed(actor, status, set);
    units.slots[actor].x6 = 0;
    units.data.held[actor].kind = 0xFF;
    VIEW(battle_pairs_flush, void (*)(int))(actor);
    for (other = 15; other >= 0; other--)
        units.slots[actor].x10[other] = 0;
    for (other = 7; other >= 0; other--)
        units.slots[actor].x20[other] = 0;
    if (!(units.data.left >> actor & 1)) {
        n = battle.actors[actor].x50;
        if (n) {
            battle.actors[actor].x50 = 0;
            got[0] = n;
            save_gil.gil += n;
            battle_show_text(10, 0x54, 1, &got[0]);
        }
        n = battle.actors[actor].x52;
        if (n != 0xFFFF) {
            battle.actors[actor].x52 = 0xFFFF;
            got[1] = n;
            battle_queue_push(0, D_80063014->attacker, 3, n);
            battle_show_text(10, 0x52, 1, &got[1]);
        }
    }
    battle_queue_push(0, actor, 2, 0);
    battle_actor_refresh(actor);
    battle_drop_queued(actor, 1);
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle", battle_status_death);
#endif

void battle_status_life(int actor, int status, int set)
{
    if (!battle.actors[actor].hp)
        battle.actors[actor].hp = battle.actors[actor].max_hp;
    if (actor >= 3)
        battle.actors[actor].flags4 |= 0x18;
    battle.actors[actor].flags4 &= ~0x2000;
    scene.places[actor].x4 = units.slots[actor].x2B;
    battle_status_speed(actor, status, set);
    if (battle.actors[actor].status & 0x200000)
        battle_timer_start(actor, 0x15, 1);
    if (battle.actors[actor].status & 0x800000)
        battle_queue_push(0, actor, 8, 0);
    units.data.x1E9C &= ~(1 << actor);
}

void battle_status_stop_turn(int actor, int status, int set)
{
    if (!(battle.actors[actor].status & 0x2804444))
        battle_queue_push(0, actor, 6, 0);
    if (!(battle.actors[actor].status & 0x2004404) && units.data.ready >> actor & 1 && units.data.held[actor].kind != 0xFF) {
        battle_queue_request(&units.data.held[actor]);
        units.data.held[actor].kind = 0xFF;
    }
}

void battle_status_tell_8(int actor, int status, int set)
{
    battle_queue_push(0, actor, 8, 0);
}

void battle_status_stop_unless(int actor, int status, int set)
{
    if (!(battle.actors[actor].status & 0x800040)) {
        battle_queue_push(0, actor, 9, 0);
        battle_status_stop_turn(actor, status, set);
    }
}

void battle_status_set_timed(int actor, int status, int set)
{
    battle_status_speed(actor, status, set);
    battle_timer_start(actor, status, set);
    battle_queue_push(0, actor, 4, 0);
    battle.actors[actor].status &= ~0x400000;
    if (status == 0xE)
        battle.actors[actor].status &= 0xF7FF7FB3;
}

void battle_status_clear_timed(int actor, int status, int set)
{
    battle_status_speed(actor, status, set);
    battle_timer_stop(actor, status, set);
    battle_status_stop_turn(actor, status, set);
}

void battle_status_tell_15(int actor, int status, int set)
{
    battle_queue_push(2, actor, 0x15, 0xF);
}

void battle_status_regen(int actor, int status, int set)
{
    unsigned int s = battle.actors[actor].status;
    int step = battle.actors[actor].max_hp >> 5;
    int n = 0;

    if ((int)s < 0 && units.data.mode == 1)
        s |= 0x8000000;
    if (s & 0x8000)
        n += step;
    if (s & 0x8000000)
        n -= step;
    units.slots[actor].x6 = n;
    if (set)
        battle_timer_start(actor, status, set);
    else
        battle_timer_stop(actor, status, 0);
}

void battle_status_x28(int actor, int status, int set)
{
    units.slots[actor].reflects = 3;
}

void battle_status_by_mode(int actor, int status, int set)
{
    switch (units.data.mode) {
    case 1:
        battle_status_regen(actor, status, set);
    case 0:
    case 3:
        if (set)
            battle_status_set_timed(actor, status, set);
        else
            battle_status_clear_timed(actor, status, 0);
    }
    if (units.data.mode == 3)
        battle.actors[actor].state16 = set ? 0x13 : 0;
}

void battle_status_manipulate(int actor, int status, int set)
{
    int i;

    battle_queue_push(0, actor, 0xA, set);
    if (set) {
        battle_clear_menu_actor(actor);
        return;
    }
    for (i = 0; i < 3; i++) {
        if (units.members[i].x6 == actor) {
            units.members[i].x6 = 0;
            battle_queue_push(0, i, 6, 0);
        }
    }
    battle_actor_refresh(actor);
}

void battle_status_refresh(int actor, int status, int set)
{
    battle_actor_refresh(actor);
}

int battle_status_update(void)
{
    int changed = 0;
    int i, bit, set;
    unsigned int s, old, m, diff, mask, done;
    unsigned char h;

    for (i = 0; i < 10; i++)
        if (battle.actors[i].status & 1)
            battle.actors[i].status &= units.slots[i].x34 | 0x80001801;
    for (i = 0; i < 10; i++) {
        s = battle.actors[i].status;
        old = battle.actors[i].x44;
        battle.actors[i].x44 = s;
        done = 0;
        if (battle.actors[i].present == -1)
            continue;
        if (old != s) {
            m = 1;
            diff = old ^ s;
            for (bit = 0; bit < 32; bit++, m <<= 1) {
                if (!(m & diff))
                    continue;
                set = (m & s) != 0;
                h = set ? D_800E7CBC[bit] : D_800E7CDC[bit];
                if (h == 0xFF)
                    continue;
                mask = (1 << h) & ~0x6000;
                if (done & mask)
                    continue;
                done |= mask;
                D_800E7C7C[h](i, bit, set);
            }
        }
        if (battle.actors[i].x44 != battle.actors[i].status)
            changed = 1;
    }
    return changed;
}

int battle_timer_index(int status)
{
    int found = -1;
    int i;

    for (i = 0; i < 16; i++)
        if (D_800A04D0[i] == status)
            found = i;
    return found;
}

unsigned int battle_status_immune(int actor, int a, int b)
{
    unsigned int m = units.slots[actor].x34;
    unsigned int s;

    if (units.slots[actor].flags1 & 8)
        m |= 0x800840;
    if (a) {
        s = battle.actors[actor].status;
        if (s & 0x20000000)
            m |= 0x5FFFFFFF;
        if (s & 0x10000000)
            m |= 1;
    }
    if (battle.actors[actor].status & 0x1000000)
        m |= 0x7FFFFFFF;
    if (m & 0x300)
        m |= 0x300;
    if (actor < 3 && b)
        m &= ~1;
    if (battle.actors[actor].flags4 & 0x1000)
        m |= 1;
    if (m & 1)
        m |= 0x200000;
    if (!(D_80063014->x6C & 0x80))
        m = 0;
    return m;
}

void battle_resolve_targets(void)
{
    unsigned int alive = scene.targets;
    int flags = D_80063014->x50;
    int all;
    int party, confused, actor;
    int gone;
    unsigned int mask;
    unsigned short *side;
    int i;

    if (!(D_80063014->flags & 0x1000000)) {
        alive &= scene.active;
        if ((D_80063014->x6C & 0x900) != 0x900)
            alive |= scene.dead & ~units.data.left;
    } else {
        alive |= scene.dead;
    }
    gone = (D_80063014->targets ^ alive) & D_80063014->targets;
    if (gone)
        for (i = 0; i < 10; i++)
            if (gone >> i & 1 && units.slots[i].xC != 0xFF)
                D_80063014->targets |= 1 << units.slots[i].xC;
    if (!flags) {
        D_80063014->targets = 1 << D_80063014->attacker;
    } else if (flags & 0x40) {
        D_80063014->targets = scene.active & ~scene.dead;
    } else {
        all = 0;
        confused = 0;
        actor = D_80063014->attacker;
        party = 0;
        if (flags & 2)
            party = 1;
        if (actor < 4)
            party ^= 1;
        if (D_80063014->kind != 3 && D_80063014->kind != 0x14) {
            if (battle.actors[actor].status & 0x400040)
                party ^= 1;
            if (battle.actors[actor].status & 0x40)
                confused = 1;
        }
        if ((flags & 0xC) == 4)
            all = 1;
        if (D_80063014->xAC) {
            all = 1;
            flags |= 4;
        }
        mask = party ? 0xF : 0x3F0;
        if (confused) {
            D_80063014->targets = mask;
            if (!(D_80063014->flags & 0x200))
                D_80063014->targets = rand_bit(mask);
        }
        if (flags & 0x10)
            alive &= mask;
        else if (flags & 0x20)
            alive &= scene.uncovered;
        actor = D_80063014->attacker;
        mask &= alive;
        D_80063014->targets &= alive;
        if (!(D_80063014->flags & 0x200000)) {
            if ((D_80063014->targets && count_bits(D_80063014->x94) >= 2) || all) {
                if (D_80063014->targets & 0xF)
                    alive &= 0xF;
                else
                    alive &= 0x3F0;
                if (!(D_80063014->targets & scene.sides[0]))
                    alive &= ~scene.sides[0];
                if (!(D_80063014->targets & scene.sides[2]))
                    alive &= ~scene.sides[2];
                D_80063014->targets = alive;
            }
            if (!D_80063014->targets) {
                if (flags & 4)
                    if (flags & 8)
                        if (!(D_80063014->flags & 0x200))
                            mask = rand_bit(mask);
                D_80063014->targets = mask;
            }
            if (!(flags & 4) || (D_80063014->flags & 0x100200) == 0x100200)
                D_80063014->targets = rand_bit(D_80063014->targets);
        }
        if (D_80063014->targets & scene.sides[0] && D_80063014->targets & scene.sides[2]) {
            side = &scene.sides[rand_byte() & 2];
            D_80063014->targets &= *side;
            D_80063014->xEC &= *side;
        }
    }
    if (!D_80063014->x94)
        D_80063014->x94 = D_80063014->targets;
}

int battle_atb_ticks(int actor)
{
    return D_800F49F8[D_800F499C][actor] >> 12;
}

#ifdef NON_MATCHING
/* Register allocation and spills in the loop (the target keeps &actors[0].hp in s7, ticks and the slow ticks on the
 * stack). */
void battle_atb_spend(void)
{
    int bank = D_800F499C;
    int *fill = D_800F49A8[bank];
    int *step = D_800F49F8[bank];
    int *clock = &D_800F49A0[bank];
    int ticks, slow, fast, regen, t, j, f, s;
    int i;
    int hp, max;
    unsigned char *timer;

    ticks = *clock >> 13;
    *clock &= 0x1FFF;
    D_800F499C ^= 1;
    for (i = 0; i < 10; i++) {
        f = *fill;
        s = *step;
        slow = D_800F4A48[i] + f;
        D_800F4A48[i] = slow & 0x1FFF;
        fast = D_800F4A70[i] + s;
        D_800F4A70[i] = fast & 0xFFF;
        regen = D_800F4A98[i] + f * units.slots[i].x6;
        D_800F4A98[i] = regen & 0x7FFF;
        *fill = 0;
        *step = 0;
        slow >>= 13;
        fast >>= 12;
        regen >>= 15;
        if (!(battle.actors[i].status & 1)) {
            hp = battle.actors[i].hp + regen;
            max = battle.actors[i].max_hp;
            if (hp < 0) {
                battle.actors[i].status |= 1;
                battle_actor_hit(i, i, 1);
                battle_run_setup_ai();
                hp = 0;
            } else if (hp > max) {
                hp = max;
            }
            battle.actors[i].hp = hp;
        }
        timer = units.slots[i].x10;
        for (j = 0; j < 16; j++, timer++) {
            t = *timer;
            if (!t)
                continue;
            switch (j) {
            case 0:
                t -= ticks;
                break;
            case 2:
            case 3:
                t -= fast;
                break;
            default:
                t -= slow;
                break;
            }
            if (t < 0)
                t = 0;
            if (!t)
                battle_queue_push(2, i, j, j);
            *timer = t;
        }
        fill++;
        step++;
    }
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle", battle_atb_spend);
#endif

void battle_timer_step(void)
{
    int i;
    int *fill, *step;

    fill = D_800F49A8[D_800F499C];
    step = D_800F49F8[D_800F499C];
    D_800F49A0[D_800F499C] += units.data.speed;
    for (i = 0; i < 10; i++) {
        fill[i] += units.slots[i].x0;
        step[i] += units.slots[i].xA;
    }
}

#ifdef NON_MATCHING
/* The fill pointer's and loop registers; battle.flags read through a volatile extern D_800F83D0 so it isn't
 * hoisted. */
void battle_store_party_hp(void)
{
    int i;
    int *fill = D_800F49A8[D_800F499C];
    int hp, mp, a, b, f;

    for (i = 0; i < 3; i++) {
        f = *fill;
        hp = units.slots[i].hp + (units.slots[i].x6 * f >> 15);
        a = units.slots[i].x10[4];
        b = units.slots[i].x10[5];
        mp = units.slots[i].mp;
        if (hp < 0)
            hp = 0;
        else if (hp > battle.actors[i].max_hp)
            hp = battle.actors[i].max_hp;
        a -= f >> 13;
        b -= f >> 13;
        if (a < 0)
            a = 0;
        if (b < 0)
            b = 0;
        if (!(battle.flags & 2)) {
            members[i].hp = hp;
            members[i].mp = mp;
        }
        members[i].pad1C[0] = a * 2;
        members[i].pad1C[1] = b * 2;
        fill++;
    }
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle", battle_store_party_hp);
#endif

void battle_magic_hit(void)
{
    BattleActor *user = &battle.actors[D_80063014->attacker];
    BattleCalc *a;
    int chance, hit, ev, tev, r;

    battle_rows();
    chance = -1;
    if (D_80063014->x234 & 1)
        chance = 0xFF;
    if (D_80063014->x230 & 0x63)
        chance = 0xFF;
    if (D_80063014->x228 & 0x2404445) {
        if (D_80063014->x228 & 4)
            D_80063014->x238[1] |= 4;
        if (D_80063014->x228 & 0x40)
            D_80063014->x238[1] |= 0x40;
        chance = 0xFF;
        if (D_80063014->x228 & 0x400000)
            D_80063014->x238[1] |= 0x400000;
    }
    if (D_80063014->x218 & 0x20)
        chance = 0xFF;
    hit = D_80063014->x260 + battle_stat_percent(D_80063014->attacker, user->dex, 5) / 4;
    ev = battle_evade_term(D_80063014->attacker);
    tev = battle_evade_term(D_80063014->target);
    if (chance == -1)
        chance = battle_hit_less30(hit + ev - tev);
    if (chance <= 0)
        chance = 1;
    r = VIEW(rand_below, int (*)(int))(100);
    a = D_80063014;
    if (r < battle.actors[a->attacker].luck / 4)
        chance = 0xFF;
    else if (a->attacker >= 4 && a->target < 3 && r < battle.actors[a->target].luck / 4)
        chance = 0;
    if (battle_rand_percent() < chance)
        battle_turn_target();
    else
        D_80063014->x218 |= 1;
}

void battle_physical_hit(void)
{
    BattleCalc *a = D_80063014;
    int hit = a->x260;
    int bonus = a->x4 - battle.actors[a->target].level / 2;
    int evade = VIEW(rand_below, int (*)(int))(100);
    int roll = VIEW(rand_below, int (*)(int))(100) + 1;

    if (hit >= 0xFF)
        return;
    if (D_80063014->x230 & 0x63)
        return;
    if (!(D_80063014->x6C & 0x200) && D_80063014->x228 & 0x40000)
        return;
    if (!D_80063014->x80[0] && D_80063014->x228 & 0x2004445)
        return;
    hit = battle_hit_less30(hit);
    a = D_80063014;
    if (evade < battle.actors[a->target].x4D || roll >= hit + bonus)
        a->x218 |= 1;
}

void battle_critical(void)
{
    BattleCalc *a = D_80063014;
    int user = a->attacker;
    int target = a->target;
    int chance;

    if (a->x218 & 1)
        return;
    chance = 0xFF;
    if (!(a->xC8 & 0x40000000)) {
        chance = (a->x4 + battle.actors[user].luck - battle.actors[target].level) / 4;
        if (user < 3)
            chance += units.extra[user].weapon7;
    }
    if (battle_rand_percent() <= chance)
        D_80063014->x220 |= 2;
}

void battle_hit_every_nth(void)
{
    BattleCalc *a = D_80063014;

    if (a->x3C && a->x254 % a->x3C)
        a->x218 |= 1;
}

void battle_manipulate(void)
{
    unsigned short args[2];
    int ok = 0;
    int target = D_80063014->target;
    int i, user, chance, level;
    BattleCalc *a;

    for (i = 0; i < 3; i++)
        if (units.members[i].x6 == target)
            break;
    if (i == 3 && target >= 4) {
        a = D_80063014;
        user = a->attacker;
        if (user < 3 && !units.members[user].x6 && !(a->x228 & 0x400000) && units.slots[target].speed &&
            !(a->x230 & 0x20)) {
            level = a->x254 - 50;
            chance = a->x4 - level;
            if (chance < 0)
                chance = 0;
            if (a->target_count >= 2)
                chance = chance * 4 / 5;
            if (a->xAC)
                chance >>= 1;
            if (a->x230 & 2)
                chance = 0xFF;
            if (units.slots[user].special == 5 && chance < 100)
                chance = 100;
            if (VIEW(rand_below, int (*)(int))(100) < chance)
                ok = 1;
        }
    }
    if (ok) {
        args[1] = 0xFFFF;
        args[0] = target;
        if (units.slots[target].xF != 0xFF)
            args[1] = units.slots[target].xF;
        units.members[D_80063014->attacker].x6 = target;
        battle_show_text(D_80063014->attacker, 0x5A, 1, args);
        D_80063014->xE4 = -1;
    } else {
        D_80063014->x218 |= 1;
    }
}

void battle_hit_none(void)
{
}

int battle_evade_term(int actor)
{
    return battle_stat_percent(actor, actor < 4 ? (battle.actors[actor].dex >> 2) + battle.actors[actor].defense_pct
                                         : battle.actors[actor].defense_pct, 4);
}

void battle_rows(void)
{
    int user_side = 0, target_side = 0, flip = 0;
    BattleCalc *a = D_80063014;
    unsigned int ubit = 1 << a->attacker;
    unsigned int tbit = 1 << a->target;
    unsigned int back = ubit & -((battle.actors[a->attacker].flags4 & 0x80) != 0);
    unsigned int old;
    int i, v;

    if (battle.actors[a->target].flags4 & 0x80)
        back |= tbit;
    old = back;
    for (i = 0; i < 3; i++) {
        if (scene.sides[i] & ubit)
            user_side = i;
        if (scene.sides[i] & tbit)
            target_side = i;
    }
    if (user_side == 1) {
        v = 0;
        switch (target_side) {
        case 0:
            v = 1;
        case 2:
            if (back & ubit)
                v ^= 1;
            if (v)
                back ^= ubit;
        }
    }
    if (ubit & back)
        flip ^= 1;
    if (tbit & back)
        flip ^= 1;
    if (user_side != target_side && !flip) {
        back ^= tbit;
        D_80063014->x234 |= 1;
    }
    back ^= old;
    if (back & ubit)
        battle.actors[D_80063014->attacker].flags4 ^= 0x80;
    if (back & tbit)
        D_80063014->x234 |= 2;
}

void battle_turn_target(void)
{
    if (D_80063014->x234 & 2)
        battle.actors[D_80063014->target].flags4 ^= 0x80;
}

int battle_hit_less30(int hit)
{
    if (hit < 0xFF && D_80063014->xC8 & 0x20)
        hit -= hit * 3 / 10;
    return hit;
}

int battle_faces_enemies(int actor)
{
    unsigned int s = battle.actors[actor].status;
    int n = actor < 4;

    if (s & 0x40)
        n++;
    if (s & 0x400000)
        n++;
    return n & 1;
}

int battle_enemy_item(BattleEnemy *e, int kind, int sure, int factor)
{
    int item = 0xFFFF;
    int i, rate, chance;
    BattleEnemy *p = e;

    for (i = 0; i < 4; i++) {
        rate = p->rates[i];
        if ((rate & ~0x3F) != kind)
            continue;
        chance = rate & 0x3F;
        if (sure)
            chance = 0x100;
        else
            chance = chance * factor / 256;
        if (chance >= (rand_byte() & 0x3F)) {
            item = p->items[i];
            break;
        }
    }
    return item;
}

void battle_show_text(int actor, int text, int n, unsigned short *args)
{
    battle_queue_action(actor, 2, n, battle_store_text(battle_text_unpacked(text), args) + 0x100);
}

void battle_show_text_all(int text)
{
    battle_queue_action(10, 2, 1, text);
}

void battle_actor_refresh(int actor)
{
    battle_queue_action(actor, 5, 0, 0);
}

int battle_hp_critical(int actor)
{
    return battle.actors[actor].hp <= battle.actors[actor].max_hp >> 2;
}

void battle_queue_own_action(int actor, int script, int command, int effect, int x6, int x4, int x8)
{
    BattleAction *r = battle_new_action();
    BattleHit *t = battle_new_record();

    r->kind = 1;
    r->camera = -1;
    r->attacker = actor;
    r->script = script;
    r->command = command;
    r->effect = effect;
    r->x4 = 0;
    r->x6 = x6;
    t->actor = actor;
    t->x1 = actor;
    t->x2 = 0x33;
    t->flags = x4;
    t->status = x8;
    battle_end_records();
}

int battle_attack_index(int id)
{
    int i;

    for (i = 0; i < 32; i++)
        if (units.data.attack_ids[i] == id)
            break;
    if (i == 32)
        battle_set_error(0x20);
    return i;
}

int battle_stat_percent(int actor, int stat, int n)
{
    return stat + stat * units.slots[actor].x20[n] / 100;
}

void battle_add_percent(int actor, int delta, int mask)
{
    int i, v;

    for (i = 0; i < 8; i++) {
        if (!(mask >> i & 1))
            continue;
        v = units.slots[actor].x20[i] + delta;
        if (v > 100)
            v = 100;
        if (v < -100)
            v = -100;
        units.slots[actor].x20[i] = v;
    }
}

#ifdef NON_MATCHING
/* Nor/srl use v1,v1 instead of v0 then v1. */
int battle_type_normal(void)
{
    int type = units.data.type;
    int ok = 0;

    if (type < 3)
        ok = type >= 0;
    return ok;
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle", battle_type_normal);
#endif

void battle_drop_queued(int actor, int prio)
{
    int i;

    for (i = 0; i < 64; i++)
        if (units.data.queue[i].actor == actor && units.data.queue[i].kind != 0xFF && units.data.queue[i].kind >= prio)
            units.data.queue[i].actor = -1;
}

#ifdef NON_MATCHING
/* Registers only (the target loads D_800F4AC4 into a2 first). */
unsigned short battle_ai_read_u16(void)
{
    int lo = D_800F4AC0[D_800F4AC4->pc++];
    int hi = D_800F4AC0[D_800F4AC4->pc++];

    return lo | hi << 8;
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle", battle_ai_read_u16);
#endif

int battle_ai_address(int actor, int addr, void **base)
{
    if (addr < 0x2000) {
        *base = D_800F87F0[actor];
    } else if (addr < 0x4000) {
        *base = &battle;
        addr -= 0x2000;
    } else {
        *base = &battle.actors[actor];
        addr -= 0x4000;
    }
    return addr;
}

#ifdef NON_MATCHING
/* The offset in v1 in the target, a0 here (registers only). */
void battle_ai_store(int actor, int size, int addr, int value)
{
    unsigned char *base;
    unsigned char *p;
    int off = battle_ai_address(actor, addr, (void **)&base);

    switch (size) {
    case 0:
        p = base + (off >> 3);
        *p &= ~(1 << (off & 7));
        if (value)
            *p |= 1 << (off & 7);
        break;
    case 1:
        base[off / 8] = value;
        break;
    case 2:
        ((short *)base)[off / 16] = value;
        break;
    case 3:
        base += off / 32 * 4;
        *(int *)base = value;
        break;
    }
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle", battle_ai_store);
#endif

#ifdef NON_MATCHING
/* The same register choice as sub_800B141C. */
int battle_ai_load(int actor, int size, int addr)
{
    unsigned char *base;
    int v;
    int off = battle_ai_address(actor, addr, (void **)&base);

    switch (size) {
    case 0:
        v = base[off >> 3] >> (off & 7) & 1;
        break;
    case 1:
        v = base[off >> 3];
        break;
    case 2:
        v = ((unsigned short *)base)[off >> 4];
        break;
    case 3:
        v = ((int *)base)[off >> 5];
        break;
    }
    return v;
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle", battle_ai_load);
#endif

void battle_ai_push(int size, unsigned int v)
{
    switch (size) {
    case 3:
        D_800F4AC4->stack[--D_800F4AC4->sp] = v;
        v >>= 8;
    case 2:
        D_800F4AC4->stack[--D_800F4AC4->sp] = v;
        v >>= 8;
    case 0:
    case 1:
        D_800F4AC4->stack[--D_800F4AC4->sp] = v;
    }
}

void battle_ai_push_operand(int type)
{
    int size;
    int i, kind;

    kind = type >> 4;
    size = type & 0xF;
    switch (kind) {
    case 0:
        battle_ai_push(size, D_800F4AC4->values[0][0]);
        break;
    case 1:
        battle_ai_push(2, D_800F4AC4->values[0][0]);
        break;
    case 2:
        for (i = 10; i > 0; i--)
            if (D_800F4AC4->mask[0] >> (i - 1) & 1)
                battle_ai_push(size, D_800F4AC4->values[0][i - 1]);
        battle_ai_push(2, D_800F4AC4->mask[0]);
        break;
    }
    D_800F4AC4->stack[--D_800F4AC4->sp] = type;
}

unsigned int battle_ai_pop(int size)
{
    unsigned int v = 0;

    switch (size) {
    case 3:
        v = D_800F4AC4->stack[D_800F4AC4->sp++];
    case 2:
        v <<= 8;
        v |= D_800F4AC4->stack[D_800F4AC4->sp++];
    case 0:
    case 1:
        v <<= 8;
        v |= D_800F4AC4->stack[D_800F4AC4->sp++];
    }
    return v;
}

int battle_ai_pop_operand(int n)
{
    AIState *s = D_800F4AC4;
    int type = s->stack[s->sp++];
    int size = type & 0xF;
    int i, v;

    s->kind[n] = type >> 4;
    s->size[n] = size;
    switch (type >> 4) {
    case 0:
        s->mask[n] = 0x3FF;
        v = battle_ai_pop(size);
        for (i = 9; i >= 0; i--)
            D_800F4AC4->values[n][i] = v;
        break;
    case 1:
        D_800F4AC4->values[n][0] = battle_ai_pop(2);
        break;
    case 2:
        D_800F4AC4->mask[n] = battle_ai_pop(2);
        for (i = 0; i < 10; i++)
            if (D_800F4AC4->mask[n] >> i & 1)
                D_800F4AC4->values[n][i] = battle_ai_pop(size);
        break;
    }
    return type;
}

int battle_ai_peek_operand(int n)
{
    int sp = D_800F4AC4->sp;
    int type = battle_ai_pop_operand(n);

    D_800F4AC4->sp = sp;
    return type;
}

unsigned int battle_ai_arith(int i, int j)
{
    AIState *s = D_800F4AC4;
    unsigned int a = s->values[0][i];
    unsigned int b = s->values[1][j];
    unsigned int r = 0;

    switch (s->op) {
    case 0x30:
        r = a + b;
        break;
    case 0x31:
        r = a - b;
        break;
    case 0x32:
        r = a * b;
        break;
    case 0x33:
        r = a / b;
        break;
    case 0x34:
        r = a % b;
        break;
    case 0x35:
        r = a & b;
        break;
    case 0x36:
        r = a | b;
        break;
    case 0x37:
        r = ~a;
        break;
    }
    return r;
}

int battle_ai_compare(int i, int j)
{
    AIState *s = D_800F4AC4;
    unsigned int a = s->values[0][i];
    unsigned int b = s->values[1][j];
    int r = 0;

    switch (s->op) {
    case 0x40:
        if (a == b)
            r = 1;
        break;
    case 0x41:
        if (a != b)
            r = 1;
        break;
    case 0x42:
        if (a >= b)
            r = 1;
        break;
    case 0x43:
        if (a <= b)
            r = 1;
        break;
    case 0x44:
        if (a > b)
            r = 1;
        break;
    case 0x45:
        if (a < b)
            r = 1;
        break;
    }
    return r;
}

int battle_ai_any(int n)
{
    unsigned short any = 0;
    int i;

    for (i = 0; i < 10; i++)
        if (D_800F4AC4->mask[n] >> i & 1 && D_800F4AC4->values[n][i])
            any |= 1 << i;
    return any != 0;
}

int battle_ai_first(int n)
{
    AIState *s = D_800F4AC4;
    int done = 0;
    int i, v;

    if (s->kind[n] == 2) {
        v = 0;
        for (i = 0; i < 10; i++) {
            if (s->mask[n] >> i & 1) {
                v = s->values[n][i];
                break;
            }
        }
        D_800F4AC4->mask[n] = 0x3FF;
        for (i = 9; i >= 0; i--)
            D_800F4AC4->values[n][i] = v;
        done = 1;
    }
    return done;
}

#ifdef NON_MATCHING
/* In the target GCC cross-jumped every push into one `jal sub_800B16D0; j end` (and a shared `sw v0,0x2C(v1)`);
 * this C's tails merge differently, so the blocks and registers drift. Behaviour checked operation by operation
 * against the asm. */
void battle_run_ai_script(int actor, unsigned char *script, int arg)
{
    int args[82]; /* the debug print's, which this build doesn't print */
    int done = 0;
    int i, j, n, type, addr, size;
    unsigned int bits, v, best;
    unsigned char c;
    AIState *s;

    D_800F4AC0 = script;
    D_800F4AC4 = (AIState *)D_80063014;
    D_800F4AC4->x0 = actor;
    D_800F4AC4->pc = 0;
    D_800F4AC4->sp = 0x200;
    do {
        s = D_800F4AC4;
        s->low = (s->op = D_800F4AC0[s->pc++]) & 0xF;
        switch (s->group = s->op >> 4) {
        case 0: /* push a variable */
            addr = battle_ai_read_u16();
            if (addr >= 0x4000) {
                for (i = 0; i < 10; i++)
                    D_800F4AC4->values[0][i] = battle_ai_load(i, D_800F4AC4->op, addr);
                D_800F4AC4->mask[0] = 0x3FF;
                battle_ai_push_operand(D_800F4AC4->low + 0x20);
            } else {
                D_800F4AC4->values[0][0] = battle_ai_load(D_800F4AC4->x0, D_800F4AC4->op, addr);
                battle_ai_push_operand(D_800F4AC4->op);
            }
            break;
        case 1: /* push its address */
            D_800F4AC4->values[0][0] = battle_ai_read_u16();
            battle_ai_push_operand(D_800F4AC4->op);
            break;
        case 3: /* arithmetic */
            s = D_800F4AC4;
            s->size[1] = 0;
            s->kind[1] = 0;
            s->mask[1] = 0x3FF;
            if (s->low != 7)
                battle_ai_pop_operand(1);
            battle_ai_pop_operand(0);
            for (i = 0; i < 10; i++)
                if ((D_800F4AC4->mask[0] & D_800F4AC4->mask[1]) >> i & 1)
                    D_800F4AC4->values[0][i] = battle_ai_arith(i, i);
            s = D_800F4AC4;
            size = s->size[0];
            if (size < s->size[1])
                size = s->size[1];
            if (s->kind[0] || s->kind[1]) {
                size |= 0x20;
                s->mask[0] &= s->mask[1];
            }
            battle_ai_push_operand(size);
            break;
        case 4: /* comparisons: a mask of the scene.places that pass, or a truth value */
            bits = 0;
            battle_ai_pop_operand(1);
            battle_ai_pop_operand(0);
            for (i = 0; i < 10; i++)
                if ((D_800F4AC4->mask[0] & D_800F4AC4->mask[1]) >> i & 1 && battle_ai_compare(i, i))
                    bits |= 1 << i;
            s = D_800F4AC4;
            if (!s->kind[0] && !s->kind[1]) {
                s->values[0][0] = bits != 0;
                battle_ai_push_operand(0);
            } else {
                D_800F4AC4->values[0][0] = bits;
                battle_ai_push_operand(2);
            }
            break;
        case 5: /* logical and, or, not */
            switch (D_800F4AC4->low) {
            case 0:
                battle_ai_pop_operand(1);
                battle_ai_pop_operand(0);
                v = battle_ai_any(1);
                v &= battle_ai_any(0);
                D_800F4AC4->values[0][0] = v;
                battle_ai_push_operand(0);
                break;
            case 1:
                battle_ai_pop_operand(1);
                battle_ai_pop_operand(0);
                v = battle_ai_any(1);
                v |= battle_ai_any(0);
                D_800F4AC4->values[0][0] = v;
                battle_ai_push_operand(0);
                break;
            case 2:
                battle_ai_pop_operand(0);
                D_800F4AC4->values[0][0] = !battle_ai_any(0);
                battle_ai_push_operand(0);
                break;
            }
            break;
        case 6: /* push a 1-, 2- or 3-byte constant */
            s = D_800F4AC4;
            n = 0;
            s->values[0][0] = 0;
            switch (s->low) {
            case 2:
                s->values[0][0] = D_800F4AC0[s->pc + 2] << 16;
                n++;
            case 1:
                D_800F4AC4->values[0][0] |= D_800F4AC0[D_800F4AC4->pc + 1] << 8;
                n++;
            case 0:
                s = D_800F4AC4;
                s->values[0][0] |= D_800F4AC0[s->pc];
                s->pc += n + 1;
                battle_ai_push_operand(D_800E7CFC[n]);
                break;
            }
            break;
        case 7: /* jumps, end, pop */
            switch (D_800F4AC4->low) {
            case 0:
                addr = battle_ai_read_u16();
                battle_ai_pop_operand(0);
                battle_ai_first(0);
                if (!D_800F4AC4->values[0][0])
                    D_800F4AC4->pc = addr;
                break;
            case 1:
                addr = battle_ai_read_u16();
                battle_ai_pop_operand(1);
                battle_ai_first(1);
                battle_ai_peek_operand(0);
                battle_ai_first(0);
                if (D_800F4AC4->values[0][0] != D_800F4AC4->values[1][0])
                    D_800F4AC4->pc = addr;
                break;
            case 2:
                D_800F4AC4->pc = battle_ai_read_u16();
                break;
            case 3:
                done = 1;
                break;
            case 4:
                battle_ai_pop_operand(0);
                break;
            case 5:
                battle_ai_pop_operand(0);
                if (arg >= 0)
                    battle_set_ai_character(arg, D_800F4AC4->values[0][0]);
                break;
            }
            break;
        case 8: /* masks and random numbers */
            switch (D_800F4AC4->low) {
            case 0:
                battle_ai_peek_operand(0);
                if (D_800F4AC4->kind[0] == 1)
                    break;
                type = battle_ai_pop_operand(0);
                battle_ai_pop_operand(1);
                s = D_800F4AC4;
                s->mask[0] &= s->values[1][0];
                battle_ai_push_operand(type);
                break;
            case 1:
                D_800F4AC4->values[0][0] = battle_rand_u16();
                battle_ai_push_operand(2);
                break;
            case 2:
                battle_ai_pop_operand(0);
                D_800F4AC4->values[0][0] = battle_random_bit(D_800F4AC4->values[0][0]);
                battle_ai_push_operand(2);
                break;
            case 3:
                type = 1;
                battle_ai_pop_operand(0);
                if (battle_ai_first(0))
                    type = D_800F4AC4->size[0];
                else
                    D_800F4AC4->values[0][0] = battle_count_bits16(D_800F4AC4->values[0][0] & 0x3FF);
                battle_ai_push_operand(type);
                break;
            case 4:
                best = 0;
                bits = 0;
                battle_ai_pop_operand(0);
                s = D_800F4AC4;
                for (i = 0; i < 10; i++) {
                    if (!(s->mask[0] >> i & 1))
                        continue;
                    v = s->values[0][i];
                    if (v == best) {
                        bits |= 1 << i;
                    } else if (v > best) {
                        best = v;
                        bits = 1 << i;
                    }
                }
                D_800F4AC4->values[0][0] = bits & 0xFFFF;
                battle_ai_push_operand(2);
                break;
            case 5:
                best = 0xFFFFFF;
                bits = 0;
                battle_ai_pop_operand(0);
                s = D_800F4AC4;
                for (i = 0; i < 10; i++) {
                    if (!(s->mask[0] >> i & 1))
                        continue;
                    v = s->values[0][i];
                    if (v == best) {
                        bits |= 1 << i;
                    } else if (v < best) {
                        best = v;
                        bits = 1 << i;
                    }
                }
                D_800F4AC4->values[0][0] = bits & 0xFFFF;
                battle_ai_push_operand(2);
                break;
            case 6:
                battle_ai_pop_operand(0);
                D_800F4AC4->values[0][0] = battle_attack_x4(D_800F4AC4->values[0][0]);
                battle_ai_push_operand(2);
                break;
            case 7:
                battle_ai_pop_operand(0);
                D_800F4AC4->values[0][0] = 1 << D_800F4AC4->values[0][0];
                battle_ai_push_operand(2);
                break;
            }
            break;
        case 9: /* store, attacks, text, copies */
            switch (D_800F4AC4->low) {
            case 0:
                battle_ai_pop_operand(0);
                battle_ai_first(0);
                battle_ai_pop_operand(1);
                s = D_800F4AC4;
                addr = s->values[1][0];
                size = s->size[1];
                if ((unsigned int)addr >= 0x4000) {
                    battle_ai_pop_operand(1);
                    bits = battle_ai_load(D_800F4AC4->x0, D_800F4AC4->size[1], D_800F4AC4->values[1][0]);
                    for (i = 0; i < 10; i++)
                        if (1 << i & bits)
                            battle_ai_store(i, size, addr, D_800F4AC4->values[0][0]);
                } else {
                    battle_ai_store(s->x0, size, addr, s->values[0][0]);
                }
                break;
            case 1:
                battle_ai_pop_operand(0);
                break;
            case 2:
                battle_ai_pop_operand(1);
                battle_ai_pop_operand(0);
                battle_ai_queue_attack(highest_bit(battle.xC), D_800F4AC4->values[0][0], D_800F4AC4->values[1][0]);
                break;
            case 3:
                n = battle_store_text(D_800F4AC0 + D_800F4AC4->pc, (unsigned short *)&battle.x34);
                battle_ai_queue_attack(D_800F4AC4->x0, 0x21, n + 0x100);
                s = D_800F4AC4;
                while ((c = D_800F4AC0[s->pc++]) != 0xFF)
                    if (c >= 0xEA && c <= 0xF1)
                        s->pc += 2;
                break;
            case 4:
                battle_ai_pop_operand(1);
                battle_ai_pop_operand(0);
                for (j = 0; j < 10; j++) {
                    if (D_800F4AC4->values[1][0] & 1 << j) {
                        for (i = 0; i < 10; i++)
                            if (D_800F4AC4->values[0][0] & 1 << i)
                                battle_copy_actor(i, j);
                        break;
                    }
                }
                break;
            case 5:
                battle_ai_pop_operand(1);
                battle_ai_pop_operand(0);
                battle_save_byte(D_800F4AC4->values[0][0], D_800F4AC4->values[1][0]);
                break;
            case 6:
                battle_ai_pop_operand(1);
                battle_ai_pop_operand(0);
                battle_affinities_for(D_800F4AC4->values[0][0], D_800F4AC4->values[1][0], 0);
                break;
            }
            break;
        case 10: /* debug output, compiled out */
            switch (D_800F4AC4->low) {
            case 0:
                s = D_800F4AC4;
                n = D_800F4AC0[s->pc++];
                args[0] = (int)(D_800F4AC0 + s->pc);
                while (D_800F4AC0[s->pc++])
                    ;
                for (i = 0; i < n; i++) {
                    battle_ai_pop_operand(0);
                    battle_ai_first(0);
                    args[i + 1] = D_800F4AC4->values[0][0];
                }
                break;
            case 1:
                battle_ai_pop_operand(1);
                battle_ai_pop_operand(0);
                break;
            }
            break;
        }
    } while (!done);
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle", battle_run_ai_script);
#endif

#ifdef NON_MATCHING
/* Register allocation of the four masks, store scheduling. */
void battle_ai_setup_masks(int actor, int prio, int x)
{
    unsigned short side, other, side_m, other_m, t, m;

    D_800F4AC8 = prio;
    D_800F4ACC = x;
    if (actor < 0)
        return;
    t = battle.party & scene.active2;
    m = scene.dead;
    side = t & ~m;
    side_m = t & m;
    t = scene.active2 & battle.enemies;
    other = t & ~m;
    other_m = t & m;
    if (battle_faces_enemies(actor)) {
        t = side;
        side = other;
        other = t;
        t = side_m;
        side_m = other_m;
        other_m = t;
    }
    battle.xC = 1 << actor;
    side &= ~units.data.x1E8A;
    battle.x10 = other;
    battle.x12 = other_m;
    battle.x16 = side_m;
    battle.x14 = side;
    battle.xE = side;
    battle.x38 = save_gil.gil;
    battle.x1C = scene.targets & battle.present;
}
#else
INCLUDE_ASM("asm/overlay/battle/nonmatchings/battle", battle_ai_setup_masks);
#endif

void battle_ai_queue_attack(short actor, short command, short attack)
{
    BattleQueue q;
    unsigned char commands[2] = {3, 0xD};
    unsigned char bases[2] = {0x38, 0x48};
    unsigned short targets;
    unsigned int i;

    for (i = 0; i < 2; i++)
        if (command == commands[i])
            attack -= bases[i];
    if (command == 0x20)
        attack = battle_attack_index(attack);
    targets = battle.xE;
    battle.actors[actor].x18 = targets;
    q.kind = D_800F4AC8;
    q.actor = actor;
    q.command = command;
    q.attack = attack;
    q.targets = targets;
    battle_queue_request(&q);
}

int battle_attack_x4(int id)
{
    unsigned short v = 0;
    BattleAttack *p;

    if (id < 0xFFFF) {
        p = battle_attack_record(id);
        if (p)
            v = p->mp;
    }
    return v;
}

void battle_save_byte(int dir, int i)
{
    switch (dir) {
    case 0:
        battle.x2 = D_8009D288[i];
        break;
    case 1:
        D_8009D288[i] = battle.x2;
        break;
    }
}

void battle_copy_actor(int dst, int src)
{
    int i;

    units.slots[src].xC = dst;
    units.slots[src].x34 |= 1;
    battle.actors[dst].hp = battle.actors[src].hp;
    battle.actors[dst].mp = battle.actors[src].mp;
    battle.actors[dst].status = battle.actors[src].status;
    battle.actors[dst].x44 = battle.actors[src].x44;
    units.slots[dst].x6 = units.slots[src].x6;
    units.slots[dst].reflects = units.slots[src].reflects;
    units.slots[dst].flags1 = units.slots[src].flags1;
    for (i = 0; i < 16; i++)
        units.slots[dst].x10[i] = units.slots[src].x10[i];
    for (i = 0; i < 8; i++)
        units.slots[dst].x20[i] = units.slots[src].x20[i];
    battle_set_atb_speed(dst);
    battle_actor_refresh(dst);
}

BattleAttack *battle_attack_record(int id)
{
    BattleAttack *p = 0;
    int i;

    if (id < 0x100) {
        p = &spell_data[id];
    } else {
        for (i = 0; i < 32; i++) {
            if (units.data.attack_ids[i] == id) {
                p = &units.data.attacks[i];
                break;
            }
        }
    }
    return p;
}

unsigned char battle_rand_byte(void)
{
    return rand_byte();
}

unsigned short battle_rand_u16(void)
{
    return VIEW(rand_u16, unsigned short (*)(void))();
}

int battle_rand_percent(void)
{
    return battle_rand_u16() * 99 / 0xFFFF + 1;
}

int battle_damage_spread(int x)
{
    return x * (battle_rand_byte() + 0xF01) >> 12;
}

int battle_count_bits16(unsigned short mask)
{
    int n = 0;

    for (; mask; mask >>= 1)
        if (mask & 1)
            n++;
    return n;
}

unsigned short battle_random_bit(unsigned short mask)
{
    unsigned short bit = 0;
    int n = battle_count_bits16(mask);

    if (n) {
        bit = 1;
        n = battle_rand_byte() % n;
        for (; bit; bit <<= 1)
            if (mask & bit && --n < 0)
                break;
    }
    return bit;
}

