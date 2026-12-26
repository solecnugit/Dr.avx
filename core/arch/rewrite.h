/**
 * @file rewrite.h
 * @author yue tang (ytang@stu.ecnu.edu.cn)
 *
 * @copyright Copyright (c) 2024
 */

/*
 * rewrite.h -- instr rewriting utilities and helper functions
 */

#ifndef _REWRITE_H_
#define _REWRITE_H_ #include "globals_api.h"

#include "rewrite_utils.h"

/* ======================================== *
 * rewrite functions signature
 * ======================================== */

instr_t * /* 0 */
rw_func_empty(dcontext_t *dcontext, instrlist_t *ilist, instr_t *instr, app_pc instr_start);

instr_t * /* invalid */
rw_func_invalid(dcontext_t *dcontext, instrlist_t *ilist, instr_t *instr, app_pc instr_start);

instr_t *
rw_func_scalar_move(dcontext_t *dcontext, instrlist_t *ilist, instr_t *instr, app_pc instr_start);

instr_t *
rw_func_half_move(dcontext_t *dcontext, instrlist_t *ilist, instr_t *instr, app_pc instr_start);

instr_t *
rw_func_shuffle(dcontext_t *dcontext, instrlist_t *ilist, instr_t *instr, app_pc instr_start);

instr_t *
rw_func_align(dcontext_t *dcontext, instrlist_t *ilist, instr_t *instr, app_pc instr_start);

instr_t *
rw_func_int_to_scalar(dcontext_t *dcontext, instrlist_t *ilist, instr_t *instr, app_pc instr_start);

instr_t *
rw_func_stream(dcontext_t *dcontext, instrlist_t *ilist, instr_t *instr, app_pc instr_start);

instr_t *
rw_func_scalar_to_int(dcontext_t *dcontext, instrlist_t *ilist, instr_t *instr, app_pc instr_start);

instr_t *
rw_func_scalar_compare(dcontext_t *dcontext, instrlist_t *ilist, instr_t *instr, app_pc instr_start);

instr_t * /* 30 */
rw_func_vmovmskps(dcontext_t *dcontext, instrlist_t *ilist, instr_t *instr, app_pc instr_start);

instr_t * /* 31 */
rw_func_vmovmskpd(dcontext_t *dcontext, instrlist_t *ilist, instr_t *instr, app_pc instr_start);

instr_t *
rw_func_vector_fp(dcontext_t *dcontext, instrlist_t *ilist, instr_t *instr, app_pc instr_start);

instr_t *
rw_func_half_fp(dcontext_t *dcontext, instrlist_t *ilist, instr_t *instr, app_pc instr_start);

instr_t *
rw_func_narrow(dcontext_t *dcontext, instrlist_t *ilist, instr_t *instr, app_pc instr_start);

instr_t *
rw_func_packed_convert(dcontext_t *dcontext, instrlist_t *ilist, instr_t *instr, app_pc instr_start);

instr_t *
rw_func_scalar_fp(dcontext_t *dcontext, instrlist_t *ilist, instr_t *instr, app_pc instr_start);

instr_t *
rw_func_shift(dcontext_t *dcontext, instrlist_t *ilist, instr_t *instr, app_pc instr_start);

instr_t *
rw_func_widen(dcontext_t *dcontext, instrlist_t *ilist, instr_t *instr, app_pc instr_start);

instr_t *
rw_func_gather(dcontext_t *dcontext, instrlist_t *ilist, instr_t *instr, app_pc instr_start);

instr_t * /* 442 */
rw_func_vpgatherqd(dcontext_t *dcontext, instrlist_t *ilist, instr_t *instr, app_pc instr_start);

instr_t *
rw_func_broadcast_group(dcontext_t *dcontext, instrlist_t *ilist, instr_t *instr, app_pc instr_start);

instr_t *
rw_func_broadcast(dcontext_t *dcontext, instrlist_t *ilist, instr_t *instr, app_pc instr_start);

/*==========================================
 * k regs manipulation instructions start
 *=========================================*/

instr_t * /* 472-475 */
rw_func_kmov(dcontext_t *dcontext, instrlist_t *ilist, instr_t *instr, app_pc instr_start);

instr_t * /* 476-522 */
rw_func_kmask(dcontext_t *dcontext, instrlist_t *ilist, instr_t *instr, app_pc instr_start);

instr_t *
rw_func_vpmovmask(dcontext_t *dc, instrlist_t *ilist, instr_t *instr, app_pc instr_start);

/*==========================================
 * k regs manipulation instructions end
 *=========================================*/

instr_t *
rw_func_scalar_to_uint(dcontext_t *dcontext, instrlist_t *ilist, instr_t *instr, app_pc instr_start);

instr_t *
rw_func_vector_lane(dcontext_t *dc, instrlist_t *ilist, instr_t *instr, app_pc instr_start);

instr_t *
rw_func_masked_move(dcontext_t *dcontext, instrlist_t *ilist, instr_t *instr, app_pc instr_start);

instr_t *
rw_func_integer(dcontext_t *dcontext, instrlist_t *ilist, instr_t *instr, app_pc instr_start);

instr_t *
rw_func_conflict_detection(dcontext_t *dcontext, instrlist_t *ilist, instr_t *instr, app_pc instr_start);

instr_t *
rw_func_vpcmp(dcontext_t *dcontext, instrlist_t *ilist, instr_t *instr, app_pc instr_start);

instr_t *
rw_func_shufbit(dcontext_t *dcontext, instrlist_t *ilist, instr_t *instr, app_pc instr_start);

instr_t *
rw_func_gf2p8affine(dcontext_t *dcontext, instrlist_t *ilist, instr_t *instr, app_pc instr_start);

instr_t *
rw_func_aes(dcontext_t *dcontext, instrlist_t *ilist, instr_t *instr, app_pc instr_start);

instr_t *
rw_func_vpternlog(dcontext_t *dcontext, instrlist_t *ilist, instr_t *instr, app_pc instr_start);

instr_t *
rw_func_compress_expand(dcontext_t *dcontext, instrlist_t *ilist, instr_t *instr, app_pc instr_start);
instr_t *
rw_func_double_shift(dcontext_t *dcontext, instrlist_t *ilist, instr_t *instr, app_pc instr_start);
instr_t *
rw_func_multishift(dcontext_t *dcontext, instrlist_t *ilist, instr_t *instr, app_pc instr_start);

instr_t *
rw_func_perm_dq(dcontext_t *dcontext, instrlist_t *ilist, instr_t *instr, app_pc instr_start);

instr_t *
rw_func_perm_bw(dcontext_t *dcontext, instrlist_t *ilist, instr_t *instr, app_pc instr_start);

instr_t *
rw_func_scalar_insert(dcontext_t *dc, instrlist_t *ilist, instr_t *instr, app_pc instr_start);

instr_t* /* 653 */
rw_func_vpextr_(dcontext_t* dcontext, instrlist_t* ilist, instr_t* instr, app_pc instr_start);

instr_t *
rw_func_scatter(dcontext_t *dcontext, instrlist_t *ilist, instr_t *instr, app_pc instr_start);

instr_t *
rw_func_unary_fp(dcontext_t *dcontext, instrlist_t *ilist, instr_t *instr, app_pc instr_start);

instr_t *
rw_func_shuffle_lanes(dcontext_t *dcontext, instrlist_t *ilist, instr_t *instr, app_pc instr_start);

/**
 * @brief binary rewriting driver
 */
instr_t *
exec_rewrite_avx512_instr(dcontext_t *dcontext, instrlist_t *ilist, instr_t *instr, app_pc instr_start);

void
exec_rewrite_avx512_bb(dcontext_t *dcontext, instrlist_t *ilist);

void
verify_avx512_bb(dcontext_t *dcontext, instrlist_t *ilist);

/* DR's decoder does not know every AVX-512 extension. An EVEX instruction it
 * cannot decode stops the program with the "dravx: unimplemented" line
 * instead of a forged SIGILL; anything else returns.
 */
void
rewrite_check_undecodable(dcontext_t *dcontext, app_pc pc);

/* Code that can make a ZMM0-15 upper half nonzero was built or ran; the first
 * call schedules the cache reset that turns VEX upper-zero marks on. */
void
rewrite_zmm_upper_live(void);

/* A full cache reset calls this once it has translated every thread and
 * deleted every block: from then on every block gets the marks. */
void
rewrite_zmm_upper_reset(void);

/* Whether the marks are wanted but still off. Then no thread but a vfork
 * child may enter the cache: this reschedules the reset, and the caller tries
 * it again. */
bool
rewrite_zmm_marks_pending(dcontext_t *dcontext);

/* Before a vfork syscall: false while the marks are wanted, and then the
 * caller retries the syscall later; otherwise counts the vfork until
 * rewrite_vfork_end, which d_r_dispatch calls after the syscall. */
bool
rewrite_vfork_begin(dcontext_t *dcontext);

void
rewrite_vfork_end(dcontext_t *dcontext);

/* With reset_pending_lock held: whether no reset may start, because a vfork
 * parent may be unable to take the reset's suspend signal or detach began. */
bool
rewrite_reset_barred(void);

/* Before detach suspends every thread: a vfork parent could never acknowledge
 * the suspend, and a reset suspends every thread too. This stops new vforks
 * and resets, and waits until no vfork is in flight and no reset runs. A
 * vfork child may still vfork, since its parent waits for it. */
void
rewrite_vfork_bar(void);

/* While the marks are off, a block ends right after instr when it has a
 * ZMM0-15 destination: this appends a call that asks for the marks and sets
 * EXIT_REASON_ZMM_UPPER, and returns true; the block must end in a special
 * exit. */
bool
rewrite_zmm_exit(dcontext_t *dcontext, instrlist_t *ilist, instr_t *instr);

/* Call that after a ZMM0-15 write, a sigreturn or an XRSTOR changed the
 * ZMM0-15 upper halves in TLS: while the marks are off, a thread whose
 * upper halves are then not all zero goes dirty. */
void
rewrite_check_zmm_upper(dcontext_t *dcontext);

/* For a dirty thread, the block of its own, with the marks, that d_r_dispatch
 * enters for next_tag: unlinked, invisible and with stored translations, so
 * every exit returns to d_r_dispatch. Returns NULL, and ends dirty mode, once
 * the upper halves are zero again or the marks are on. */
fragment_t *
rewrite_dirty_fragment(dcontext_t *dcontext);

/* Whether f is one of dcontext's dirty-mode blocks, which are never linked. */
bool
rewrite_is_dirty_fragment(dcontext_t *dcontext, fragment_t *f);

/* fragment_delete calls this so the table drops a deleted block. */
void
rewrite_dirty_forget(dcontext_t *dcontext, fragment_t *f);

/* Deletes dcontext's dirty-mode blocks, at a reset or, with exiting, at
 * thread exit, which also frees the table. */
void
rewrite_dirty_free(dcontext_t *dcontext, bool exiting);

/* XSAVE, XSAVEC, XSAVEOPT and XRSTOR, whose AVX-512 components dravx copies. */
bool
rewrite_is_xstate_op(instr_t *instr);

/* Append a call after instr that copies those components. Returns whether
 * the block must end in a special exit with EXIT_REASON_ZMM_UPPER. */
bool
rewrite_xstate_op(dcontext_t *dcontext, instrlist_t *ilist, instr_t *instr);

/* Fill a signal frame's standard-format xstate of size bytes with those
 * components, or with load set copy them back from it. */
void
rewrite_xstate_signal(dcontext_t *dcontext, byte *xstate, uint size, uint64 features,
                      bool load);

/* Allocate and free the rewriter's code-cache-reachable constants. */
void
rewrite_init(void);

void
rewrite_exit(void);

/* At a fault on instruction fault of the rebuilt ilist, put the program's
 * values of the registers and flags a rewritten sequence borrowed into mc. */
void
rewrite_restore_fault_state(dcontext_t *dcontext, instrlist_t *ilist, instr_t *fault,
                            priv_mcontext_t *mc);

/* Whether inst is a meta instruction of a rewritten sequence, whose state
 * rewrite_restore_fault_state recovers. */
bool
rewrite_is_expansion(dcontext_t *dcontext, instr_t *inst);

/**
 * @typedef instr_rewrite_func_t
 * @brief Typedef for instruction rewrite function pointers.
 */
typedef instr_t *(instr_rewrite_func_t)(dcontext_t *, instrlist_t *, instr_t *, app_pc);

/**
 * @var rewrite_funcs
 * @brief Array of function pointers to instruction rewrite functions.
 *
 * This array maps opcode identifiers to their corresponding instruction rewrite
 * functions. Each entry in the array is a pointer to a function that handles the
 * rewriting of a specific AVX512 instruction. The functions are of type
 * instr_rewrite_func_t, which is a function pointer type taking parameters: a pointer to
 * the dynamic context (`dcontext_t`), a pointer to the instruction list (`instrlist_t`),
 * a pointer to the instruction (`instr_t`), and the start address of the instruction in
 * the application code (`app_pc`).
 *
 * The array indices correspond to opcode identifiers defined for AVX512 instructions.
 * For opcodes that do not have a specific rewrite function, the `rw_func_empty` function
 * is used as a placeholder. This function performs no operation and is intended for
 * unimplemented or unnecessary rewrites.
 *
 * @note This array is part of the binary rewriting driver which is not fully implemented.
 *
 * Usage Example:
 *   instr_rewrite_func_t *rewrite_function = rewrite_funcs[opcode];`
 *   rewrite_function(dcontext, ilist, instr, instr_start);
 *
 * @see instr_rewrite_func_t, rw_func_empty, exec_rewrite_avx512_instr
 */
extern instr_rewrite_func_t *rewrite_funcs[];

#endif /* _REWRITE_H_ */
