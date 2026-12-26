/**
 * @file rewrite.c
 * @author yue tang (ytang@stu.ecnu.edu.cn)
 *
 * @copyright Copyright (c) 2024
 *
 */

/*
 * rewrite.c -- rewriter used for single instr
 */

#include "rewrite.h"
#include "../fcache.h"
#include "../fragment.h"
#include "../link.h"
#include "../monitor.h"
#include "arch.h"
#include "arch_exports.h"
#include "decode.h"
#include "decode_private.h"
#include "disassemble.h"
#include "disassemble_api.h"
#include "dr_ir_utils.h"
#include "dr_tools.h"
#include "globals_api.h"
#include "globals_shared.h"
#include "include/dr_defines.h"
#include "include/dr_ir_macros_x86.h"
#include "include/dr_ir_opcodes_x86.h"
#include "instr.h"
#include "instr_api.h"
#include "instr_create_api.h"
#include "instr_create_shared_api.h"
#include "instrlist_api.h"
#include "opnd.h"
#include "opnd_api.h"
#include "rewrite_utils.h"
// #include "rewrite_analysis.h"
#include <sys/types.h>

dr_zmm_map_ymm_pair_t zmm_to_ymm_pair_mappings[MCXT_NUM_SIMD_SLOTS];
dr_ymm_map_ymm_t ymm_to_ymm_mappings[MCXT_NUM_SIMD_SLOTS];

/**
 * NOTE: replace one rw_func_empty with the actual rewrite function name, once that
 * function implemented
 */

/**
 * @brief rewrite_func
 *
 */
instr_rewrite_func_t *rewrite_funcs[] = {
    /* 1 OP_AVX512_vmovss */ rw_func_scalar_move,
    /* 2 OP_AVX512_vmovsd */ rw_func_scalar_move,
    /* 3 OP_AVX512_vmovups */ rw_func_masked_move,
    /* 4 OP_AVX512_vmovupd */ rw_func_masked_move,
    /* 5 OP_AVX512_vmovlps */ rw_func_half_move,
    /* 6 OP_AVX512_vmovsldup */ rw_func_shuffle,
    /* 7 OP_AVX512_vmovlpd */ rw_func_half_move,
    /* 8 OP_AVX512_vmovddup */ rw_func_shuffle,
    /* 9 OP_AVX512_vunpcklps */ rw_func_shuffle,
    /* 10 OP_AVX512_vunpcklpd */ rw_func_shuffle,
    /* 11 OP_AVX512_vunpckhps */ rw_func_shuffle,
    /* 12 OP_AVX512_vunpckhpd */ rw_func_shuffle,
    /* 13 OP_AVX512_vmovhps */ rw_func_half_move,
    /* 14 OP_AVX512_vmovshdup */ rw_func_shuffle,
    /* 15 OP_AVX512_vmovhpd */ rw_func_half_move,
    /* 16 OP_AVX512_vmovaps */ rw_func_masked_move,
    /* 17 OP_AVX512_vmovapd */ rw_func_masked_move,
    /* 18 OP_AVX512_vcvtsi2ss */ rw_func_int_to_scalar,
    /* 19 OP_AVX512_vcvtsi2sd */ rw_func_int_to_scalar,
    /* 20 OP_AVX512_vmovntps */ rw_func_stream,
    /* 21 OP_AVX512_vmovntpd */ rw_func_stream,
    /* 22 OP_AVX512_vcvttss2si */ rw_func_scalar_to_int,
    /* 23 OP_AVX512_vcvttsd2si */ rw_func_scalar_to_int,
    /* 24 OP_AVX512_vcvtss2si */ rw_func_scalar_to_int,
    /* 25 OP_AVX512_vcvtsd2si */ rw_func_scalar_to_int,
    /* 26 OP_AVX512_vucomiss */ rw_func_scalar_compare,
    /* 27 OP_AVX512_vucomisd */ rw_func_scalar_compare,
    /* 28 OP_AVX512_vcomiss */ rw_func_scalar_compare,
    /* 29 OP_AVX512_vcomisd */ rw_func_scalar_compare,
    /* 30 OP_AVX512_vmovmskps */ rw_func_vmovmskps,
    /* 31 OP_AVX512_vmovmskpd */ rw_func_vmovmskpd,
    /* 32 OP_AVX512_vsqrtps */ rw_func_vector_fp,
    /* 33 OP_AVX512_vsqrtss */ rw_func_scalar_fp,
    /* 34 OP_AVX512_vsqrtpd */ rw_func_vector_fp,
    /* 35 OP_AVX512_vsqrtsd */ rw_func_scalar_fp,
    /* 36 OP_AVX512_vrsqrtps */ rw_func_empty,
    /* 37 OP_AVX512_vrsqrtss */ rw_func_empty,
    /* 38 OP_AVX512_vrcpps */ rw_func_empty,
    /* 39 OP_AVX512_vrcpss */ rw_func_empty,
    /* 40 OP_AVX512_vandps */ rw_func_vector_fp,
    /* 41 OP_AVX512_vandpd */ rw_func_vector_fp,
    /* 42 OP_AVX512_vandnps */ rw_func_vector_fp,
    /* 43 OP_AVX512_vandnpd */ rw_func_vector_fp,
    /* 44 OP_AVX512_vorps */ rw_func_vector_fp,
    /* 45 OP_AVX512_vorpd */ rw_func_vector_fp,
    /* 46 OP_AVX512_vxorps */ rw_func_vector_fp,
    /* 47 OP_AVX512_vxorpd */ rw_func_vector_fp,
    /* 48 OP_AVX512_vaddps */ rw_func_vector_fp,
    /* 49 OP_AVX512_vaddss */ rw_func_scalar_fp,
    /* 50 OP_AVX512_vaddpd */ rw_func_vector_fp,
    /* 51 OP_AVX512_vaddsd */ rw_func_scalar_fp,
    /* 52 OP_AVX512_vmulps */ rw_func_vector_fp,
    /* 53 OP_AVX512_vmulss */ rw_func_scalar_fp,
    /* 54 OP_AVX512_vmulpd */ rw_func_vector_fp,
    /* 55 OP_AVX512_vmulsd */ rw_func_scalar_fp,
    /* 56 OP_AVX512_vcvtps2pd */ rw_func_packed_convert,
    /* 57 OP_AVX512_vcvtss2sd */ rw_func_scalar_fp,
    /* 58 OP_AVX512_vcvtpd2ps */ rw_func_packed_convert,
    /* 59 OP_AVX512_vcvtsd2ss */ rw_func_scalar_fp,
    /* 60 OP_AVX512_vcvtdq2ps */ rw_func_packed_convert,
    /* 61 OP_AVX512_vcvttps2dq */ rw_func_packed_convert,
    /* 62 OP_AVX512_vcvtps2dq */ rw_func_packed_convert,
    /* 63 OP_AVX512_vsubps */ rw_func_vector_fp,
    /* 64 OP_AVX512_vsubss */ rw_func_scalar_fp,
    /* 65 OP_AVX512_vsubpd */ rw_func_vector_fp,
    /* 66 OP_AVX512_vsubsd */ rw_func_scalar_fp,
    /* 67 OP_AVX512_vminps */ rw_func_vector_fp,
    /* 68 OP_AVX512_vminss */ rw_func_scalar_fp,
    /* 69 OP_AVX512_vminpd */ rw_func_vector_fp,
    /* 70 OP_AVX512_vminsd */ rw_func_scalar_fp,
    /* 71 OP_AVX512_vdivps */ rw_func_vector_fp,
    /* 72 OP_AVX512_vdivss */ rw_func_scalar_fp,
    /* 73 OP_AVX512_vdivpd */ rw_func_vector_fp,
    /* 74 OP_AVX512_vdivsd */ rw_func_scalar_fp,
    /* 75 OP_AVX512_vmaxps */ rw_func_vector_fp,
    /* 76 OP_AVX512_vmaxss */ rw_func_scalar_fp,
    /* 77 OP_AVX512_vmaxpd */ rw_func_vector_fp,
    /* 78 OP_AVX512_vmaxsd */ rw_func_scalar_fp,
    /* 79 OP_AVX512_vpunpcklbw */ rw_func_shuffle,
    /* 80 OP_AVX512_vpunpcklwd */ rw_func_shuffle,
    /* 81 OP_AVX512_vpunpckldq */ rw_func_shuffle,
    /* 82 OP_AVX512_vpacksswb */ rw_func_shuffle,
    /* 83 OP_AVX512_vpcmpgtb */ rw_func_vpcmp,
    /* 84 OP_AVX512_vpcmpgtw */ rw_func_vpcmp,
    /* 85 OP_AVX512_vpcmpgtd */ rw_func_vpcmp,
    /* 86 OP_AVX512_vpackuswb */ rw_func_shuffle,
    /* 87 OP_AVX512_vpunpckhbw */ rw_func_shuffle,
    /* 88 OP_AVX512_vpunpckhwd */ rw_func_shuffle,
    /* 89 OP_AVX512_vpunpckhdq */ rw_func_shuffle,
    /* 90 OP_AVX512_vpackssdw */ rw_func_shuffle,
    /* 91 OP_AVX512_vpunpcklqdq */ rw_func_shuffle,
    /* 92 OP_AVX512_vpunpckhqdq */ rw_func_shuffle,
    /* 93 OP_AVX512_vmovd */ rw_func_scalar_move,
    /* 94 OP_AVX512_vpshufhw */ rw_func_shuffle,
    /* 95 OP_AVX512_vpshufd */ rw_func_shuffle,
    /* 96 OP_AVX512_vpshuflw */ rw_func_shuffle,
    /* 97 OP_AVX512_vpcmpeqb */ rw_func_vpcmp,
    /* 98 OP_AVX512_vpcmpeqw */ rw_func_vpcmp,
    /* 99 OP_AVX512_vpcmpeqd */ rw_func_vpcmp,
    /* 100 OP_AVX512_vmovq */ rw_func_scalar_move,
    /* 101 OP_AVX512_vcmpps */ rw_func_vpcmp,
    /* 102 OP_AVX512_vcmpss */ rw_func_vpcmp,
    /* 103 OP_AVX512_vcmppd */ rw_func_vpcmp,
    /* 104 OP_AVX512_vcmpsd */ rw_func_vpcmp,
    /* 105 OP_AVX512_vpinsrw */ rw_func_scalar_insert,
    /* 106 OP_AVX512_vpextrw */ rw_func_vpextr_,
    /* 107 OP_AVX512_vshufps */ rw_func_shuffle,
    /* 108 OP_AVX512_vshufpd */ rw_func_shuffle,
    /* 109 OP_AVX512_vpsrlw */ rw_func_shift,
    /* 110 OP_AVX512_vpsrld */ rw_func_shift,
    /* 111 OP_AVX512_vpsrlq */ rw_func_shift,
    /* 112 OP_AVX512_vpaddq */ rw_func_integer,
    /* 113 OP_AVX512_vpmullw */ rw_func_integer,
    /* 114 OP_AVX512_vpmovmskb */ rw_func_empty,
    /* 115 OP_AVX512_vpsubusb */ rw_func_integer,
    /* 116 OP_AVX512_vpsubusw */ rw_func_integer,
    /* 117 OP_AVX512_vpminub */ rw_func_integer,
    /* 118 OP_AVX512_vpand */ rw_func_empty,
    /* 119 OP_AVX512_vpaddusb */ rw_func_integer,
    /* 120 OP_AVX512_vpaddusw */ rw_func_integer,
    /* 121 OP_AVX512_vpmaxub */ rw_func_integer,
    /* 122 OP_AVX512_vpandn */ rw_func_empty,
    /* 123 OP_AVX512_vpavgb */ rw_func_integer,
    /* 124 OP_AVX512_vpsraw */ rw_func_shift,
    /* 125 OP_AVX512_vpsrad */ rw_func_shift,
    /* 126 OP_AVX512_vpavgw */ rw_func_integer,
    /* 127 OP_AVX512_vpmulhuw */ rw_func_integer,
    /* 128 OP_AVX512_vpmulhw */ rw_func_integer,
    /* 129 OP_AVX512_vcvtdq2pd */ rw_func_packed_convert,
    /* 130 OP_AVX512_vcvttpd2dq */ rw_func_packed_convert,
    /* 131 OP_AVX512_vcvtpd2dq */ rw_func_packed_convert,
    /* 132 OP_AVX512_vmovntdq */ rw_func_stream,
    /* 133 OP_AVX512_vpsubsb */ rw_func_integer,
    /* 134 OP_AVX512_vpsubsw */ rw_func_integer,
    /* 135 OP_AVX512_vpminsw */ rw_func_integer,
    /* 136 OP_AVX512_vpor */ rw_func_empty,
    /* 137 OP_AVX512_vpaddsb */ rw_func_integer,
    /* 138 OP_AVX512_vpaddsw */ rw_func_integer,
    /* 139 OP_AVX512_vpmaxsw */ rw_func_integer,
    /* 140 OP_AVX512_vpxor */ rw_func_empty,
    /* 141 OP_AVX512_vpsllw */ rw_func_shift,
    /* 142 OP_AVX512_vpslld */ rw_func_shift,
    /* 143 OP_AVX512_vpsllq */ rw_func_shift,
    /* 144 OP_AVX512_vpmuludq */ rw_func_integer,
    /* 145 OP_AVX512_vpmaddwd */ rw_func_integer,
    /* 146 OP_AVX512_vpsadbw */ rw_func_shuffle,
    /* 147 OP_AVX512_vmaskmovdqu */ rw_func_empty,
    /* 148 OP_AVX512_vpsubb */ rw_func_integer,
    /* 149 OP_AVX512_vpsubw */ rw_func_integer,
    /* 150 OP_AVX512_vpsubd */ rw_func_integer,
    /* 151 OP_AVX512_vpsubq */ rw_func_integer,
    /* 152 OP_AVX512_vpaddb */ rw_func_integer,
    /* 153 OP_AVX512_vpaddw */ rw_func_integer,
    /* 154 OP_AVX512_vpaddd */ rw_func_integer,
    /* 155 OP_AVX512_vpsrldq */ rw_func_shift,
    /* 156 OP_AVX512_vpslldq */ rw_func_shift,
    /* 157 OP_AVX512_vmovdqu */ rw_func_empty,
    /* 158 OP_AVX512_vmovdqa */ rw_func_empty,
    /* 159 OP_AVX512_vhaddpd */ rw_func_empty,
    /* 160 OP_AVX512_vhaddps */ rw_func_empty,
    /* 161 OP_AVX512_vhsubpd */ rw_func_empty,
    /* 162 OP_AVX512_vhsubps */ rw_func_empty,
    /* 163 OP_AVX512_vaddsubpd */ rw_func_empty,
    /* 164 OP_AVX512_vaddsubps */ rw_func_empty,
    /* 165 OP_AVX512_vlddqu */ rw_func_empty,
    /* 166 OP_AVX512_vpshufb */ rw_func_shuffle,
    /* 167 OP_AVX512_vphaddw */ rw_func_empty,
    /* 168 OP_AVX512_vphaddd */ rw_func_empty,
    /* 169 OP_AVX512_vphaddsw */ rw_func_empty,
    /* 170 OP_AVX512_vpmaddubsw */ rw_func_integer,
    /* 171 OP_AVX512_vphsubw */ rw_func_empty,
    /* 172 OP_AVX512_vphsubd */ rw_func_empty,
    /* 173 OP_AVX512_vphsubsw */ rw_func_empty,
    /* 174 OP_AVX512_vpsignb */ rw_func_empty,
    /* 175 OP_AVX512_vpsignw */ rw_func_empty,
    /* 176 OP_AVX512_vpsignd */ rw_func_empty,
    /* 177 OP_AVX512_vpmulhrsw */ rw_func_integer,
    /* 178 OP_AVX512_vpabsb */ rw_func_integer,
    /* 179 OP_AVX512_vpabsw */ rw_func_integer,
    /* 180 OP_AVX512_vpabsd */ rw_func_integer,
    /* 181 OP_AVX512_vpalignr */ rw_func_shuffle,
    /* 182 OP_AVX512_vpblendvb */ rw_func_empty,
    /* 183 OP_AVX512_vblendvps */ rw_func_empty,
    /* 184 OP_AVX512_vblendvpd */ rw_func_empty,
    /* 185 OP_AVX512_vptest */ rw_func_empty,
    /* 186 OP_AVX512_vpmovsxbw */ rw_func_widen,
    /* 187 OP_AVX512_vpmovsxbd */ rw_func_widen,
    /* 188 OP_AVX512_vpmovsxbq */ rw_func_widen,
    /* 189 OP_AVX512_vpmovsxwd */ rw_func_widen,
    /* 190 OP_AVX512_vpmovsxwq */ rw_func_widen,
    /* 191 OP_AVX512_vpmovsxdq */ rw_func_widen,
    /* 192 OP_AVX512_vpmuldq */ rw_func_integer,
    /* 193 OP_AVX512_vpcmpeqq */ rw_func_vpcmp,
    /* 194 OP_AVX512_vmovntdqa */ rw_func_stream,
    /* 195 OP_AVX512_vpackusdw */ rw_func_shuffle,
    /* 196 OP_AVX512_vpmovzxbw */ rw_func_widen,
    /* 197 OP_AVX512_vpmovzxbd */ rw_func_widen,
    /* 198 OP_AVX512_vpmovzxbq */ rw_func_widen,
    /* 199 OP_AVX512_vpmovzxwd */ rw_func_widen,
    /* 200 OP_AVX512_vpmovzxwq */ rw_func_widen,
    /* 201 OP_AVX512_vpmovzxdq */ rw_func_widen,
    /* 202 OP_AVX512_vpcmpgtq */ rw_func_vpcmp,
    /* 203 OP_AVX512_vpminsb */ rw_func_integer,
    /* 204 OP_AVX512_vpminsd */ rw_func_integer,
    /* 205 OP_AVX512_vpminuw */ rw_func_integer,
    /* 206 OP_AVX512_vpminud */ rw_func_integer,
    /* 207 OP_AVX512_vpmaxsb */ rw_func_integer,
    /* 208 OP_AVX512_vpmaxsd */ rw_func_integer,
    /* 209 OP_AVX512_vpmaxuw */ rw_func_integer,
    /* 210 OP_AVX512_vpmaxud */ rw_func_integer,
    /* 211 OP_AVX512_vpmulld */ rw_func_integer,
    /* 212 OP_AVX512_vphminposuw */ rw_func_empty,
    /* 213 OP_AVX512_vaesimc */ rw_func_empty,
    /* 214 OP_AVX512_vaesenc */ rw_func_aes,
    /* 215 OP_AVX512_vaesenclast */ rw_func_aes,
    /* 216 OP_AVX512_vaesdec */ rw_func_aes,
    /* 217 OP_AVX512_vaesdeclast */ rw_func_aes,
    /* 218 OP_AVX512_vpextrb */ rw_func_vpextr_,
    /* 219 OP_AVX512_vpextrd */ rw_func_vpextr_,
    /* 220 OP_AVX512_vextractps */ rw_func_vpextr_,
    /* 221 OP_AVX512_vroundps */ rw_func_empty,
    /* 222 OP_AVX512_vroundpd */ rw_func_empty,
    /* 223 OP_AVX512_vroundss */ rw_func_empty,
    /* 224 OP_AVX512_vroundsd */ rw_func_empty,
    /* 225 OP_AVX512_vblendps */ rw_func_empty,
    /* 226 OP_AVX512_vblendpd */ rw_func_empty,
    /* 227 OP_AVX512_vpblendw */ rw_func_empty,
    /* 228 OP_AVX512_vpinsrb */ rw_func_scalar_insert,
    /* 229 OP_AVX512_vinsertps */ rw_func_scalar_insert,
    /* 230 OP_AVX512_vpinsrd */ rw_func_scalar_insert,
    /* 231 OP_AVX512_vdpps */ rw_func_empty,
    /* 232 OP_AVX512_vdppd */ rw_func_empty,
    /* 233 OP_AVX512_vmpsadbw */ rw_func_empty,
    /* 234 OP_AVX512_vpcmpestrm */ rw_func_empty,
    /* 235 OP_AVX512_vpcmpestri */ rw_func_empty,
    /* 236 OP_AVX512_vpcmpistrm */ rw_func_empty,
    /* 237 OP_AVX512_vpcmpistri */ rw_func_empty,
    /* 238 OP_AVX512_vpclmulqdq */ rw_func_aes,
    /* 239 OP_AVX512_vaeskeygenassist */ rw_func_empty,
    /* 240 OP_AVX512_vtestps */ rw_func_empty,
    /* 241 OP_AVX512_vtestpd */ rw_func_empty,
    /* 242 OP_AVX512_vzeroupper */ rw_func_empty,
    /* 243 OP_AVX512_vzeroall */ rw_func_empty,
    /* 244 OP_AVX512_vldmxcsr */ rw_func_empty,
    /* 245 OP_AVX512_vstmxcsr */ rw_func_empty,
    /* 246 OP_AVX512_vbroadcastss */ rw_func_broadcast,
    /* 247 OP_AVX512_vbroadcastsd */ rw_func_broadcast,
    /* 248 OP_AVX512_vbroadcastf128 */ rw_func_empty,
    /* 249 OP_AVX512_vmaskmovps */ rw_func_empty,
    /* 250 OP_AVX512_vmaskmovpd */ rw_func_empty,
    /* 251 OP_AVX512_vpermilps */ rw_func_shuffle,
    /* 252 OP_AVX512_vpermilpd */ rw_func_shuffle,
    /* 253 OP_AVX512_vperm2f128 */ rw_func_empty,
    /* 254 OP_AVX512_vinsertf128 */ rw_func_empty,
    /* 255 OP_AVX512_vextractf128 */ rw_func_empty,
    /* 256 OP_AVX512_vcvtph2ps */ rw_func_half_fp,
    /* 257 OP_AVX512_vcvtps2ph */ rw_func_half_fp,
    /* 258 OP_AVX512_vfmadd132ps */ rw_func_vector_fp,
    /* 259 OP_AVX512_vfmadd132pd */ rw_func_vector_fp,
    /* 260 OP_AVX512_vfmadd213ps */ rw_func_vector_fp,
    /* 261 OP_AVX512_vfmadd213pd */ rw_func_vector_fp,
    /* 262 OP_AVX512_vfmadd231ps */ rw_func_vector_fp,
    /* 263 OP_AVX512_vfmadd231pd */ rw_func_vector_fp,
    /* 264 OP_AVX512_vfmadd132ss */ rw_func_vector_fp,
    /* 265 OP_AVX512_vfmadd132sd */ rw_func_vector_fp,
    /* 266 OP_AVX512_vfmadd213ss */ rw_func_vector_fp,
    /* 267 OP_AVX512_vfmadd213sd */ rw_func_vector_fp,
    /* 268 OP_AVX512_vfmadd231ss */ rw_func_vector_fp,
    /* 269 OP_AVX512_vfmadd231sd */ rw_func_vector_fp,
    /* 270 OP_AVX512_vfmaddsub132ps */ rw_func_vector_fp,
    /* 271 OP_AVX512_vfmaddsub132pd */ rw_func_vector_fp,
    /* 272 OP_AVX512_vfmaddsub213ps */ rw_func_vector_fp,
    /* 273 OP_AVX512_vfmaddsub213pd */ rw_func_vector_fp,
    /* 274 OP_AVX512_vfmaddsub231ps */ rw_func_vector_fp,
    /* 275 OP_AVX512_vfmaddsub231pd */ rw_func_vector_fp,
    /* 276 OP_AVX512_vfmsubadd132ps */ rw_func_vector_fp,
    /* 277 OP_AVX512_vfmsubadd132pd */ rw_func_vector_fp,
    /* 278 OP_AVX512_vfmsubadd213ps */ rw_func_vector_fp,
    /* 279 OP_AVX512_vfmsubadd213pd */ rw_func_vector_fp,
    /* 280 OP_AVX512_vfmsubadd231ps */ rw_func_vector_fp,
    /* 281 OP_AVX512_vfmsubadd231pd */ rw_func_vector_fp,
    /* 282 OP_AVX512_vfmsub132ps */ rw_func_vector_fp,
    /* 283 OP_AVX512_vfmsub132pd */ rw_func_vector_fp,
    /* 284 OP_AVX512_vfmsub213ps */ rw_func_vector_fp,
    /* 285 OP_AVX512_vfmsub213pd */ rw_func_vector_fp,
    /* 286 OP_AVX512_vfmsub231ps */ rw_func_vector_fp,
    /* 287 OP_AVX512_vfmsub231pd */ rw_func_vector_fp,
    /* 288 OP_AVX512_vfmsub132ss */ rw_func_vector_fp,
    /* 289 OP_AVX512_vfmsub132sd */ rw_func_vector_fp,
    /* 290 OP_AVX512_vfmsub213ss */ rw_func_vector_fp,
    /* 291 OP_AVX512_vfmsub213sd */ rw_func_vector_fp,
    /* 292 OP_AVX512_vfmsub231ss */ rw_func_vector_fp,
    /* 293 OP_AVX512_vfmsub231sd */ rw_func_vector_fp,
    /* 294 OP_AVX512_vfnmadd132ps */ rw_func_vector_fp,
    /* 295 OP_AVX512_vfnmadd132pd */ rw_func_vector_fp,
    /* 296 OP_AVX512_vfnmadd213ps */ rw_func_vector_fp,
    /* 297 OP_AVX512_vfnmadd213pd */ rw_func_vector_fp,
    /* 298 OP_AVX512_vfnmadd231ps */ rw_func_vector_fp,
    /* 299 OP_AVX512_vfnmadd231pd */ rw_func_vector_fp,
    /* 300 OP_AVX512_vfnmadd132ss */ rw_func_vector_fp,
    /* 301 OP_AVX512_vfnmadd132sd */ rw_func_vector_fp,
    /* 302 OP_AVX512_vfnmadd213ss */ rw_func_vector_fp,
    /* 303 OP_AVX512_vfnmadd213sd */ rw_func_vector_fp,
    /* 304 OP_AVX512_vfnmadd231ss */ rw_func_vector_fp,
    /* 305 OP_AVX512_vfnmadd231sd */ rw_func_vector_fp,
    /* 306 OP_AVX512_vfnmsub132ps */ rw_func_vector_fp,
    /* 307 OP_AVX512_vfnmsub132pd */ rw_func_vector_fp,
    /* 308 OP_AVX512_vfnmsub213ps */ rw_func_vector_fp,
    /* 309 OP_AVX512_vfnmsub213pd */ rw_func_vector_fp,
    /* 310 OP_AVX512_vfnmsub231ps */ rw_func_vector_fp,
    /* 311 OP_AVX512_vfnmsub231pd */ rw_func_vector_fp,
    /* 312 OP_AVX512_vfnmsub132ss */ rw_func_vector_fp,
    /* 313 OP_AVX512_vfnmsub132sd */ rw_func_vector_fp,
    /* 314 OP_AVX512_vfnmsub213ss */ rw_func_vector_fp,
    /* 315 OP_AVX512_vfnmsub213sd */ rw_func_vector_fp,
    /* 316 OP_AVX512_vfnmsub231ss */ rw_func_vector_fp,
    /* 317 OP_AVX512_vfnmsub231sd */ rw_func_vector_fp,
    /* 318 OP_AVX512_movq2dq */ rw_func_empty,
    /* 319 OP_AVX512_movdq2q */ rw_func_empty,
    /* 320 OP_AVX512_fxsave64 */ rw_func_empty,
    /* 321 OP_AVX512_fxrstor64 */ rw_func_empty,
    /* 322 OP_AVX512_xsave64 */ rw_func_empty,
    /* 323 OP_AVX512_xrstor64 */ rw_func_empty,
    /* 324 OP_AVX512_xsaveopt64 */ rw_func_empty,
    /* 325 OP_AVX512_rdrand */ rw_func_empty,
    /* 326 OP_AVX512_rdfsbase */ rw_func_empty,
    /* 327 OP_AVX512_rdgsbase */ rw_func_empty,
    /* 328 OP_AVX512_wrfsbase */ rw_func_empty,
    /* 329 OP_AVX512_wrgsbase */ rw_func_empty,
    /* 330 OP_AVX512_rdseed */ rw_func_empty,
    /* 331 OP_AVX512_vfmaddsubps */ rw_func_empty,
    /* 332 OP_AVX512_vfmaddsubpd */ rw_func_empty,
    /* 333 OP_AVX512_vfmsubaddps */ rw_func_empty,
    /* 334 OP_AVX512_vfmsubaddpd */ rw_func_empty,
    /* 335 OP_AVX512_vfmaddps */ rw_func_empty,
    /* 336 OP_AVX512_vfmaddpd */ rw_func_empty,
    /* 337 OP_AVX512_vfmaddss */ rw_func_empty,
    /* 338 OP_AVX512_vfmaddsd */ rw_func_empty,
    /* 339 OP_AVX512_vfmsubps */ rw_func_empty,
    /* 340 OP_AVX512_vfmsubpd */ rw_func_empty,
    /* 341 OP_AVX512_vfmsubss */ rw_func_empty,
    /* 342 OP_AVX512_vfmsubsd */ rw_func_empty,
    /* 343 OP_AVX512_vfnmaddps */ rw_func_empty,
    /* 344 OP_AVX512_vfnmaddpd */ rw_func_empty,
    /* 345 OP_AVX512_vfnmaddss */ rw_func_empty,
    /* 346 OP_AVX512_vfnmaddsd */ rw_func_empty,
    /* 347 OP_AVX512_vfnmsubps */ rw_func_empty,
    /* 348 OP_AVX512_vfnmsubpd */ rw_func_empty,
    /* 349 OP_AVX512_vfnmsubss */ rw_func_empty,
    /* 350 OP_AVX512_vfnmsubsd */ rw_func_empty,
    /* 351 OP_AVX512_vfrczps */ rw_func_empty,
    /* 352 OP_AVX512_vfrczpd */ rw_func_empty,
    /* 353 OP_AVX512_vfrczss */ rw_func_empty,
    /* 354 OP_AVX512_vfrczsd */ rw_func_empty,
    /* 355 OP_AVX512_vpcmov */ rw_func_empty,
    /* 356 OP_AVX512_vpcomb */ rw_func_empty,
    /* 357 OP_AVX512_vpcomw */ rw_func_empty,
    /* 358 OP_AVX512_vpcomd */ rw_func_empty,
    /* 359 OP_AVX512_vpcomq */ rw_func_empty,
    /* 360 OP_AVX512_vpcomub */ rw_func_empty,
    /* 361 OP_AVX512_vpcomuw */ rw_func_empty,
    /* 362 OP_AVX512_vpcomud */ rw_func_empty,
    /* 363 OP_AVX512_vpcomuq */ rw_func_empty,
    /* 364 OP_AVX512_vpermil2pd */ rw_func_empty,
    /* 365 OP_AVX512_vpermil2ps */ rw_func_empty,
    /* 366 OP_AVX512_vphaddbw */ rw_func_empty,
    /* 367 OP_AVX512_vphaddbd */ rw_func_empty,
    /* 368 OP_AVX512_vphaddbq */ rw_func_empty,
    /* 369 OP_AVX512_vphaddwd */ rw_func_empty,
    /* 370 OP_AVX512_vphaddwq */ rw_func_empty,
    /* 371 OP_AVX512_vphadddq */ rw_func_empty,
    /* 372 OP_AVX512_vphaddubw */ rw_func_empty,
    /* 373 OP_AVX512_vphaddubd */ rw_func_empty,
    /* 374 OP_AVX512_vphaddubq */ rw_func_empty,
    /* 375 OP_AVX512_vphadduwd */ rw_func_empty,
    /* 376 OP_AVX512_vphadduwq */ rw_func_empty,
    /* 377 OP_AVX512_vphaddudq */ rw_func_empty,
    /* 378 OP_AVX512_vphsubbw */ rw_func_empty,
    /* 379 OP_AVX512_vphsubwd */ rw_func_empty,
    /* 380 OP_AVX512_vphsubdq */ rw_func_empty,
    /* 381 OP_AVX512_vpmacssww */ rw_func_empty,
    /* 382 OP_AVX512_vpmacsswd */ rw_func_empty,
    /* 383 OP_AVX512_vpmacssdql */ rw_func_empty,
    /* 384 OP_AVX512_vpmacssdd */ rw_func_empty,
    /* 385 OP_AVX512_vpmacssdqh */ rw_func_empty,
    /* 386 OP_AVX512_vpmacsww */ rw_func_empty,
    /* 387 OP_AVX512_vpmacswd */ rw_func_empty,
    /* 388 OP_AVX512_vpmacsdql */ rw_func_empty,
    /* 389 OP_AVX512_vpmacsdd */ rw_func_empty,
    /* 390 OP_AVX512_vpmacsdqh */ rw_func_empty,
    /* 391 OP_AVX512_vpmadcsswd */ rw_func_empty,
    /* 392 OP_AVX512_vpmadcswd */ rw_func_empty,
    /* 393 OP_AVX512_vpperm */ rw_func_empty,
    /* 394 OP_AVX512_vprotb */ rw_func_empty,
    /* 395 OP_AVX512_vprotw */ rw_func_empty,
    /* 396 OP_AVX512_vprotd */ rw_func_empty,
    /* 397 OP_AVX512_vprotq */ rw_func_empty,
    /* 398 OP_AVX512_vpshlb */ rw_func_empty,
    /* 399 OP_AVX512_vpshlw */ rw_func_empty,
    /* 400 OP_AVX512_vpshld */ rw_func_empty,
    /* 401 OP_AVX512_vpshlq */ rw_func_empty,
    /* 402 OP_AVX512_vpshab */ rw_func_empty,
    /* 403 OP_AVX512_vpshaw */ rw_func_empty,
    /* 404 OP_AVX512_vpshad */ rw_func_empty,
    /* 405 OP_AVX512_vpshaq */ rw_func_empty,
    /* 406 OP_AVX512_bextr */ rw_func_empty,
    /* 407 OP_AVX512_blcfill */ rw_func_empty,
    /* 408 OP_AVX512_blci */ rw_func_empty,
    /* 409 OP_AVX512_blcic */ rw_func_empty,
    /* 410 OP_AVX512_blcmsk */ rw_func_empty,
    /* 411 OP_AVX512_blcs */ rw_func_empty,
    /* 412 OP_AVX512_blsfill */ rw_func_empty,
    /* 413 OP_AVX512_blsic */ rw_func_empty,
    /* 414 OP_AVX512_t1mskc */ rw_func_empty,
    /* 415 OP_AVX512_tzmsk */ rw_func_empty,
    /* 416 OP_AVX512_llwpcb */ rw_func_empty,
    /* 417 OP_AVX512_slwpcb */ rw_func_empty,
    /* 418 OP_AVX512_lwpins */ rw_func_empty,
    /* 419 OP_AVX512_lwpval */ rw_func_empty,
    /* 420 OP_AVX512_andn */ rw_func_empty,
    /* 421 OP_AVX512_blsr */ rw_func_empty,
    /* 422 OP_AVX512_blsmsk */ rw_func_empty,
    /* 423 OP_AVX512_blsi */ rw_func_empty,
    /* 424 OP_AVX512_tzcnt */ rw_func_empty,
    /* 425 OP_AVX512_bzhi */ rw_func_empty,
    /* 426 OP_AVX512_pext */ rw_func_empty,
    /* 427 OP_AVX512_pdep */ rw_func_empty,
    /* 428 OP_AVX512_sarx */ rw_func_empty,
    /* 429 OP_AVX512_shlx */ rw_func_empty,
    /* 430 OP_AVX512_shrx */ rw_func_empty,
    /* 431 OP_AVX512_rorx */ rw_func_empty,
    /* 432 OP_AVX512_mulx */ rw_func_empty,
    /* 433 OP_AVX512_getsec */ rw_func_empty,
    /* 434 OP_AVX512_vmfunc */ rw_func_empty,
    /* 435 OP_AVX512_invpcid */ rw_func_empty,
    /* 436 OP_AVX512_xabort */ rw_func_empty,
    /* 437 OP_AVX512_xbegin */ rw_func_empty,
    /* 438 OP_AVX512_xend */ rw_func_empty,
    /* 439 OP_AVX512_xtest */ rw_func_empty,
    /* 440 OP_AVX512_vpgatherdd */ rw_func_gather,
    /* 441 OP_AVX512_vpgatherdq */ rw_func_gather,
    /* 442 OP_AVX512_vpgatherqd */ rw_func_vpgatherqd,
    /* 443 OP_AVX512_vpgatherqq */ rw_func_gather,
    /* 444 OP_AVX512_vgatherdps */ rw_func_gather,
    /* 445 OP_AVX512_vgatherdpd */ rw_func_gather,
    /* 446 OP_AVX512_vgatherqps */ rw_func_vpgatherqd,
    /* 447 OP_AVX512_vgatherqpd */ rw_func_gather,
    /* 448 OP_AVX512_vbroadcasti128 */ rw_func_empty,
    /* 449 OP_AVX512_vinserti128 */ rw_func_empty,
    /* 450 OP_AVX512_vextracti128 */ rw_func_empty,
    /* 451 OP_AVX512_vpmaskmovd */ rw_func_empty,
    /* 452 OP_AVX512_vpmaskmovq */ rw_func_empty,
    /* 453 OP_AVX512_vperm2i128 */ rw_func_empty,
    /* 454 OP_AVX512_vpermd */ rw_func_perm_dq,
    /* 455 OP_AVX512_vpermps */ rw_func_perm_dq,
    /* 456 OP_AVX512_vpermq */ rw_func_perm_dq,
    /* 457 OP_AVX512_vpermpd */ rw_func_perm_dq,
    /* 458 OP_AVX512_vpblendd */ rw_func_empty,
    /* 459 OP_AVX512_vpsllvd */ rw_func_shift,
    /* 460 OP_AVX512_vpsllvq */ rw_func_shift,
    /* 461 OP_AVX512_vpsravd */ rw_func_shift,
    /* 462 OP_AVX512_vpsrlvd */ rw_func_shift,
    /* 463 OP_AVX512_vpsrlvq */ rw_func_shift,
    /* 464 OP_AVX512_vpbroadcastb */ rw_func_broadcast_group,
    /* 465 OP_AVX512_vpbroadcastw */ rw_func_broadcast_group,
    /* 466 OP_AVX512_vpbroadcastd */ rw_func_broadcast,
    /* 467 OP_AVX512_vpbroadcastq */ rw_func_broadcast,
    /* 468 OP_AVX512_xsavec32 */ rw_func_empty,
    /* 469 OP_AVX512_xsavec64 */ rw_func_empty,
    /* 470 OP_AVX512_adox */ rw_func_empty,
    /* 471 OP_AVX512_adcx */ rw_func_empty,
    /* 472 OP_AVX512_kmovw */ rw_func_kmov,
    /* 473 OP_AVX512_kmovb */ rw_func_kmov,
    /* 474 OP_AVX512_kmovq */ rw_func_kmov,
    /* 475 OP_AVX512_kmovd */ rw_func_kmov,
    /* 476 OP_AVX512_kandw */ rw_func_kmask,
    /* 477 OP_AVX512_kandb */ rw_func_kmask,
    /* 478 OP_AVX512_kandq */ rw_func_kmask,
    /* 479 OP_AVX512_kandd */ rw_func_kmask,
    /* 480 OP_AVX512_kandnw */ rw_func_kmask,
    /* 481 OP_AVX512_kandnb */ rw_func_kmask,
    /* 482 OP_AVX512_kandnq */ rw_func_kmask,
    /* 483 OP_AVX512_kandnd */ rw_func_kmask,
    /* 484 OP_AVX512_kunpckbw */ rw_func_kmask,
    /* 485 OP_AVX512_kunpckwd */ rw_func_kmask,
    /* 486 OP_AVX512_kunpckdq */ rw_func_kmask,
    /* 487 OP_AVX512_knotw */ rw_func_kmask,
    /* 488 OP_AVX512_knotb */ rw_func_kmask,
    /* 489 OP_AVX512_knotq */ rw_func_kmask,
    /* 490 OP_AVX512_knotd */ rw_func_kmask,
    /* 491 OP_AVX512_korw */ rw_func_kmask,
    /* 492 OP_AVX512_korb */ rw_func_kmask,
    /* 493 OP_AVX512_korq */ rw_func_kmask,
    /* 494 OP_AVX512_kord */ rw_func_kmask,
    /* 495 OP_AVX512_kxnorw */ rw_func_kmask,
    /* 496 OP_AVX512_kxnorb */ rw_func_kmask,
    /* 497 OP_AVX512_kxnorq */ rw_func_kmask,
    /* 498 OP_AVX512_kxnord */ rw_func_kmask,
    /* 499 OP_AVX512_kxorw */ rw_func_kmask,
    /* 500 OP_AVX512_kxorb */ rw_func_kmask,
    /* 501 OP_AVX512_kxorq */ rw_func_kmask,
    /* 502 OP_AVX512_kxord */ rw_func_kmask,
    /* 503 OP_AVX512_kaddw */ rw_func_kmask,
    /* 504 OP_AVX512_kaddb */ rw_func_kmask,
    /* 505 OP_AVX512_kaddq */ rw_func_kmask,
    /* 506 OP_AVX512_kaddd */ rw_func_kmask,
    /* 507 OP_AVX512_kortestw */ rw_func_kmask,
    /* 508 OP_AVX512_kortestb */ rw_func_kmask,
    /* 509 OP_AVX512_kortestq */ rw_func_kmask,
    /* 510 OP_AVX512_kortestd */ rw_func_kmask,
    /* 511 OP_AVX512_kshiftlw */ rw_func_kmask,
    /* 512 OP_AVX512_kshiftlb */ rw_func_kmask,
    /* 513 OP_AVX512_kshiftlq */ rw_func_kmask,
    /* 514 OP_AVX512_kshiftld */ rw_func_kmask,
    /* 515 OP_AVX512_kshiftrw */ rw_func_kmask,
    /* 516 OP_AVX512_kshiftrb */ rw_func_kmask,
    /* 517 OP_AVX512_kshiftrq */ rw_func_kmask,
    /* 518 OP_AVX512_kshiftrd */ rw_func_kmask,
    /* 519 OP_AVX512_ktestw */ rw_func_kmask,
    /* 520 OP_AVX512_ktestb */ rw_func_kmask,
    /* 521 OP_AVX512_ktestq */ rw_func_kmask,
    /* 522 OP_AVX512_ktestd */ rw_func_kmask,
    /* 523 OP_AVX512_valignd */ rw_func_align,
    /* 524 OP_AVX512_valignq */ rw_func_align,
    /* 525 OP_AVX512_vblendmpd */ rw_func_masked_move,
    /* 526 OP_AVX512_vblendmps */ rw_func_masked_move,
    /* 527 OP_AVX512_vbroadcastf32x2 */ rw_func_broadcast_group,
    /* 528 OP_AVX512_vbroadcastf32x4 */ rw_func_broadcast_group,
    /* 529 OP_AVX512_vbroadcastf32x8 */ rw_func_broadcast_group,
    /* 530 OP_AVX512_vbroadcastf64x2 */ rw_func_broadcast_group,
    /* 531 OP_AVX512_vbroadcastf64x4 */ rw_func_broadcast_group,
    /* 532 OP_AVX512_vbroadcasti32x2 */ rw_func_broadcast_group,
    /* 533 OP_AVX512_vbroadcasti32x4 */ rw_func_broadcast_group,
    /* 534 OP_AVX512_vbroadcasti32x8 */ rw_func_broadcast_group,
    /* 535 OP_AVX512_vbroadcasti64x2 */ rw_func_broadcast_group,
    /* 536 OP_AVX512_vbroadcasti64x4 */ rw_func_broadcast_group,
    /* 537 OP_AVX512_vcompresspd */ rw_func_compress_expand,
    /* 538 OP_AVX512_vcompressps */ rw_func_compress_expand,
    /* 539 OP_AVX512_vcvtpd2qq */ rw_func_packed_convert,
    /* 540 OP_AVX512_vcvtpd2udq */ rw_func_packed_convert,
    /* 541 OP_AVX512_vcvtpd2uqq */ rw_func_packed_convert,
    /* 542 OP_AVX512_vcvtps2qq */ rw_func_packed_convert,
    /* 543 OP_AVX512_vcvtps2udq */ rw_func_packed_convert,
    /* 544 OP_AVX512_vcvtps2uqq */ rw_func_packed_convert,
    /* 545 OP_AVX512_vcvtqq2pd */ rw_func_packed_convert,
    /* 546 OP_AVX512_vcvtqq2ps */ rw_func_packed_convert,
    /* 547 OP_AVX512_vcvtsd2usi */ rw_func_scalar_to_uint,
    /* 548 OP_AVX512_vcvtss2usi */ rw_func_scalar_to_uint,
    /* 549 OP_AVX512_vcvttpd2qq */ rw_func_packed_convert,
    /* 550 OP_AVX512_vcvttpd2udq */ rw_func_packed_convert,
    /* 551 OP_AVX512_vcvttpd2uqq */ rw_func_packed_convert,
    /* 552 OP_AVX512_vcvttps2qq */ rw_func_packed_convert,
    /* 553 OP_AVX512_vcvttps2udq */ rw_func_packed_convert,
    /* 554 OP_AVX512_vcvttps2uqq */ rw_func_packed_convert,
    /* 555 OP_AVX512_vcvttsd2usi */ rw_func_scalar_to_uint,
    /* 556 OP_AVX512_vcvttss2usi */ rw_func_scalar_to_uint,
    /* 557 OP_AVX512_vcvtudq2pd */ rw_func_packed_convert,
    /* 558 OP_AVX512_vcvtudq2ps */ rw_func_packed_convert,
    /* 559 OP_AVX512_vcvtuqq2pd */ rw_func_packed_convert,
    /* 560 OP_AVX512_vcvtuqq2ps */ rw_func_packed_convert,
    /* 561 OP_AVX512_vcvtusi2sd */ rw_func_int_to_scalar,
    /* 562 OP_AVX512_vcvtusi2ss */ rw_func_int_to_scalar,
    /* 563 OP_AVX512_vdbpsadbw */ rw_func_shuffle,
    /* 564 OP_AVX512_vexp2pd */ rw_func_empty,
    /* 565 OP_AVX512_vexp2ps */ rw_func_empty,
    /* 566 OP_AVX512_vexpandpd */ rw_func_compress_expand,
    /* 567 OP_AVX512_vexpandps */ rw_func_compress_expand,
    /* 568 OP_AVX512_vextractf32x4 */ rw_func_vector_lane,
    /* 569 OP_AVX512_vextractf32x8 */ rw_func_vector_lane,
    /* 570 OP_AVX512_vextractf64x2 */ rw_func_vector_lane,
    /* 571 OP_AVX512_vextractf64x4 */ rw_func_vector_lane,
    /* 572 OP_AVX512_vextracti32x4 */ rw_func_vector_lane,
    /* 573 OP_AVX512_vextracti32x8 */ rw_func_vector_lane,
    /* 574 OP_AVX512_vextracti64x2 */ rw_func_vector_lane,
    /* 575 OP_AVX512_vextracti64x4 */ rw_func_vector_lane,
    /* 576 OP_AVX512_vfixupimmpd */ rw_func_vector_fp,
    /* 577 OP_AVX512_vfixupimmps */ rw_func_vector_fp,
    /* 578 OP_AVX512_vfixupimmsd */ rw_func_vector_fp,
    /* 579 OP_AVX512_vfixupimmss */ rw_func_vector_fp,
    /* 580 OP_AVX512_vfpclasspd */ rw_func_vpcmp,
    /* 581 OP_AVX512_vfpclassps */ rw_func_vpcmp,
    /* 582 OP_AVX512_vfpclasssd */ rw_func_vpcmp,
    /* 583 OP_AVX512_vfpclassss */ rw_func_vpcmp,
    /* 584 OP_AVX512_vgatherpf0dpd */ rw_func_empty,
    /* 585 OP_AVX512_vgatherpf0dps */ rw_func_empty,
    /* 586 OP_AVX512_vgatherpf0qpd */ rw_func_empty,
    /* 587 OP_AVX512_vgatherpf0qps */ rw_func_empty,
    /* 588 OP_AVX512_vgatherpf1dpd */ rw_func_empty,
    /* 589 OP_AVX512_vgatherpf1dps */ rw_func_empty,
    /* 590 OP_AVX512_vgatherpf1qpd */ rw_func_empty,
    /* 591 OP_AVX512_vgatherpf1qps */ rw_func_empty,
    /* 592 OP_AVX512_vgetexppd */ rw_func_unary_fp,
    /* 593 OP_AVX512_vgetexpps */ rw_func_unary_fp,
    /* 594 OP_AVX512_vgetexpsd */ rw_func_unary_fp,
    /* 595 OP_AVX512_vgetexpss */ rw_func_unary_fp,
    /* 596 OP_AVX512_vgetmantpd */ rw_func_unary_fp,
    /* 597 OP_AVX512_vgetmantps */ rw_func_unary_fp,
    /* 598 OP_AVX512_vgetmantsd */ rw_func_unary_fp,
    /* 599 OP_AVX512_vgetmantss */ rw_func_unary_fp,
    /* 600 OP_AVX512_vinsertf32x4 */ rw_func_vector_lane,
    /* 601 OP_AVX512_vinsertf32x8 */ rw_func_vector_lane,
    /* 602 OP_AVX512_vinsertf64x2 */ rw_func_vector_lane,
    /* 603 OP_AVX512_vinsertf64x4 */ rw_func_vector_lane,
    /* 604 OP_AVX512_vinserti32x4 */ rw_func_vector_lane,
    /* 605 OP_AVX512_vinserti32x8 */ rw_func_vector_lane,
    /* 606 OP_AVX512_vinserti64x2 */ rw_func_vector_lane,
    /* 607 OP_AVX512_vinserti64x4 */ rw_func_vector_lane,
    /* 608 OP_AVX512_vmovdqa32 */ rw_func_masked_move,
    /* 609 OP_AVX512_vmovdqa64 */ rw_func_masked_move,
    /* 610 OP_AVX512_vmovdqu16 */ rw_func_masked_move,
    /* 611 OP_AVX512_vmovdqu32 */ rw_func_masked_move,
    /* 612 OP_AVX512_vmovdqu64 */ rw_func_masked_move,
    /* 613 OP_AVX512_vmovdqu8 */ rw_func_masked_move,
    /* 614 OP_AVX512_vpabsq */ rw_func_integer,
    /* 615 OP_AVX512_vpandd */ rw_func_integer,
    /* 616 OP_AVX512_vpandnd */ rw_func_integer,
    /* 617 OP_AVX512_vpandnq */ rw_func_integer,
    /* 618 OP_AVX512_vpandq */ rw_func_integer,
    /* 619 OP_AVX512_vpblendmb */ rw_func_masked_move,
    /* 620 OP_AVX512_vpblendmd */ rw_func_masked_move,
    /* 621 OP_AVX512_vpblendmq */ rw_func_masked_move,
    /* 622 OP_AVX512_vpblendmw */ rw_func_masked_move,
    /* 623 OP_AVX512_vpbroadcastmb2q */ rw_func_broadcast_group,
    /* 624 OP_AVX512_vpbroadcastmw2d */ rw_func_broadcast_group,
    /* 625 OP_AVX512_vpcmpb */ rw_func_vpcmp,
    /* 626 OP_AVX512_vpcmpd */ rw_func_vpcmp,
    /* 627 OP_AVX512_vpcmpq */ rw_func_vpcmp,
    /* 628 OP_AVX512_vpcmpub */ rw_func_vpcmp,
    /* 629 OP_AVX512_vpcmpud */ rw_func_vpcmp,
    /* 630 OP_AVX512_vpcmpuq */ rw_func_vpcmp,
    /* 631 OP_AVX512_vpcmpuw */ rw_func_vpcmp,
    /* 632 OP_AVX512_vpcmpw */ rw_func_vpcmp,
    /* 633 OP_AVX512_vpcompressd */ rw_func_compress_expand,
    /* 634 OP_AVX512_vpcompressq */ rw_func_compress_expand,
    /* 635 OP_AVX512_vpconflictd */ rw_func_conflict_detection,
    /* 636 OP_AVX512_vpconflictq */ rw_func_conflict_detection,
    /* 637 OP_AVX512_vpermb */ rw_func_perm_bw,
    /* 638 OP_AVX512_vpermi2b */ rw_func_perm_bw,
    /* 639 OP_AVX512_vpermi2d */ rw_func_perm_dq,
    /* 640 OP_AVX512_vpermi2pd */ rw_func_perm_dq,
    /* 641 OP_AVX512_vpermi2ps */ rw_func_perm_dq,
    /* 642 OP_AVX512_vpermi2q */ rw_func_perm_dq,
    /* 643 OP_AVX512_vpermi2w */ rw_func_perm_bw,
    /* 644 OP_AVX512_vpermt2b */ rw_func_perm_bw,
    /* 645 OP_AVX512_vpermt2d */ rw_func_perm_dq,
    /* 646 OP_AVX512_vpermt2pd */ rw_func_perm_dq,
    /* 647 OP_AVX512_vpermt2ps */ rw_func_perm_dq,
    /* 648 OP_AVX512_vpermt2q */ rw_func_perm_dq,
    /* 649 OP_AVX512_vpermt2w */ rw_func_perm_bw,
    /* 650 OP_AVX512_vpermw */ rw_func_perm_bw,
    /* 651 OP_AVX512_vpexpandd */ rw_func_compress_expand,
    /* 652 OP_AVX512_vpexpandq */ rw_func_compress_expand,
    /* 653 OP_AVX512_vpextrq */ rw_func_vpextr_,
    /* 654 OP_AVX512_vpinsrq */ rw_func_scalar_insert,
    /* 655 OP_AVX512_vplzcntd */ rw_func_conflict_detection,
    /* 656 OP_AVX512_vplzcntq */ rw_func_conflict_detection,
    /* 657 OP_AVX512_vpmadd52huq */ rw_func_integer,
    /* 658 OP_AVX512_vpmadd52luq */ rw_func_integer,
    /* 659 OP_AVX512_vpmaxsq */ rw_func_integer,
    /* 660 OP_AVX512_vpmaxuq */ rw_func_integer,
    /* 661 OP_AVX512_vpminsq */ rw_func_integer,
    /* 662 OP_AVX512_vpminuq */ rw_func_integer,
    /* 663 OP_AVX512_vpmovb2m */ rw_func_vpmovmask,
    /* 664 OP_AVX512_vpmovd2m */ rw_func_vpmovmask,
    /* 665 OP_AVX512_vpmovdb */ rw_func_narrow,
    /* 666 OP_AVX512_vpmovdw */ rw_func_narrow,
    /* 667 OP_AVX512_vpmovm2b */ rw_func_vpmovmask,
    /* 668 OP_AVX512_vpmovm2d */ rw_func_vpmovmask,
    /* 669 OP_AVX512_vpmovm2q */ rw_func_vpmovmask,
    /* 670 OP_AVX512_vpmovm2w */ rw_func_vpmovmask,
    /* 671 OP_AVX512_vpmovq2m */ rw_func_vpmovmask,
    /* 672 OP_AVX512_vpmovqb */ rw_func_narrow,
    /* 673 OP_AVX512_vpmovqd */ rw_func_narrow,
    /* 674 OP_AVX512_vpmovqw */ rw_func_narrow,
    /* 675 OP_AVX512_vpmovsdb */ rw_func_narrow,
    /* 676 OP_AVX512_vpmovsdw */ rw_func_narrow,
    /* 677 OP_AVX512_vpmovsqb */ rw_func_narrow,
    /* 678 OP_AVX512_vpmovsqd */ rw_func_narrow,
    /* 679 OP_AVX512_vpmovsqw */ rw_func_narrow,
    /* 680 OP_AVX512_vpmovswb */ rw_func_narrow,
    /* 681 OP_AVX512_vpmovusdb */ rw_func_narrow,
    /* 682 OP_AVX512_vpmovusdw */ rw_func_narrow,
    /* 683 OP_AVX512_vpmovusqb */ rw_func_narrow,
    /* 684 OP_AVX512_vpmovusqd */ rw_func_narrow,
    /* 685 OP_AVX512_vpmovusqw */ rw_func_narrow,
    /* 686 OP_AVX512_vpmovuswb */ rw_func_narrow,
    /* 687 OP_AVX512_vpmovw2m */ rw_func_vpmovmask,
    /* 688 OP_AVX512_vpmovwb */ rw_func_narrow,
    /* 689 OP_AVX512_vpmullq */ rw_func_integer,
    /* 690 OP_AVX512_vpord */ rw_func_integer,
    /* 691 OP_AVX512_vporq */ rw_func_integer,
    /* 692 OP_AVX512_vprold */ rw_func_shift,
    /* 693 OP_AVX512_vprolq */ rw_func_shift,
    /* 694 OP_AVX512_vprolvd */ rw_func_shift,
    /* 695 OP_AVX512_vprolvq */ rw_func_shift,
    /* 696 OP_AVX512_vprord */ rw_func_shift,
    /* 697 OP_AVX512_vprorq */ rw_func_shift,
    /* 698 OP_AVX512_vprorvd */ rw_func_shift,
    /* 699 OP_AVX512_vprorvq */ rw_func_shift,
    /* 700 OP_AVX512_vpscatterdd */ rw_func_scatter,
    /* 701 OP_AVX512_vpscatterdq */ rw_func_scatter,
    /* 702 OP_AVX512_vpscatterqd */ rw_func_scatter,
    /* 703 OP_AVX512_vpscatterqq */ rw_func_scatter,
    /* 704 OP_AVX512_vpsllvw */ rw_func_shift,
    /* 705 OP_AVX512_vpsraq */ rw_func_shift,
    /* 706 OP_AVX512_vpsravq */ rw_func_shift,
    /* 707 OP_AVX512_vpsravw */ rw_func_shift,
    /* 708 OP_AVX512_vpsrlvw */ rw_func_shift,
    /* 709 OP_AVX512_vpternlogd */ rw_func_vpternlog,
    /* 710 OP_AVX512_vpternlogq */ rw_func_vpternlog,
    /* 711 OP_AVX512_vptestmb */ rw_func_vpcmp,
    /* 712 OP_AVX512_vptestmd */ rw_func_vpcmp,
    /* 713 OP_AVX512_vptestmq */ rw_func_vpcmp,
    /* 714 OP_AVX512_vptestmw */ rw_func_vpcmp,
    /* 715 OP_AVX512_vptestnmb */ rw_func_vpcmp,
    /* 716 OP_AVX512_vptestnmd */ rw_func_vpcmp,
    /* 717 OP_AVX512_vptestnmq */ rw_func_vpcmp,
    /* 718 OP_AVX512_vptestnmw */ rw_func_vpcmp,
    /* 719 OP_AVX512_vpxord */ rw_func_integer,
    /* 720 OP_AVX512_vpxorq */ rw_func_integer,
    /* 721 OP_AVX512_vrangepd */ rw_func_vector_fp,
    /* 722 OP_AVX512_vrangeps */ rw_func_vector_fp,
    /* 723 OP_AVX512_vrangesd */ rw_func_vector_fp,
    /* 724 OP_AVX512_vrangess */ rw_func_vector_fp,
    /* 725 OP_AVX512_vrcp14pd */ rw_func_unary_fp,
    /* 726 OP_AVX512_vrcp14ps */ rw_func_unary_fp,
    /* 727 OP_AVX512_vrcp14sd */ rw_func_unary_fp,
    /* 728 OP_AVX512_vrcp14ss */ rw_func_unary_fp,
    /* 729 OP_AVX512_vrcp28pd */ rw_func_empty,
    /* 730 OP_AVX512_vrcp28ps */ rw_func_empty,
    /* 731 OP_AVX512_vrcp28sd */ rw_func_empty,
    /* 732 OP_AVX512_vrcp28ss */ rw_func_empty,
    /* 733 OP_AVX512_vreducepd */ rw_func_unary_fp,
    /* 734 OP_AVX512_vreduceps */ rw_func_unary_fp,
    /* 735 OP_AVX512_vreducesd */ rw_func_unary_fp,
    /* 736 OP_AVX512_vreducess */ rw_func_unary_fp,
    /* 737 OP_AVX512_vrndscalepd */ rw_func_unary_fp,
    /* 738 OP_AVX512_vrndscaleps */ rw_func_unary_fp,
    /* 739 OP_AVX512_vrndscalesd */ rw_func_unary_fp,
    /* 740 OP_AVX512_vrndscaless */ rw_func_unary_fp,
    /* 741 OP_AVX512_vrsqrt14pd */ rw_func_unary_fp,
    /* 742 OP_AVX512_vrsqrt14ps */ rw_func_unary_fp,
    /* 743 OP_AVX512_vrsqrt14sd */ rw_func_unary_fp,
    /* 744 OP_AVX512_vrsqrt14ss */ rw_func_unary_fp,
    /* 745 OP_AVX512_vrsqrt28pd */ rw_func_empty,
    /* 746 OP_AVX512_vrsqrt28ps */ rw_func_empty,
    /* 747 OP_AVX512_vrsqrt28sd */ rw_func_empty,
    /* 748 OP_AVX512_vrsqrt28ss */ rw_func_empty,
    /* 749 OP_AVX512_vscalefpd */ rw_func_vector_fp,
    /* 750 OP_AVX512_vscalefps */ rw_func_vector_fp,
    /* 751 OP_AVX512_vscalefsd */ rw_func_vector_fp,
    /* 752 OP_AVX512_vscalefss */ rw_func_vector_fp,
    /* 753 OP_AVX512_vscatterdpd */ rw_func_scatter,
    /* 754 OP_AVX512_vscatterdps */ rw_func_scatter,
    /* 755 OP_AVX512_vscatterqpd */ rw_func_scatter,
    /* 756 OP_AVX512_vscatterqps */ rw_func_scatter,
    /* 757 OP_AVX512_vscatterpf0dpd */ rw_func_empty,
    /* 758 OP_AVX512_vscatterpf0dps */ rw_func_empty,
    /* 759 OP_AVX512_vscatterpf0qpd */ rw_func_empty,
    /* 760 OP_AVX512_vscatterpf0qps */ rw_func_empty,
    /* 761 OP_AVX512_vscatterpf1dpd */ rw_func_empty,
    /* 762 OP_AVX512_vscatterpf1dps */ rw_func_empty,
    /* 763 OP_AVX512_vscatterpf1qpd */ rw_func_empty,
    /* 764 OP_AVX512_vscatterpf1qps */ rw_func_empty,
    /* 765 OP_AVX512_vshuff32x4 */ rw_func_shuffle_lanes,
    /* 766 OP_AVX512_vshuff64x2 */ rw_func_shuffle_lanes,
    /* 767 OP_AVX512_vshufi32x4 */ rw_func_shuffle_lanes,
    /* 768 OP_AVX512_vshufi64x2 */ rw_func_shuffle_lanes,
    /* Keep non-EVEX entries in opcode_api.h order for direct indexing. */
    /* 769 OP_sha1msg1 */ rw_func_invalid,
    /* 770 OP_sha1msg2 */ rw_func_invalid,
    /* 771 OP_sha1nexte */ rw_func_invalid,
    /* 772 OP_sha1rnds4 */ rw_func_invalid,
    /* 773 OP_sha256msg1 */ rw_func_invalid,
    /* 774 OP_sha256msg2 */ rw_func_invalid,
    /* 775 OP_sha256rnds2 */ rw_func_invalid,
    /* 776 OP_bndcl */ rw_func_invalid,
    /* 777 OP_bndcn */ rw_func_invalid,
    /* 778 OP_bndcu */ rw_func_invalid,
    /* 779 OP_bndldx */ rw_func_invalid,
    /* 780 OP_bndmk */ rw_func_invalid,
    /* 781 OP_bndmov */ rw_func_invalid,
    /* 782 OP_bndstx */ rw_func_invalid,
    /* 783 OP_ptwrite */ rw_func_invalid,
    /* 784 OP_monitorx */ rw_func_invalid,
    /* 785 OP_mwaitx */ rw_func_invalid,
    /* 786 OP_rdpkru */ rw_func_invalid,
    /* 787 OP_wrpkru */ rw_func_invalid,
    /* 788 OP_encls */ rw_func_invalid,
    /* 789 OP_enclu */ rw_func_invalid,
    /* 790 OP_enclv */ rw_func_invalid,
    /* 791 OP_AVX512_vpdpbusd */ rw_func_integer,
    /* 792 OP_AVX512_vpdpbusds */ rw_func_integer,
    /* 793 OP_AVX512_vpdpwssd */ rw_func_integer,
    /* 794 OP_AVX512_vpdpwssds */ rw_func_integer,
    /* 795 OP_AVX512_vcvtne2ps2bf16 */ rw_func_empty,
    /* 796 OP_AVX512_vcvtneps2bf16 */ rw_func_empty,
    /* 797 OP_AVX512_vdpbf16ps */ rw_func_empty,
    /* 798 OP_AVX512_vpopcntd */ rw_func_integer,
    /* 799 OP_AVX512_vpopcntq */ rw_func_integer,
    /* Not AVX-512: DR's enum lists these between VPOPCNTDQ and VBMI. */
    /* 800 OP_clac */ rw_func_empty,
    /* 801 OP_stac */ rw_func_empty,
    /* 802 OP_xsaves32 */ rw_func_empty,
    /* 803 OP_xsaves64 */ rw_func_empty,
    /* 804 OP_xrstors32 */ rw_func_empty,
    /* 805 OP_xrstors64 */ rw_func_empty,
    /* 806 OP_AVX512_vpmultishiftqb */ rw_func_multishift,
    /* 807 OP_AVX512_vpcompressb */ rw_func_compress_expand,
    /* 808 OP_AVX512_vpcompressw */ rw_func_compress_expand,
    /* 809 OP_AVX512_vpexpandb */ rw_func_compress_expand,
    /* 810 OP_AVX512_vpexpandw */ rw_func_compress_expand,
    /* 811 OP_AVX512_vpshldw */ rw_func_double_shift,
    /* 812 OP_AVX512_vpshldd */ rw_func_double_shift,
    /* 813 OP_AVX512_vpshldq */ rw_func_double_shift,
    /* 814 OP_AVX512_vpshrdw */ rw_func_double_shift,
    /* 815 OP_AVX512_vpshrdd */ rw_func_double_shift,
    /* 816 OP_AVX512_vpshrdq */ rw_func_double_shift,
    /* 817 OP_AVX512_vpshldvw */ rw_func_double_shift,
    /* 818 OP_AVX512_vpshldvd */ rw_func_double_shift,
    /* 819 OP_AVX512_vpshldvq */ rw_func_double_shift,
    /* 820 OP_AVX512_vpshrdvw */ rw_func_double_shift,
    /* 821 OP_AVX512_vpshrdvd */ rw_func_double_shift,
    /* 822 OP_AVX512_vpshrdvq */ rw_func_double_shift,
    /* 823 OP_AVX512_vpopcntb */ rw_func_integer,
    /* 824 OP_AVX512_vpopcntw */ rw_func_integer,
    /* 825 OP_AVX512_vpshufbitqmb */ rw_func_shufbit,
    /* 826 OP_AVX512_vgf2p8affineqb */ rw_func_gf2p8affine,
    /* 827 OP_AVX512_vgf2p8affineinvqb */ rw_func_gf2p8affine,
    /* 828 OP_AVX512_vgf2p8mulb */ rw_func_integer,
};

_Static_assert(BUFFER_SIZE_ELEMENTS(rewrite_funcs) == NUM_AVX512_INSTR_OP,
               "AVX-512 dispatch table must cover the entire opcode range");

/* ======================================== *
 * rewrite functions signature
 * ======================================== */

static void
rewrite_failure(dcontext_t *dcontext, const char *reason, instr_t *instr, app_pc pc)
{
    char text[512];
    instr_disassemble_to_buffer(dcontext, instr, text, sizeof(text));
    print_file(STD_ERRF, "dravx: %s %s at " PFX ": %s\n", reason,
               decode_opcode_name(instr_get_opcode(instr)), pc, text);
    dr_abort_with_code(1);
}

void
rewrite_check_undecodable(dcontext_t *dcontext, app_pc pc)
{
    /* In 64-bit mode 0x62 always starts EVEX. Only segment and address-size
     * prefixes may precede it.
     */
    byte b[8];
    int n = 0, i = 0;
    if (get_x86_mode(dcontext))
        return;
    while (n < (int)sizeof(b) && d_r_safe_read(pc + n, 1, &b[n]))
        n++;
    while (i < n &&
           (b[i] == 0x26 || b[i] == 0x2e || b[i] == 0x36 || b[i] == 0x3e || b[i] == 0x64 ||
            b[i] == 0x65 || b[i] == 0x67))
        i++;
    if (i + 5 > n || b[i] != 0x62)
        return;
    static const char *const maps[] = { "MAP0", "0F", "0F38", "0F3A", "MAP4", "MAP5", "MAP6", "MAP7" };
    char hex[3 * sizeof(b) + 1];
    for (int j = 0; j < n; j++)
        snprintf(hex + 3 * j, 4, " %02x", b[j]);
    print_file(STD_ERRF, "dravx: unimplemented vEVEX.%s.%02X at " PFX ": undecodable%s\n",
               maps[b[i + 1] & 7], b[i + 4], pc, hex);
    dr_abort_with_code(1);
}

/* A handler may have removed and freed the original before discovering that
 * this operand form isn't supported. Only the app PC survives in that case.
 */
static void
unsupported_form(dcontext_t *dcontext, app_pc pc)
{
    instr_noalloc_t original;
    instr_noalloc_init(dcontext, &original);
    instr_t *instr = instr_from_noalloc(&original);
    decode(dcontext, pc, instr);
    rewrite_failure(dcontext, "unimplemented", instr, pc);
}

/* Handlers address each part of a split access, down to single elements,
 * by adding its byte offset to the displacement. Within 64 bytes of
 * INT32_MAX that sum no longer fits in disp32 and would silently address
 * memory 4 GiB lower. Such an operand gets its effective address in a
 * spare register for the whole expansion instead. A 32-bit address wraps
 * modulo 2^32 anyway, and a gather or scatter never adds an offset. */
static reg_id_t
far_disp_prologue(dcontext_t *dc, instr_t *instr, instrlist_t *pre)
{
    opnd_t mem = opnd_create_null();
    for (int i = 0; i < instr_num_srcs(instr) + instr_num_dsts(instr); ++i) {
        opnd_t op = i < instr_num_srcs(instr) ? instr_get_src(instr, i)
                                              : instr_get_dst(instr, i - instr_num_srcs(instr));
        if (opnd_is_base_disp(op))
            mem = op;
    }
    if (opnd_is_null(mem) || opnd_get_disp(mem) <= INT32_MAX - 64 || opnd_is_disp_short_addr(mem))
        return DR_REG_NULL;
    reg_id_t base = opnd_get_base(mem), index = opnd_get_index(mem);
    if ((base != DR_REG_NULL && !reg_is_64bit(base)) || (index != DR_REG_NULL && !reg_is_64bit(index)))
        return DR_REG_NULL;
    /* Handlers borrow RAX, R10 and R11 themselves. */
    static const reg_id_t spare[] = { DR_REG_RDX, DR_REG_RCX, DR_REG_RBX, DR_REG_RSI, DR_REG_RDI, DR_REG_R8 };
    reg_id_t reg = DR_REG_NULL;
    for (int i = 0; i < sizeof(spare) / sizeof(spare[0]) && reg == DR_REG_NULL; ++i) {
        if (!instr_uses_reg(instr, spare[i]))
            reg = spare[i];
    }
    ASSERT(reg != DR_REG_NULL);
    instrlist_append(pre, SAVE_TO_TLS(dc, reg, TLS_REG0_SLOT));
    instrlist_append(pre, INSTR_CREATE_lea(dc, opnd_create_reg(reg),
                     opnd_create_base_disp(base, index, opnd_get_scale(mem), opnd_get_disp(mem), OPSZ_lea)));
    for (int i = 0; i < instr_num_srcs(instr) + instr_num_dsts(instr); ++i) {
        bool src = i < instr_num_srcs(instr);
        int n = src ? i : i - instr_num_srcs(instr);
        opnd_t op = src ? instr_get_src(instr, n) : instr_get_dst(instr, n);
        if (!opnd_is_base_disp(op))
            continue;
        op = opnd_create_far_base_disp(opnd_get_segment(op), reg, DR_REG_NULL, 0, 0, opnd_get_size(op));
        if (src)
            instr_set_src(instr, n, op);
        else
            instr_set_dst(instr, n, op);
    }
    return reg;
}

/* The byte offset of op within the application operand mem, or -1. */
static int
app_operand_offset(opnd_t op, opnd_t mem)
{
    ptr_int_t off;
    if (opnd_is_base_disp(mem)) {
        if (!opnd_is_base_disp(op) || opnd_get_base(op) != opnd_get_base(mem) ||
            opnd_get_index(op) != opnd_get_index(mem) || opnd_get_scale(op) != opnd_get_scale(mem) ||
            opnd_get_segment(op) != opnd_get_segment(mem))
            return -1;
        off = (ptr_int_t)opnd_get_disp(op) - opnd_get_disp(mem);
    } else if (opnd_is_rel_addr(mem) || opnd_is_abs_addr(mem)) {
        if ((!opnd_is_rel_addr(op) && !opnd_is_abs_addr(op)) || opnd_is_base_disp(op))
            return -1;
        off = (byte *)opnd_get_addr(op) - (byte *)opnd_get_addr(mem);
    } else
        return -1;
    return off >= 0 && off < opnd_size_in_bytes(opnd_get_size(mem)) ? (int)off : -1;
}

/* Handlers read a wide source one part at a time and write each part of
 * the result before reading the next, so a fault on a later part left the
 * destination half written; hardware writes nothing. Before the first
 * unconditional read of a part, read every such part in ascending order:
 * a fault then happens before any result exists, at the same address as on
 * hardware. Masked part reads are guarded in mask_load_operand. */
static void
split_load_probe(dcontext_t *dc, instr_t *first, opnd_t mem)
{
    struct {
        int off;
        opnd_t op;
    } parts[8];
    int n = 0;
    instr_t *at = NULL, *skips[8];
    int pending = 0;
    for (instr_t *i = first; i != NULL; i = i->next) {
        for (int j = 0; j < pending; ++j) {
            if (skips[j] == i)
                skips[j--] = skips[--pending];
        }
        if (instr_is_cti(i) && opnd_is_instr(instr_get_target(i))) {
            ASSERT(pending < 8);
            skips[pending++] = opnd_get_instr(instr_get_target(i));
            continue;
        }
        int op = instr_get_opcode(i);
        if (pending > 0 || !instr_reads_memory(i) || op == OP_vpmaskmovd || op == OP_vpmaskmovq)
            continue;
        for (int s = 0; s < instr_num_srcs(i); ++s) {
            opnd_t src = instr_get_src(i, s);
            int off = app_operand_offset(src, mem);
            if (off < 0)
                continue;
            if (at == NULL)
                at = i;
            int k = 0;
            while (k < n && (parts[k].off != off || opnd_get_size(parts[k].op) != opnd_get_size(src)))
                ++k;
            if (k == n && n < 8) {
                for (k = n++; k > 0 && parts[k - 1].off > off; --k)
                    parts[k] = parts[k - 1];
                parts[k].off = off;
                parts[k].op = src;
            }
        }
    }
    if (n < 2)
        return;
    reg_id_t scratch = DR_REG_YMM0;
    for (instr_t *i = first; i != NULL; i = i->next) {
        if (instr_uses_reg(i, scratch)) {
            ASSERT(scratch < DR_REG_YMM15);
            ++scratch;
            i = first;
        }
    }
    ushort slot = TLS_ZMM_idx_SLOT(TO_YMM_REG_INDEX(scratch));
    instrlist_t probe;
    instrlist_init(&probe);
    instrlist_append(&probe, SAVE_SIMD_TO_SIZED_TLS(dc, scratch, slot, OPSZ_32));
    for (int k = 0; k < n; ++k) {
        uint bytes = opnd_size_in_bytes(opnd_get_size(parts[k].op));
        opnd_t reg = opnd_create_reg(bytes == 32 ? scratch : YMM_TO_XMM(scratch));
        int load = bytes >= 16 ? OP_vmovdqu : bytes == 8 ? OP_vmovq : OP_vmovd;
        instrlist_append(&probe, instr_create_1dst_1src(dc, load, reg, parts[k].op));
    }
    instrlist_append(&probe, RESTORE_SIMD_FROM_SIZED_TLS(dc, scratch, slot, OPSZ_32));
    instr_t *head = instrlist_first(&probe), *tail = instrlist_last(&probe);
    head->prev = at->prev;
    if (at->prev != NULL)
        at->prev->next = head;
    tail->next = at;
    at->prev = tail;
}

/* The application memory operand an instruction reads, or a null operand. */
static opnd_t
app_memory_source(instr_t *instr)
{
    for (int i = 0; i < instr_num_dsts(instr); ++i) {
        if (opnd_is_memory_reference(instr_get_dst(instr, i)))
            return opnd_create_null();
    }
    for (int i = 0; i < instr_num_srcs(instr); ++i) {
        opnd_t op = instr_get_src(instr, i);
        if (opnd_is_memory_reference(op) &&
            !(opnd_is_base_disp(op) && reg_is_simd(opnd_get_index(op))))
            return op;
    }
    return opnd_create_null();
}

/* Opcodes whose unmasked EVEX form computes what their VEX form does. Each
 * EVEX template is its VEX template behind an opmask operand, and a register
 * in the r/m slot reads the same bits as memory there. The register forms of
 * VMOVSS and VMOVSD, which merge what their loads zero, take only registers. */
static bool
vex_lowerable(int op)
{
    if (op >= OP_vfmadd132ps && op <= OP_vfnmsub231sd)
        return true;
    switch (op) {
    case OP_vaddss: case OP_vaddsd: case OP_vaddps: case OP_vaddpd:
    case OP_vsubss: case OP_vsubsd: case OP_vsubps: case OP_vsubpd:
    case OP_vmulss: case OP_vmulsd: case OP_vmulps: case OP_vmulpd:
    case OP_vdivss: case OP_vdivsd: case OP_vdivps: case OP_vdivpd:
    case OP_vminss: case OP_vminsd: case OP_vminps: case OP_vminpd:
    case OP_vmaxss: case OP_vmaxsd: case OP_vmaxps: case OP_vmaxpd:
    case OP_vsqrtss: case OP_vsqrtsd: case OP_vsqrtps: case OP_vsqrtpd:
    case OP_vcvtss2sd: case OP_vcvtsd2ss:
    case OP_vcomiss: case OP_vcomisd: case OP_vucomiss: case OP_vucomisd:
    case OP_vandps: case OP_vandpd: case OP_vandnps: case OP_vandnpd:
    case OP_vorps: case OP_vorpd: case OP_vxorps: case OP_vxorpd:
    case OP_vunpcklps: case OP_vunpcklpd: case OP_vunpckhps: case OP_vunpckhpd:
    case OP_vmovaps: case OP_vmovapd: case OP_vmovups: case OP_vmovupd:
    case OP_vmovss: case OP_vmovsd: return true;
    default: return false;
    }
}

static opnd_t
high_slot(reg_id_t reg, opnd_size_t size)
{
    uint idx = reg_is_strictly_xmm(reg) ? reg - DR_REG_XMM0 : reg - DR_REG_YMM0;
    return OPND_TLS_FIELD_SZ(TLS_ZMM_idx_SLOT(idx), size);
}

static bool
is_high_reg(opnd_t op)
{
    return opnd_is_reg(op) && (IS_HIGH_XMM_REG(opnd_get_reg(op)) || IS_HIGH_YMM_REG(opnd_get_reg(op)));
}

/* The same operand with a high register renamed to a low one. */
static opnd_t
rename_high(opnd_t op, reg_id_t to)
{
    reg_id_t reg = reg_resize_to_opsz(to, reg_get_size(opnd_get_reg(op)));
    return opnd_is_reg_partial(op) ? opnd_create_reg_partial(reg, opnd_get_size(op)) : opnd_create_reg(reg);
}

static bool
keeps_borrow(instr_t *i, reg_id_t reg, opnd_t slot);
static bool
is_simd_tls_move(instr_t *move);

/* The scratch registers YMM10-15 that i reads or writes, as bits from 0. */
static uint
scratch_uses(instr_t *i)
{
    uint used = 0;
    for (int k = 0; k < instr_num_srcs(i) + instr_num_dsts(i); ++k) {
        opnd_t op = k < instr_num_srcs(i) ? instr_get_src(i, k) : instr_get_dst(i, k - instr_num_srcs(i));
        for (int r = 0; r < opnd_num_regs_used(op); ++r) {
            reg_id_t reg = opnd_get_reg_used(op, r);
            if (!reg_is_vector_simd(reg))
                continue;
            reg = reg_resize_to_opsz(reg, OPSZ_32);
            if (reg >= XMM_TO_YMM(XMM_SPILL_SLOT0) && reg <= XMM_TO_YMM(XMM_SPILL_SLOTMAX))
                used |= 1U << (reg - XMM_TO_YMM(XMM_SPILL_SLOT0));
        }
    }
    return used;
}

/* Fills order with YMM10-15 in the order a lowered instruction should borrow
 * them. coalesce_simd_spills joins a restore and a later save of the same
 * scratch across code that leaves it alone, so first come the scratches an
 * earlier expansion restored with nothing using them since: taking one costs
 * no save. The rest follow by how far ahead the program next uses them,
 * within the straight-line code a borrow can span, furthest first, so the
 * borrow outlasts more expansions. Ties keep the lower register. */
static void
temp_order(instr_t *instr, reg_id_t order[XMM_SPILL_SLOTMAX - XMM_SPILL_SLOT0 + 1])
{
    enum { NUM = XMM_SPILL_SLOTMAX - XMM_SPILL_SLOT0 + 1, WINDOW = 32, ALL = (1U << NUM) - 1 };
    int score[NUM];
    for (int k = 0; k < NUM; ++k)
        score[k] = WINDOW;
    uint decided = 0;
    int n = 0;
    for (instr_t *i = instr->next; n < WINDOW && decided != ALL && keeps_borrow(i, DR_REG_NULL, opnd_create_null());
         i = i->next, ++n) {
        for (uint used = scratch_uses(i) & ~decided; used != 0; used &= used - 1)
            score[__builtin_ctz(used)] = n;
        decided |= scratch_uses(i);
    }
    decided = 0;
    n = 0;
    for (instr_t *i = instr->prev; n < WINDOW && decided != ALL && keeps_borrow(i, DR_REG_NULL, opnd_create_null());
         i = i->prev, ++n) {
        uint used = scratch_uses(i) & ~decided;
        if (used == 0)
            continue;
        decided |= used;
        /* A restore of a scratch from its own slot ends its previous borrow. */
        if (is_simd_tls_move(i) && opnd_is_reg(instr_get_dst(i, 0)) && (used & (used - 1)) == 0) {
            reg_id_t ymm = XMM_TO_YMM(XMM_SPILL_SLOT0) + __builtin_ctz(used);
            if (opnd_same(instr_get_dst(i, 0), opnd_create_reg(ymm)) &&
                opnd_same(instr_get_src(i, 0),
                          OPND_TLS_FIELD_SZ(TLS_ZMM_idx_SLOT(TO_YMM_REG_INDEX(ymm)), OPSZ_32)))
                score[__builtin_ctz(used)] += WINDOW + 1;
        }
    }
    for (int k = 0; k < NUM; ++k) {
        int j = k;
        for (; j > 0 && score[order[j - 1] - XMM_SPILL_SLOT0] < score[k]; --j)
            order[j] = order[j - 1];
        order[j] = XMM_SPILL_SLOT0 + k;
    }
}

/* A VEX write zeroes bits 511:256 of its register, which dravx keeps in TLS
 * and only marks as zero. While every ZMM0-15 upper half is zero a mark
 * changes nothing, so blocks leave the marks out. No VEX instruction writes
 * ZMM16-31, and a lowered EVEX write to XMM16-31 or YMM16-31 always stores
 * the zeros above it, so nothing here depends on ZMM16-31.
 *
 * zmm_upper_marks says whether blocks get the marks, and every block is built
 * and rebuilt for translation under one value of it: it turns true only inside
 * a cache reset that suspended and translated every thread and then deleted
 * every block. Until then a block ends right after its first instruction with
 * a ZMM0-15 destination, and an XRSTOR block right after the XRSTOR, in a
 * special exit. A thread whose ZMM0-15 upper halves are then not all zero is
 * dirty: it runs only blocks of its own that have the marks (see
 * rewrite_dirty_fragment) until they are zero again. zmm_upper_live says the
 * marks are wanted for every thread. While it is true and the marks are off,
 * no thread enters the cache from d_r_dispatch; each retries the reset
 * instead, so a reset that fails is not lost. */
static volatile bool zmm_upper_live;
static volatile bool zmm_upper_marks;

/* Whether blocks built from ilist get the marks: always once they are on,
 * and for a dirty thread's own blocks before. The build sets
 * ilist->zmm_marked, so the choice ends with the build. */
static bool
marks_on(instrlist_t *ilist)
{
    return zmm_upper_marks || !DYNAMO_OPTION(enable_reset) || ilist->zmm_marked;
}

/* Lower an unmasked XMM or YMM form without broadcast or embedded rounding to
 * its VEX form. A high register in the r/m slot is read from its TLS copy;
 * other high registers get a borrowed YMM10-15. A high destination is stored
 * back with zeros above its VEX result, a low one is left for the driver to
 * mark. Returns NULL, leaving the instruction alone, for any other form. */
static instr_t *
lower_to_vex(dcontext_t *dc, instrlist_t *ilist, instr_t *instr)
{
    int op = instr_get_opcode(instr);
    int nsrc = instr_num_srcs(instr), ndst = instr_num_dsts(instr), first = 0;
    if (!vex_lowerable(op) || ndst > 1 || nsrc > 4 || instr_get_prefix_flag(instr, PREFIX_EVEX_b))
        return NULL;
    if (nsrc > 0 && opnd_is_reg(instr_get_src(instr, 0)) && IS_MASK_REG(opnd_get_reg(instr_get_src(instr, 0)))) {
        if (opnd_get_reg(instr_get_src(instr, 0)) != DR_REG_K0)
            return NULL;
        first = 1;
    }
    opnd_t srcs[4], dsts[1];
    reg_id_t high[4], temp[4];
    int nhigh = 0;
    for (int i = 0; i < nsrc + ndst; ++i) {
        opnd_t o = i < nsrc ? instr_get_src(instr, i) : instr_get_dst(instr, i - nsrc);
        if (opnd_is_reg(o) && reg_is_strictly_zmm(opnd_get_reg(o)))
            return NULL;
        if (opnd_is_base_disp(o) && reg_is_simd(opnd_get_index(o)))
            return NULL;
    }
    for (int i = first; i < nsrc; ++i)
        srcs[i - first] = instr_get_src(instr, i);
    nsrc -= first;
    if (ndst > 0)
        dsts[0] = instr_get_dst(instr, 0);
    /* At most one high source moves into the r/m slot, and only when no other
     * operand names its register. */
    int rm = -1;
    for (int i = 0; i < nsrc && rm < 0; ++i) {
        if (!is_high_reg(srcs[i]))
            continue;
        reg_id_t reg = opnd_get_reg(srcs[i]);
        bool alone = true;
        for (int j = 0; j < nsrc + ndst && alone; ++j) {
            opnd_t o = j < nsrc ? srcs[j] : dsts[0];
            alone = j == i || !is_high_reg(o) ||
                reg_resize_to_opsz(opnd_get_reg(o), OPSZ_32) != reg_resize_to_opsz(reg, OPSZ_32);
        }
        if (!alone)
            continue;
        /* Other high registers will be renamed, so let low ones stand in
         * while asking the encoder for a VEX template. */
        instr_t *probe = instr_build(dc, op, ndst, nsrc);
        for (int j = 0; j < nsrc + ndst; ++j) {
            opnd_t o = j < nsrc ? srcs[j] : dsts[0];
            if (j == i)
                o = high_slot(reg, opnd_get_size(o));
            else if (is_high_reg(o))
                o = rename_high(o, DR_REG_YMM0);
            if (j < nsrc)
                instr_set_src(probe, j, o);
            else
                instr_set_dst(probe, 0, o);
        }
        const instr_info_t *info = get_encoding_info(probe);
        if (info != NULL && !TEST(REQUIRES_EVEX, info->flags))
            rm = i;
        instr_destroy(dc, probe);
    }
    instrlist_t seq;
    instrlist_init(&seq);
    reg_id_t order[XMM_SPILL_SLOTMAX - XMM_SPILL_SLOT0 + 1];
    int next = -1;
    for (int i = 0; i < nsrc + ndst; ++i) {
        opnd_t *o = i < nsrc ? &srcs[i] : &dsts[0];
        if (!is_high_reg(*o))
            continue;
        reg_id_t reg = opnd_get_reg(*o);
        if (i == rm) {
            *o = high_slot(reg, opnd_get_size(*o));
            continue;
        }
        int h = 0;
        while (h < nhigh && high[h] != reg_resize_to_opsz(reg, OPSZ_32))
            ++h;
        if (h == nhigh) {
            if (next < 0) {
                temp_order(instr, order);
                next = 0;
            }
            while (next < (int)BUFFER_SIZE_ELEMENTS(order) && instr_uses_reg(instr, order[next]))
                ++next;
            if (next == (int)BUFFER_SIZE_ELEMENTS(order)) {
                instrlist_clear(dc, &seq);
                return NULL;
            }
            high[nhigh] = reg_resize_to_opsz(reg, OPSZ_32);
            temp[nhigh++] = XMM_TO_YMM(order[next]);
            instrlist_append(&seq, SAVE_SIMD_TO_SIZED_TLS(dc, XMM_TO_YMM(order[next]),
                             TLS_ZMM_idx_SLOT(TO_XMM_REG_INDEX(order[next])), OPSZ_32));
            /* Sources come first, so a destination seen first is not read. */
            if (i < nsrc)
                instrlist_append(&seq, RESTORE_SIMD_FROM_SIZED_TLS(dc, temp[h],
                                 TLS_ZMM_idx_SLOT(high[h] - DR_REG_YMM0), OPSZ_32));
            ++next;
        }
        *o = rename_high(*o, temp[h]);
    }
    instr_t *lowered = instr_build(dc, op, ndst, nsrc);
    for (int j = 0; j < nsrc; ++j)
        instr_set_src(lowered, j, srcs[j]);
    if (ndst > 0)
        instr_set_dst(lowered, 0, dsts[0]);
    const instr_info_t *info = get_encoding_info(lowered);
    if (info == NULL || TEST(REQUIRES_EVEX, info->flags)) {
        instr_destroy(dc, lowered);
        instrlist_clear(dc, &seq);
        return NULL;
    }
    instrlist_append(&seq, lowered);
    if (ndst > 0 && is_high_reg(instr_get_dst(instr, 0))) {
        reg_id_t reg = reg_resize_to_opsz(opnd_get_reg(instr_get_dst(instr, 0)), OPSZ_32);
        reg_id_t t = temp[0];
        for (int h = 0; h < nhigh; ++h) {
            if (high[h] == reg)
                t = temp[h];
        }
        ushort slot = TLS_ZMM_idx_SLOT(reg - DR_REG_YMM0);
        instrlist_append(&seq, SAVE_SIMD_TO_SIZED_TLS(dc, t, slot, OPSZ_32));
        instrlist_append(&seq, INSTR_CREATE_vpxor(dc, opnd_create_reg(YMM_TO_XMM(t)),
                         opnd_create_reg(YMM_TO_XMM(t)), opnd_create_reg(YMM_TO_XMM(t))));
        instrlist_append(&seq, SAVE_SIMD_TO_SIZED_TLS(dc, t, slot + SIZE_OF_YMM, OPSZ_32));
    }
    for (int h = 0; h < nhigh; ++h)
        instrlist_append(&seq, RESTORE_SIMD_FROM_SIZED_TLS(dc, temp[h],
                         TLS_ZMM_idx_SLOT(temp[h] - DR_REG_YMM0), OPSZ_32));
    instrlist_remove(ilist, instr);
    instr_destroy(dc, instr);
    return instrlist_first(&seq);
}

/** @brief binary rewriting driver, single instr as granularity */
instr_t *
exec_rewrite_avx512_instr(dcontext_t *dcontext, instrlist_t *ilist, instr_t *instr, app_pc instr_start)
{
    int avx512_opcode = instr_get_opcode(instr);
    if (avx512_opcode < AVX512_FIRST_OP || avx512_opcode > AVX512_LAST_OP)
        return rw_func_empty(dcontext, ilist, instr, instr_start);
    /* The handlers destroy instr. */
    bool mangled = instr_is_our_mangling(instr);
    instrlist_t pre;
    instrlist_init(&pre);
    reg_id_t far = far_disp_prologue(dcontext, instr, &pre);
    /* An aligned 64-byte operand never crosses a page. */
    opnd_t source = app_memory_source(instr);
    if (!opnd_is_null(source) && opnd_size_in_bytes(opnd_get_size(source)) == 64 &&
        (avx512_opcode == OP_vmovdqa32 || avx512_opcode == OP_vmovdqa64 ||
         avx512_opcode == OP_vmovaps || avx512_opcode == OP_vmovapd))
        source = opnd_create_null();
    instr_t *result = lower_to_vex(dcontext, ilist, instr);
    if (result == NULL)
        result = rewrite_funcs[TO_AVX512_RWFUNC_INDEX(avx512_opcode)](dcontext, ilist, instr, instr_start);
    if (result == NULL)
        unsupported_form(dcontext, instr_start);
    if (!opnd_is_null(source)) {
        split_load_probe(dcontext, result, source);
        while (result->prev != NULL)
            result = result->prev;
    }
    if (far != DR_REG_NULL) {
        instr_t *last = result;
        while (last->next != NULL)
            last = last->next;
        instr_t *restore = RESTORE_FROM_TLS(dcontext, far, TLS_REG0_SLOT);
        last->next = restore;
        restore->prev = last;
        instrlist_last(&pre)->next = result;
        result->prev = instrlist_last(&pre);
        result = instrlist_first(&pre);
    }
    for (instr_t *i = result; i != NULL; i = i->next) {
        /* An unencodable replacement makes the cache emitter advance from NULL. */
        if (!instr_is_label(i) && !instr_raw_bits_valid(i) && get_encoding_info(i) == NULL)
            unsupported_form(dcontext, instr_start);
        /* A fault anywhere in the expansion belongs to the original instruction. */
        instr_set_translation(i, instr_start);
        /* DR marks a far rip-relative instruction as mangling so its scratch
         * spill stays live; the expansion must keep that region whole.
         */
        if (mangled)
            instr_set_our_mangling(i, true);
    }
    return result;
}

/* The XSAVE family runs natively, so it saves and restores only the hardware
 * registers. Those hold the program's x87, SSE and AVX state, but its opmask,
 * ZMM_Hi256 and Hi16_ZMM components live in dravx's TLS copy. A call after
 * each instruction moves those components between the area and the copy,
 * keeping the layout and XSTATE_BV the hardware wrote for the rest. The call
 * saves no vector registers, so the helper must not touch any. FXSAVE and
 * FXRSTOR cover x87 and XMM0-15 only and need nothing; XSAVES and XRSTORS
 * fault at CPL 3.
 */

enum { XS_SAVE, XS_SAVEC, XS_RSTOR, XS_KIND = 0xff, XS_ADDR32 = 1 << 16, XS_EXIT = 1 << 17 };
enum { XS_OPMASK = 5, XS_HI256, XS_HI16, XS_AVX512 = 0xe0 };

bool
rewrite_is_xstate_op(instr_t *instr)
{
    switch (instr_get_opcode(instr)) {
    case OP_xsave32:
    case OP_xsave64:
    case OP_xsaveopt32:
    case OP_xsaveopt64:
    case OP_xsavec32:
    case OP_xsavec64:
    case OP_xrstor32:
    case OP_xrstor64: return true;
    default: return false;
    }
}

static struct {
    volatile bool ready;
    uint64 xcr0;
    uint offset[XS_HI16 + 1], size[XS_HI16 + 1];
    bool align[XS_HI16 + 1];
} xs_layout;

#define XS_REGS_ONLY __attribute__((target("no-sse,no-mmx")))

static XS_REGS_ONLY void
xs_cpuid(uint leaf, uint sub, uint *a, uint *b, uint *c)
{
    uint d;
    __asm__ volatile("cpuid" : "=a"(*a), "=b"(*b), "=c"(*c), "=d"(d) : "a"(leaf), "c"(sub));
}

/* Threads racing here compute the same values. */
static XS_REGS_ONLY void
xs_init(void)
{
    uint lo, hi, c;
    __asm__ volatile("xgetbv" : "=a"(lo), "=d"(hi) : "c"(0));
    xs_layout.xcr0 = ((uint64)hi << 32) | lo;
    /* Test only: ignore the host's AVX-512 xstate, so the private copy is the
     * only carrier, as on a host without it. The frames and XSAVE areas the
     * program sees still have this host's layout and contents. */
    if (DYNAMO_OPTION(rw_no_host_avx512_xstate))
        xs_layout.xcr0 &= ~(uint64)XS_AVX512;
    for (int i = 2; i <= XS_HI16; ++i) {
        if (TEST(1ULL << i, xs_layout.xcr0)) {
            xs_cpuid(0xd, i, &xs_layout.size[i], &xs_layout.offset[i], &c);
            xs_layout.align[i] = TEST(2, c);
        }
    }
    __asm__ volatile("" ::: "memory");
    xs_layout.ready = true;
}

/* Components after 7 follow the ones dravx copies, so bits 2-6 decide. */
static XS_REGS_ONLY byte *
xs_component(byte *area, uint64 xcomp, int i)
{
    if (!TEST(1ULL << 63, xcomp))
        return area + xs_layout.offset[i];
    uint off = 576;
    for (int j = 2; j <= i; ++j) {
        if (!TEST(1ULL << j, xcomp))
            continue;
        if (xs_layout.align[j])
            off = ALIGN_FORWARD(off, 64);
        if (j == i)
            break;
        off += xs_layout.size[j];
    }
    return area + off;
}

static XS_REGS_ONLY void
xs_copy(uint64 *to, const uint64 *from, int qwords)
{
    for (int i = 0; i < qwords; ++i)
        to[i] = from[i];
}

static XS_REGS_ONLY void
xs_zero(uint64 *to, int qwords)
{
    for (int i = 0; i < qwords; ++i)
        to[i] = 0;
}

static XS_REGS_ONLY bool
xs_nonzero(const uint64 *from, int qwords)
{
    uint64 any = 0;
    for (int i = 0; i < qwords; ++i)
        any |= from[i];
    return any != 0;
}

static XS_REGS_ONLY void
xs_save(spill_state_t *s, byte *area, uint64 rfbm, bool compacted)
{
    uint64 *bv = (uint64 *)(area + 512);
    uint64 xcomp = compacted ? *(uint64 *)(area + 520) : 0;
    /* XSTATE_BV reports a component in use. Every requested one is written,
     * zeros for the initial state, so no bytes of an earlier XRSTOR remain. */
    uint64 inuse = 0;
    if (TEST(1 << XS_OPMASK, rfbm)) {
        uint64 *to = (uint64 *)xs_component(area, xcomp, XS_OPMASK);
        xs_copy(to, (uint64 *)s->k_regs, 8);
        if (xs_nonzero(to, 8))
            inuse |= 1 << XS_OPMASK;
    }
    if (TEST(1 << XS_HI256, rfbm)) {
        uint64 *to = (uint64 *)xs_component(area, xcomp, XS_HI256);
        for (int r = 0; r < 16; ++r) {
            if (s->vex_zero[r] == 0)
                xs_copy(to + 4 * r, &s->zmm_regs[r].u64[4], 4);
            else
                xs_zero(to + 4 * r, 4);
        }
        if (xs_nonzero(to, 16 * 4))
            inuse |= 1 << XS_HI256;
    }
    if (TEST(1 << XS_HI16, rfbm)) {
        uint64 *to = (uint64 *)xs_component(area, xcomp, XS_HI16);
        xs_copy(to, s->zmm_regs[16].u64, 16 * 8);
        if (xs_nonzero(to, 16 * 8))
            inuse |= 1 << XS_HI16;
    }
    *bv = (*bv & ~rfbm) | inuse;
}

/* The hardware XRSTOR already checked the header and loaded the rest. */
static XS_REGS_ONLY void
xs_restore(spill_state_t *s, byte *area, uint64 rfbm)
{
    uint64 bv = *(uint64 *)(area + 512), xcomp = *(uint64 *)(area + 520);
    if (TEST(1 << XS_OPMASK, rfbm)) {
        if (TEST(1 << XS_OPMASK, bv))
            xs_copy((uint64 *)s->k_regs, (uint64 *)xs_component(area, xcomp, XS_OPMASK), 8);
        else
            xs_zero((uint64 *)s->k_regs, 8);
    }
    if (TEST(1 << XS_HI256, rfbm)) {
        uint64 *from = (uint64 *)xs_component(area, xcomp, XS_HI256);
        for (int r = 0; r < 16; ++r) {
            /* The initial state is the marker VEX writes leave. */
            if (TEST(1 << XS_HI256, bv))
                xs_copy(&s->zmm_regs[r].u64[4], from + 4 * r, 4);
            s->vex_zero[r] = TEST(1 << XS_HI256, bv) ? 0 : 0xff;
        }
    }
    if (TEST(1 << XS_HI16, rfbm)) {
        if (TEST(1 << XS_HI16, bv))
            xs_copy(s->zmm_regs[16].u64, (uint64 *)xs_component(area, xcomp, XS_HI16), 16 * 8);
        else
            xs_zero(s->zmm_regs[16].u64, 16 * 8);
    }
}

/* A signal frame holds a standard-format xstate of size bytes whose features
 * are the kernel's: saving fills its AVX-512 components from the TLS copy,
 * loading takes them back. The caller catches faults. */
XS_REGS_ONLY void
rewrite_xstate_signal(dcontext_t *dc, byte *xstate, uint size, uint64 features, bool load)
{
    if (!xs_layout.ready)
        xs_init();
    uint64 rfbm = features & xs_layout.xcr0 & XS_AVX512;
    for (int i = XS_OPMASK; i <= XS_HI16; ++i) {
        if (xs_layout.offset[i] + xs_layout.size[i] > size)
            rfbm &= ~(1ULL << i);
    }
    if (rfbm == 0)
        return;
    spill_state_t *s = &dc->local_state->spill_space;
    if (load)
        xs_restore(s, xstate, rfbm);
    else
        xs_save(s, xstate, rfbm, false);
}

/* Called after the instruction succeeded with the address parts of its
 * memory operand and the program's EDX:EAX. */
static XS_REGS_ONLY void
xs_helper(uint info, ptr_int_t disp, reg_t base, reg_t index, reg_t xax, reg_t xdx)
{
    /* The block's special exit has d_r_dispatch check what this loaded. */
    if (TEST(XS_EXIT, info))
        get_thread_private_dcontext()->upcontext.upcontext.exit_reason = EXIT_REASON_ZMM_UPPER;
    if (!xs_layout.ready)
        xs_init();
    uint64 rfbm = ((xdx << 32) | (uint)xax) & xs_layout.xcr0 & XS_AVX512;
    if (rfbm == 0)
        return;
    ptr_uint_t addr = base + index * ((info >> 8) & 0xff) + disp;
    if (TEST(XS_ADDR32, info))
        addr = (uint)addr;
    dcontext_t *dc = get_thread_private_dcontext();
    spill_state_t *s = &dc->local_state->spill_space;
    /* The hardware access just succeeded, but a component it skipped can
     * still lie on an unmapped page. */
    TRY_EXCEPT(
        dc,
        {
            if ((info & XS_KIND) == XS_RSTOR)
                xs_restore(s, (byte *)addr, rfbm);
            else
                xs_save(s, (byte *)addr, rfbm, (info & XS_KIND) == XS_SAVEC);
        },
        {});
}

bool
rewrite_xstate_op(dcontext_t *dc, instrlist_t *ilist, instr_t *instr)
{
    int op = instr_get_opcode(instr);
    opnd_t mem = opnd_create_null();
    for (int i = 0; i < instr_num_srcs(instr) + instr_num_dsts(instr); ++i) {
        opnd_t o = i < instr_num_srcs(instr) ? instr_get_src(instr, i) : instr_get_dst(instr, i - instr_num_srcs(instr));
        if (opnd_is_memory_reference(o))
            mem = o;
    }
    /* DR keeps the TLS segment for itself: such an operand is NYI. */
    if (opnd_is_far_memory_reference(mem)) {
        rewrite_failure(dc, "unimplemented", instr,
                        instr->translation != NULL ? instr->translation : instr_get_raw_bits(instr));
        return false;
    }
    uint info = op == OP_xrstor32 || op == OP_xrstor64 ? XS_RSTOR
        : op == OP_xsavec32 || op == OP_xsavec64     ? XS_SAVEC
                                                     : XS_SAVE;
    /* Blocks without upper-zero marks may follow one that loads a nonzero
     * upper half, so leave the cache to look before running any. */
    if (info == XS_RSTOR && !zmm_upper_marks && DYNAMO_OPTION(enable_reset))
        info |= XS_EXIT;
    opnd_t disp, base = OPND_CREATE_INT32(0), index = OPND_CREATE_INT32(0);
    if (opnd_is_base_disp(mem)) {
        reg_id_t b = opnd_get_base(mem), x = opnd_get_index(mem);
        /* With an address-size prefix the 64-bit sum truncates to the same address. */
        if (reg_is_32bit(b) || reg_is_32bit(x))
            info |= XS_ADDR32;
        if (b != DR_REG_NULL)
            base = opnd_create_reg(reg_to_pointer_sized(b));
        if (x != DR_REG_NULL)
            index = opnd_create_reg(reg_to_pointer_sized(x));
        info |= (x == DR_REG_NULL ? 0 : opnd_get_scale(mem)) << 8;
        disp = OPND_CREATE_INTPTR(opnd_get_disp(mem));
    } else
        disp = OPND_CREATE_INTPTR(opnd_get_addr(mem));
    dr_insert_clean_call_ex(dc, ilist, instr_get_next(instr), (void *)xs_helper, DR_CLEANCALL_NOSAVE_XMM, 6,
                            OPND_CREATE_INT32(info), disp, base, index, opnd_create_reg(DR_REG_XAX),
                            opnd_create_reg(DR_REG_XDX));
    return TEST(XS_EXIT, info);
}

void
verify_avx512_bb(dcontext_t *dcontext, instrlist_t *ilist)
{
    for (instr_t *i = ilist->first; i != NULL; i = i->next) {
        if (!instr_ok_to_emit(i) || instr_is_label(i))
            continue;
        /* Synthesized IR has no decoded prefix. Ask the encoder which template
         * it will use: a VEX opcode can also encode as EVEX with high registers.
         */
        const instr_info_t *info = instr_raw_bits_valid(i) || instr_get_opcode(i) < AVX512_FIRST_OP
            ? NULL : get_encoding_info(i);
        if (instr_get_prefix_flag(i, PREFIX_EVEX) || instr_is_opmask(i) ||
            (info != NULL && TEST(REQUIRES_EVEX, info->flags))) {
            app_pc pc = i->translation != NULL ? i->translation : instr_get_raw_bits(i);
            rewrite_failure(dcontext, "verify", i, pc);
        }
    }
}

/* A fault inside a rewritten sequence must show the program's registers,
 * but the sequence borrows GPRs, the arithmetic flags and YMM registers,
 * saving each to a TLS slot first. DR's own fault walk only knows its
 * mangling spills, so recover these here: replay the fragment up to the
 * faulting instruction, note where each borrowed register's program value
 * lives, and put it back into the context. Indices 0-15 are RAX-R15, 16-31
 * YMM0-15, 32 the flags (stored in the lahf/seto format), 33 MXCSR (dirty
 * while a sequence runs under its own MXCSR, slot the stmxcsr copy).
 * rax_flags says RAX holds the flags from lahf and seto, which add al, 0x7f
 * and sahf put back without a TLS copy. */
enum { TRACK_YMM = 16, TRACK_FLAGS = 32, TRACK_MXCSR = 33, TRACK_NUM = 34 };
typedef struct {
    int slot;   /* TLS offset holding the program value, or -1 */
    bool dirty; /* the machine register no longer holds it */
} track_t;

static reg_id_t
track_reg(int idx)
{
    return idx < TRACK_YMM ? DR_REG_RAX + idx : DR_REG_YMM0 + idx - TRACK_YMM;
}

static int
track_index(reg_id_t reg)
{
    if (reg >= DR_REG_RAX && reg <= DR_REG_R15)
        return reg - DR_REG_RAX;
    if (reg >= DR_REG_YMM0 && reg <= DR_REG_YMM15)
        return TRACK_YMM + reg - DR_REG_YMM0;
    return -1;
}

static bool
tls_operand(opnd_t op, int *off, int *size)
{
    if (!opnd_is_far_base_disp(op) || opnd_get_segment(op) != SEG_TLS)
        return false;
    *off = opnd_get_disp(op);
    *size = opnd_get_base(op) == DR_REG_NULL && opnd_get_index(op) == DR_REG_NULL
        ? opnd_size_in_bytes(opnd_get_size(op)) : -1; /* -1: address unknown */
    return true;
}

/* Whether the application instruction at pc is one the rewriter replaced. */
static bool
rewritten_at(dcontext_t *dc, app_pc pc, instr_noalloc_t *noalloc)
{
    instr_noalloc_init(dc, noalloc);
    instr_t *orig = instr_from_noalloc(noalloc);
    return decode(dc, pc, orig) != NULL && (instr_get_prefix_flag(orig, PREFIX_EVEX) || instr_is_opmask(orig));
}

bool
rewrite_is_expansion(dcontext_t *dc, instr_t *inst)
{
    instr_noalloc_t noalloc;
    return instr_is_meta(inst) && instr_get_translation(inst) != NULL &&
        rewritten_at(dc, instr_get_translation(inst), &noalloc);
}

static void
track_reset(track_t *t, bool keep_simd)
{
    for (int i = 0; i < TRACK_NUM; ++i) {
        if (!keep_simd || i < TRACK_YMM || i >= TRACK_FLAGS)
            t[i] = (track_t) { -1, false };
    }
}

static uint
vector_writes(instr_t *instr);

/* Between two rewritten instructions, the first one's results are the
 * program's values. A SIMD temporary may stay borrowed across the boundary
 * because coalesce_simd_spills drops a restore followed by a save. */
static void
track_boundary(track_t *t, instr_t *orig)
{
    track_reset(t, true);
    for (uint regs = vector_writes(orig) & 0xffff; regs; regs &= regs - 1)
        t[TRACK_YMM + __builtin_ctz(regs)] = (track_t) { -1, false };
}

/* rax_tls: the range of TLS offsets RAX holds while a compress or expand
 * walks a ZMM slot (a mov of the start, then an add per element, some
 * skipped), or -1. */
static void
track_instr(track_t *t, instr_t *i, bool *rax_flags, int *rax_tls)
{
    int op = instr_get_opcode(i), off, size;
    opnd_t src = instr_num_srcs(i) > 0 ? instr_get_src(i, 0) : opnd_create_null();
    opnd_t dst = instr_num_dsts(i) > 0 ? instr_get_dst(i, 0) : opnd_create_null();
    if (instr_writes_to_reg(i, DR_REG_RAX, DR_QUERY_INCLUDE_COND_DSTS)) {
        bool rax = opnd_is_reg(dst) && opnd_get_reg(dst) == DR_REG_RAX && opnd_is_immed_int(src);
        if (rax && op == OP_mov_imm)
            rax_tls[0] = rax_tls[1] = (int)opnd_get_immed_int(src);
        else if (rax && op == OP_add && rax_tls[0] >= 0)
            rax_tls[1] += (int)opnd_get_immed_int(src);
        else
            rax_tls[0] = -1;
    }
    if (op == OP_vldmxcsr || op == OP_ldmxcsr) {
        /* Loading the saved copy ends the sequence's own MXCSR. */
        t[TRACK_MXCSR].dirty = !(tls_operand(src, &off, &size) && size == 4 && off == t[TRACK_MXCSR].slot);
        return;
    }
    if (instr_num_dsts(i) == 1 && tls_operand(dst, &off, &size)) {
        if (size < 0 && rax_tls[0] >= 0 && opnd_get_base(dst) == DR_REG_RAX && opnd_get_index(dst) == DR_REG_NULL) {
            off += rax_tls[0];
            size = rax_tls[1] - rax_tls[0] + opnd_size_in_bytes(opnd_get_size(dst));
        }
        for (int k = 0; k < TRACK_NUM; ++k) {
            int width = k == TRACK_MXCSR ? 4 : k >= TRACK_YMM && k < TRACK_FLAGS ? 32 : 8;
            if (t[k].slot >= 0 && (size < 0 || (off < t[k].slot + width && t[k].slot < off + size)))
                t[k].slot = -1;
        }
        /* Keep the first copy: a sequence may store MXCSR twice and edit the second. */
        if ((op == OP_vstmxcsr || op == OP_stmxcsr) && size == 4 && !t[TRACK_MXCSR].dirty && t[TRACK_MXCSR].slot < 0)
            t[TRACK_MXCSR].slot = off;
        int idx = opnd_is_reg(src) ? track_index(opnd_get_reg(src)) : -1;
        bool move = op == OP_mov_st || op == OP_vmovdqu || op == OP_vmovdqa || op == OP_vmovups;
        if (move && idx == 0 && *rax_flags && size == 8)
            t[TRACK_FLAGS].slot = off;
        else if (move && idx >= 0 && !t[idx].dirty && size == (idx < TRACK_YMM ? 8 : 32))
            t[idx].slot = off;
        return;
    }
    if (opnd_is_reg(dst) && instr_num_dsts(i) == 1 && tls_operand(src, &off, &size)) {
        int idx = track_index(opnd_get_reg(dst));
        if (idx >= 0 && t[idx].slot == off && size == (idx < TRACK_YMM ? 8 : 32)) {
            t[idx].dirty = false;
            *rax_flags &= idx != 0;
            return;
        }
    }
    if (op == OP_lahf) {
        *rax_flags = !t[TRACK_FLAGS].dirty;
        t[0].dirty = true;
        return;
    }
    if (op == OP_seto && *rax_flags) {
        t[0].dirty = true;
        return;
    }
    if (op == OP_add && *rax_flags && opnd_is_reg(dst) && opnd_get_reg(dst) == DR_REG_AL &&
        opnd_is_immed_int(src) && opnd_get_immed_int(src) == 0x7f) {
        t[TRACK_FLAGS].dirty = true;
        return;
    }
    if (op == OP_sahf && (t[TRACK_FLAGS].slot >= 0 || *rax_flags)) {
        t[TRACK_FLAGS].dirty = false;
        *rax_flags = false;
        return;
    }
    for (int k = 0; k < TRACK_FLAGS; ++k) {
        if (instr_writes_to_reg(i, track_reg(k), DR_QUERY_INCLUDE_COND_DSTS)) {
            t[k].dirty = true;
            *rax_flags &= k != 0;
        }
    }
    if (TESTANY(EFLAGS_WRITE_ARITH, instr_get_eflags(i, DR_QUERY_INCLUDE_ALL)))
        t[TRACK_FLAGS].dirty = true;
}

void
rewrite_restore_fault_state(dcontext_t *dc, instrlist_t *ilist, instr_t *fault, priv_mcontext_t *mc)
{
    /* Any other fault or signal costs one decode of its app instruction. */
    instr_noalloc_t noalloc;
    dc->fault_mxcsr_valid = false;
    /* DR restores a far rip-relative operand's scratch register after the
     * instruction in an epilogue that translates to the next one. The
     * instruction it ends has run, but the register still holds DR's value. */
    app_pc owner = instr_is_our_mangling_epilogue(fault) && instr_get_prev(fault) != NULL
        ? instr_get_translation(instr_get_prev(fault))
        : instr_get_translation(fault);
    if (owner == NULL)
        return;
    if (!rewritten_at(dc, owner, &noalloc)) {
        /* A YMM can stay borrowed across application instructions only after a
         * sequence saved it (coalesce_simd_spills). */
        instr_t *save = instr_get_prev(fault);
        for (; save != NULL; save = instr_get_prev(save)) {
            int off, size;
            if (instr_get_opcode(save) == OP_vmovdqu && instr_num_srcs(save) == 1 &&
                opnd_is_reg(instr_get_src(save, 0)) && reg_is_strictly_ymm(opnd_get_reg(instr_get_src(save, 0))) &&
                tls_operand(instr_get_dst(save, 0), &off, &size) && size == 32)
                break;
        }
        if (save == NULL)
            return;
    }
    track_t t[TRACK_NUM];
    track_reset(t, false);
    app_pc cur = NULL;
    bool rewritten = false, rax_flags = false;
    int rax_tls[2] = { -1, -1 };
    instr_t *ahead = NULL;
    for (instr_t *i = instrlist_first(ilist); i != NULL; i = instr_get_next(i)) {
        app_pc pc = instr_get_translation(i);
        if (pc != NULL) {
            ahead = NULL;
            /* An epilogue's writes belong to the instruction it ends. */
            if (instr_is_our_mangling_epilogue(i))
                pc = cur;
        } else {
            /* The driver's code between two expansions, such as the ZMM upper
             * resolution, runs once the earlier instruction has completed. */
            if (ahead == NULL) {
                for (ahead = i; ahead != NULL && instr_get_translation(ahead) == NULL;)
                    ahead = instr_get_next(ahead);
            }
            pc = ahead == NULL ? NULL : instr_get_translation(ahead);
        }
        if (pc != NULL && pc != cur) {
            if (rewritten)
                track_boundary(t, instr_from_noalloc(&noalloc));
            rewritten = rewritten_at(dc, pc, &noalloc);
            cur = pc;
            rax_tls[0] = -1;
            if (!rewritten)
                track_reset(t, true);
        }
        if (i == fault)
            break;
        if (instr_is_label(i))
            continue;
        if (instr_get_translation(i) != NULL && !rewritten) {
            /* Its writes are the program's values. */
            track_boundary(t, i);
            continue;
        }
        track_instr(t, i, &rax_flags, rax_tls);
    }
    byte *spill = (byte *)&dc->local_state->spill_space;
    for (int k = 0; k < TRACK_NUM; ++k) {
        if (!t[k].dirty)
            continue;
        if (k == TRACK_MXCSR && t[k].slot >= 0) {
            /* priv_mcontext_t has no MXCSR: translate_sigcontext applies it. */
            dc->fault_mxcsr = *(uint *)(spill + os_local_state_offset((ushort)t[k].slot));
            dc->fault_mxcsr_valid = true;
            continue;
        }
        if (t[k].slot < 0) {
            LOG(THREAD_GET, LOG_INTERP, 1, "dravx: fault at " PFX " leaves %s unrecoverable\n", cur,
                k == TRACK_MXCSR ? "mxcsr" : k == TRACK_FLAGS ? "eflags" : reg_names[track_reg(k)]);
            continue;
        }
        byte *value = spill + os_local_state_offset((ushort)t[k].slot);
        if (k < TRACK_YMM)
            reg_set_value_priv(track_reg(k), mc, *(reg_t *)value);
        else if (k < TRACK_FLAGS)
            memcpy(&mc->simd[k - TRACK_YMM], value, 32);
        else {
            reg_t v = *(reg_t *)value;
            mc->xflags = (mc->xflags & ~EFLAGS_ARITH) | ((v >> 8) & (EFLAGS_ARITH & 0xff)) |
                ((v & 0xff) != 0 ? EFLAGS_OF : 0);
        }
    }
}

/* Only the rewriter's private SIMD slots are safe to bypass. In particular, an
 * application vmovdqu can fault even when its result is immediately overwritten.
 */
static bool
is_simd_tls_move(instr_t *move)
{
    if (move == NULL || move->opcode != OP_vmovdqu || !instr_is_meta(move))
        return false;
    opnd_t src = instr_get_src(move, 0);
    opnd_t dst = instr_get_dst(move, 0);
    opnd_t slot = opnd_is_reg(src) ? dst : src;
    reg_id_t reg = opnd_get_reg(opnd_is_reg(src) ? src : dst);
    if (!((reg >= DR_REG_XMM0 && reg <= DR_REG_XMM15) || (reg >= DR_REG_YMM0 && reg <= DR_REG_YMM15)))
        return false;
    return opnd_is_far_base_disp(slot) && opnd_get_segment(slot) == SEG_TLS &&
        opnd_get_base(slot) == DR_REG_NULL && opnd_get_index(slot) == DR_REG_NULL &&
        opnd_get_size(slot) == reg_get_size(reg) &&
        opnd_get_disp(slot) >= os_tls_offset(TLS_ZMM_idx_SLOT(0)) &&
        opnd_get_disp(slot) <= os_tls_offset(TLS_ZMM_idx_SLOT(MCXT_NUM_SIMD_SLOTS - 1)) + SIZE_OF_YMM;
}

/* Whether reg can stay borrowed, with its program value in slot, across i.
 * i must not observe the register or the whole SIMD state, change the slot,
 * or leave straight-line code. A fault at i recovers the register from the
 * slot, as rewrite_restore_fault_state does inside a sequence. With no
 * register and no slot, this tests only for straight-line code.
 */
static bool
keeps_borrow(instr_t *i, reg_id_t reg, opnd_t slot)
{
    if (i == NULL || instr_is_label(i) || instr_is_cti(i) || instr_is_syscall(i) || instr_is_interrupt(i) ||
        rewrite_is_xstate_op(i) || instr_uses_reg(i, reg))
        return false;
    switch (instr_get_opcode(i)) {
    case OP_vzeroupper:
    case OP_vzeroall:
    case OP_fxsave32:
    case OP_fxsave64:
    case OP_fxrstor32:
    case OP_fxrstor64: return false;
    }
    if (opnd_is_null(slot))
        return true;
    int lo = opnd_get_disp(slot), hi = lo + opnd_size_in_bytes(opnd_get_size(slot));
    for (int k = 0; k < instr_num_srcs(i) + instr_num_dsts(i); ++k) {
        bool dst = k >= instr_num_srcs(i);
        opnd_t op = dst ? instr_get_dst(i, k - instr_num_srcs(i)) : instr_get_src(i, k);
        int off, size;
        if (tls_operand(op, &off, &size) && dst && (size < 0 || (off < hi && lo < off + size)))
            return false;
    }
    return true;
}

/* Whether reg and the TLS slot keep their contents across i. */
static bool
keeps_slot(instr_t *i, reg_id_t reg, opnd_t slot)
{
    if (instr_is_label(i) || instr_is_cti(i) || instr_is_syscall(i) || instr_is_interrupt(i) ||
        rewrite_is_xstate_op(i) || instr_writes_to_reg(i, reg, DR_QUERY_INCLUDE_ALL))
        return false;
    switch (instr_get_opcode(i)) {
    case OP_vzeroupper:
    case OP_vzeroall:
    case OP_fxrstor32:
    case OP_fxrstor64: return false;
    }
    int at = opnd_get_disp(slot), width = opnd_size_in_bytes(opnd_get_size(slot)), off, size;
    for (int k = 0; k < instr_num_dsts(i); ++k) {
        if (tls_operand(instr_get_dst(i, k), &off, &size) && (size < 0 || (off < at + width && at < off + size)))
            return false;
    }
    return true;
}

/* Whether reg already holds the slot before i: an earlier move between them
 * and nothing since that changes either. */
static bool
holds_slot(instr_t *i, opnd_t reg, opnd_t slot)
{
    for (; i != NULL; i = i->prev) {
        if (is_simd_tls_move(i) &&
            ((opnd_same(instr_get_src(i, 0), reg) && opnd_same(instr_get_dst(i, 0), slot)) ||
             (opnd_same(instr_get_src(i, 0), slot) && opnd_same(instr_get_dst(i, 0), reg))))
            return true;
        if (!keeps_slot(i, opnd_get_reg(reg), slot))
            return false;
    }
    return false;
}

/* Whether i writes all of YMM reg without reading it: a VEX or EVEX write to
 * its XMM or YMM clears the bits above. */
static bool
overwrites_ymm(instr_t *i, reg_id_t reg)
{
    if (instr_num_dsts(i) != 1 || !opnd_is_reg(instr_get_dst(i, 0)) || instr_reg_in_src(i, reg))
        return false;
    reg_id_t dst = opnd_get_reg(instr_get_dst(i, 0));
    if (!(reg_is_strictly_xmm(dst) || reg_is_strictly_ymm(dst)) || reg_resize_to_opsz(dst, OPSZ_32) != reg)
        return false;
    /* Lowered EVEX forms are built without prefix flags; their opcodes have
     * no legacy encoding. */
    return instr_get_prefix_flag(i, PREFIX_VEX_2B | PREFIX_VEX_3B | PREFIX_EVEX) ||
        vex_lowerable(instr_get_opcode(i));
}

/* Adjacent expansions often restore a scratch register, save it back to the
 * same slot, then overwrite it. Pair them across code that keeps the borrow,
 * including application instructions between two expansions.
 */
static void
coalesce_simd_spills(dcontext_t *dcontext, instrlist_t *ilist)
{
    instr_t *next;
    for (instr_t *load = ilist->first; load != NULL; load = next) {
        next = load->next;
        if (!is_simd_tls_move(load) || !opnd_is_reg(instr_get_dst(load, 0)))
            continue;
        opnd_t dst = instr_get_dst(load, 0);
        opnd_t slot = instr_get_src(load, 0);
        reg_id_t reg = opnd_get_reg(dst);
        /* A VEX XMM load also clears the upper half, unlike a store. */
        if (reg_is_ymm(reg) && holds_slot(load->prev, dst, slot)) {
            instrlist_remove(ilist, load);
            instr_destroy(dcontext, load);
            continue;
        }
        /* A store back to the unchanged slot is redundant even if the next
         * expansion needs the restored value as a source.
         */
        instr_t *move = next;
        while (keeps_borrow(move, reg, slot))
            move = move->next;
        if (!is_simd_tls_move(move) || !opnd_same(instr_get_src(move, 0), dst) ||
            !opnd_same(instr_get_dst(move, 0), slot))
            continue;
        instr_t *after = move->next;
        instrlist_remove(ilist, move);
        instr_destroy(dcontext, move);
        next = load->next;
        /* Only drop the restore if a full overwrite precedes any aliased
         * access. A VEX XMM write clears the rest of the YMM. */
        reg_id_t xmm = reg_is_ymm(reg) ? YMM_TO_XMM(reg) : reg;
        for (move = after; keeps_borrow(move, DR_REG_NULL, slot); move = move->next) {
            if (!instr_uses_reg(move, reg))
                continue;
            if ((move->opcode == OP_vmovdqu && !instr_reg_in_src(move, reg) &&
                 (instr_writes_to_exact_reg(move, reg, DR_QUERY_DEFAULT) ||
                  instr_writes_to_exact_reg(move, xmm, DR_QUERY_DEFAULT))) ||
                overwrites_ymm(move, reg)) {
                instrlist_remove(ilist, load);
                instr_destroy(dcontext, load);
            }
            break;
        }
    }
}

/* Scalar and narrow handlers clear the virtual upper bytes of their
 * destination after every write, so a run of writes to one register stores
 * zero over zero. In straight-line code, track which ZMM slot bytes and
 * which YMMs hold zero, and drop a store of a zero register over zero bytes.
 */
static void
drop_zero_stores(dcontext_t *dc, instrlist_t *ilist)
{
    enum { BYTES = MCXT_NUM_SIMD_SLOTS * 64 };
    uint64 zero[BYTES / 64] = { 0 };
    uint zero_regs = 0;
    int base = os_tls_offset(TLS_ZMM_idx_SLOT(0));
    instr_t *next;
    for (instr_t *i = ilist->first; i != NULL; i = next) {
        next = i->next;
        if (!keeps_borrow(i, DR_REG_NULL, opnd_create_null())) {
            memset(zero, 0, sizeof(zero));
            zero_regs = 0;
            continue;
        }
        int off, size;
        if (i->opcode == OP_vmovdqu && instr_num_srcs(i) == 1 && opnd_is_reg(instr_get_src(i, 0)) &&
            tls_operand(instr_get_dst(i, 0), &off, &size) && size > 0 && off >= base && off + size <= base + BYTES) {
            reg_id_t reg = opnd_get_reg(instr_get_src(i, 0));
            bool known = (reg_is_strictly_xmm(reg) || reg_is_strictly_ymm(reg)) &&
                TEST(1U << TO_YMM_REG_INDEX(reg_resize_to_opsz(reg, OPSZ_32)), zero_regs);
            bool same = known;
            for (int b = off - base; b < off - base + size; ++b) {
                same = same && TEST(1ULL << (b % 64), zero[b / 64]);
                if (known)
                    zero[b / 64] |= 1ULL << (b % 64);
                else
                    zero[b / 64] &= ~(1ULL << (b % 64));
            }
            if (same) {
                instrlist_remove(ilist, i);
                instr_destroy(dc, i);
            }
            continue;
        }
        for (int k = 0; k < instr_num_dsts(i); ++k) {
            if (!tls_operand(instr_get_dst(i, k), &off, &size))
                continue;
            if (size < 0)
                memset(zero, 0, sizeof(zero));
            for (int b = MAX(off - base, 0); size > 0 && b < MIN(off - base + size, BYTES); ++b)
                zero[b / 64] &= ~(1ULL << (b % 64));
        }
        for (uint r = zero_regs; r != 0; r &= r - 1) {
            if (instr_writes_to_reg(i, DR_REG_YMM0 + __builtin_ctz(r), DR_QUERY_INCLUDE_ALL))
                zero_regs &= ~(1U << __builtin_ctz(r));
        }
        opnd_t z = instr_num_dsts(i) == 1 ? instr_get_dst(i, 0) : opnd_create_null();
        if (i->opcode == OP_vpxor && instr_num_srcs(i) == 2 && opnd_is_reg(z) &&
            (reg_is_strictly_xmm(opnd_get_reg(z)) || reg_is_strictly_ymm(opnd_get_reg(z))) &&
            opnd_same(instr_get_src(i, 0), z) && opnd_same(instr_get_src(i, 1), z))
            zero_regs |= 1U << TO_YMM_REG_INDEX(reg_resize_to_opsz(opnd_get_reg(z), OPSZ_32));
    }
}

static bool
is_expand(int op)
{
    return op == OP_vpexpandd || op == OP_vpexpandq || op == OP_vexpandps || op == OP_vexpandpd ||
        op == OP_vpexpandb || op == OP_vpexpandw;
}

/* What instr writes in place of DR's destination i. DR's decode table lists
 * VMOVNTDQA's register as its source, and puts ModRM.r/m in the destination
 * slot of an expand too, so the register an expand writes is its second
 * source. Every question of which register an instruction writes goes
 * through here. */
static opnd_t
written_opnd(instr_t *instr, int i)
{
    int op = instr_get_opcode(instr);
    return op == OP_vmovntdqa ? instr_get_src(instr, 0) :
        is_expand(op)         ? instr_get_src(instr, 1) : instr_get_dst(instr, i);
}

/* AVX2 gathers have two vector destinations (data and mask). */
static uint
vector_writes(instr_t *instr)
{
    int op = instr_get_opcode(instr);
    uint written = 0;
    if (op == OP_vzeroall || op == OP_vzeroupper)
        return 0xffff;
    for (int i = 0; i < instr_num_dsts(instr); ++i) {
        opnd_t dst = written_opnd(instr, i);
        if (!opnd_is_reg(dst))
            continue;
        reg_id_t reg = opnd_get_reg(dst);
        if (reg_is_strictly_xmm(reg) || reg_is_strictly_ymm(reg) || reg_is_strictly_zmm(reg))
            written |= 1U << TO_YMM_REG_INDEX(reg_resize_to_opsz(reg, OPSZ_32));
    }
    return written;
}

/* An EVEX write to an XMM or YMM register zeroes bits 511:VL, whatever its
 * opmask, so it leaves the marker a VEX write does. */
static uint
narrow_writes(instr_t *instr)
{
    uint written = 0;
    for (int i = 0; i < instr_num_dsts(instr); ++i) {
        opnd_t dst = written_opnd(instr, i);
        if (!opnd_is_reg(dst))
            continue;
        reg_id_t reg = opnd_get_reg(dst);
        if ((reg >= DR_REG_XMM0 && reg <= DR_REG_XMM15) || (reg >= DR_REG_YMM0 && reg <= DR_REG_YMM15))
            written |= 1U << TO_YMM_REG_INDEX(reg_resize_to_opsz(reg, OPSZ_32));
    }
    return written;
}

void
rewrite_zmm_upper_live(void)
{
    if (zmm_upper_live)
        return;
    zmm_upper_live = true;
    RSTATS_INC(rw_zmm_upper_live);
    if (DYNAMO_OPTION(enable_reset))
        schedule_reset(RESET_ALL);
}

void
rewrite_zmm_upper_reset(void)
{
    if (zmm_upper_live)
        zmm_upper_marks = true;
}

/* A vfork parent sleeps in the kernel until its child calls execve or exits,
 * so it cannot take the reset's suspend signal: no reset may start while one
 * is in its vfork, and none may be in its vfork while the marks are wanted.
 * Counts parents from rewrite_vfork_begin to rewrite_vfork_end, under
 * reset_pending_lock. */
static int vforks_in_flight;
/* Set once detach starts: from then on only a vfork child may vfork, and no
 * reset starts. */
static bool vforks_barred;

bool
rewrite_vfork_begin(dcontext_t *dc)
{
    d_r_mutex_lock(&reset_pending_lock);
    bool go = dc->rw_vfork_child ||
        (!vforks_barred &&
         (!zmm_upper_live || zmm_upper_marks || !DYNAMO_OPTION(enable_reset)));
    if (go) {
        vforks_in_flight++;
        dc->rw_in_vfork = true;
    }
    d_r_mutex_unlock(&reset_pending_lock);
    return go;
}

void
rewrite_vfork_end(dcontext_t *dc)
{
    if (!dc->rw_in_vfork)
        return;
    /* A reset may start once this vfork is done, and it frees the heap that
     * DR keeps for a child that called execve. */
    IF_LINUX(cleanup_after_vfork_execve(dc));
    d_r_mutex_lock(&reset_pending_lock);
    vforks_in_flight--;
    dc->rw_in_vfork = false;
    d_r_mutex_unlock(&reset_pending_lock);
}

bool
rewrite_reset_barred(void)
{
    ASSERT_OWN_MUTEX(true, &reset_pending_lock);
    return vforks_in_flight > 0 || vforks_barred;
}

void
rewrite_vfork_bar(void)
{
    while (true) {
        d_r_mutex_lock(&reset_pending_lock);
        vforks_barred = true;
        bool busy = vforks_in_flight > 0 || reset_in_progress;
        d_r_mutex_unlock(&reset_pending_lock);
        if (!busy)
            return;
        os_thread_yield();
    }
}

bool
rewrite_zmm_marks_pending(dcontext_t *dc)
{
    if (!zmm_upper_live || zmm_upper_marks || !DYNAMO_OPTION(enable_reset))
        return false;
    /* A vfork child runs on to execve or _exit, which its parent and so the
     * reset wait for, so holding it could never end. It starts with zero upper
     * halves, since no vfork starts while they are live without the marks;
     * if it writes one itself, it runs without the marks until it exits. */
    if (dc->rw_vfork_child)
        return false;
    /* Every thread waits for the reset, even one that is exiting, so stop
     * loudly instead of hanging when resets keep failing. A vfork child may
     * run for long, and resets wait for a detach; the clock starts once
     * neither is running. */
    static uint64 pending_since;
    static volatile int gave_up;
    uint64 now = query_time_millis();
    if (pending_since == 0 || vforks_in_flight > 0 || vforks_barred)
        pending_since = now;
    else if (now - pending_since > 30000 && atomic_compare_exchange_int(&gave_up, 0, 1)) {
        print_file(STD_ERRF, "dravx: cannot turn on VEX upper-zero marks: cache resets failed for 30 s\n");
        dr_abort_with_code(1);
    }
    /* d_r_dispatch clears a pending reset before it tries it. */
    schedule_reset(RESET_ALL);
    return true;
}

/* Whether every ZMM0-15 upper half in dc's TLS copy is zero or marked zero.
 * Blocks without the marks keep that true until a ZMM0-15 write or a state load,
 * since they resolve a mark before any ZMM read. */
static bool
zmm_state_clean(dcontext_t *dc)
{
    spill_state_t *s = &dc->local_state->spill_space;
    for (int r = 0; r < 16; ++r) {
        if (s->vex_zero[r] != 0)
            continue;
        for (int q = 4; q < 8; ++q) {
            if (s->zmm_regs[r].u64[q] != 0)
                return false;
        }
    }
    return true;
}

/* A ZMM0-15 write, sigreturn or XRSTOR changed the upper halves at run time. */
void
rewrite_check_zmm_upper(dcontext_t *dc)
{
    if (zmm_upper_marks || !DYNAMO_OPTION(enable_reset) || dc->rw_dirty || zmm_state_clean(dc))
        return;
    dc->rw_dirty = true;
    dc->rw_dirty_run = 0;
    RSTATS_INC(rw_dirty_episodes);
}

/* A dirty thread's blocks, by tag. A deleted block leaves its tag behind with
 * no fragment; a full table is emptied. */
#define DIRTY_TAB_BITS 10
#define DIRTY_TAB_MAX 768
typedef struct {
    app_pc tag;
    fragment_t *f;
} dirty_entry_t;
typedef struct {
    uint count;
    dirty_entry_t e[1 << DIRTY_TAB_BITS];
} dirty_tab_t;

static dirty_entry_t *
dirty_slot(dirty_tab_t *t, app_pc tag)
{
    uint h = (uint)(((ptr_uint_t)tag * 0x9e3779b97f4a7c15ULL) >> (64 - DIRTY_TAB_BITS));
    while (t->e[h].tag != NULL && t->e[h].tag != tag)
        h = (h + 1) & ((1 << DIRTY_TAB_BITS) - 1);
    return &t->e[h];
}

bool
rewrite_is_dirty_fragment(dcontext_t *dc, fragment_t *f)
{
    if (!TEST(FRAG_TEMP_PRIVATE, f->flags) || dc == GLOBAL_DCONTEXT || dc->rw_dirty_tab == NULL)
        return false;
    return dirty_slot((dirty_tab_t *)dc->rw_dirty_tab, f->tag)->f == f;
}

void
rewrite_dirty_forget(dcontext_t *dc, fragment_t *f)
{
    if (rewrite_is_dirty_fragment(dc, f))
        dirty_slot((dirty_tab_t *)dc->rw_dirty_tab, f->tag)->f = NULL;
}

void
rewrite_dirty_free(dcontext_t *dc, bool exiting)
{
    dirty_tab_t *t = (dirty_tab_t *)dc->rw_dirty_tab;
    if (t == NULL)
        return;
    for (uint i = 0; i < 1U << DIRTY_TAB_BITS; ++i) {
        fragment_t *f = t->e[i].f;
        if (f == NULL)
            continue;
        if (f == dc->last_fragment)
            last_exit_deleted(dc);
        /* A flushed block waits for check_flush_queue, as a trace copy does;
         * the flush already unlinked it, so its slot can go now. Any other
         * block keeps its slot until fragment_delete has unlinked it. */
        if (!TEST(FRAG_WAS_DELETED, f->flags))
            fragment_delete(dc, f, FRAGDEL_NO_MONITOR | FRAGDEL_NO_HTABLE);
        t->e[i].f = NULL;
    }
    if (exiting) {
        heap_free(dc, t, sizeof(*t) HEAPACCT(ACCT_OTHER));
        dc->rw_dirty_tab = NULL;
    } else
        memset(t, 0, sizeof(*t));
}

/* Dirty-mode dispatch trips in all threads, and when DR started. */
static volatile int dirty_runs;
static uint64 dirty_t0;

/* Turn the marks on for good: some thread stays dirty too long, or dirty
 * dispatch takes too much of the run. */
static void
dirty_fallback(void)
{
    if (!zmm_upper_live)
        RSTATS_INC(rw_dirty_fallbacks);
    rewrite_zmm_upper_live();
}

fragment_t *
rewrite_dirty_fragment(dcontext_t *dc)
{
    if (zmm_upper_marks || zmm_state_clean(dc)) {
        XSTATS_TRACK_MAX(rw_dirty_longest, dc->rw_dirty_run);
        dc->rw_dirty = false;
        return NULL;
    }
    /* Only shared, unmarked blocks can extend a trace. */
    if (is_building_trace(dc))
        trace_abort(dc);
    RSTATS_INC(rw_dirty_runs);
    /* Each trip costs at most about 0.3 us, so one episode stops after about
     * 20 ms by default, and all trips may take rw_dirty_pct of the run. */
    if (++dc->rw_dirty_run == DYNAMO_OPTION(rw_dirty_blocks))
        dirty_fallback();
    int n = atomic_add_exchange_int(&dirty_runs, 1);
    if ((n & 0xffff) == 0 &&
        (uint64)n * 3 > (query_time_millis() - dirty_t0) * 100 * DYNAMO_OPTION(rw_dirty_pct))
        dirty_fallback();
    dirty_tab_t *t = (dirty_tab_t *)dc->rw_dirty_tab;
    if (t == NULL) {
        t = (dirty_tab_t *)heap_alloc(dc, sizeof(*t) HEAPACCT(ACCT_OTHER));
        memset(t, 0, sizeof(*t));
        dc->rw_dirty_tab = t;
    }
    app_pc tag = dc->next_tag;
    dirty_entry_t *e = dirty_slot(t, tag);
    if (e->tag == NULL) {
        if (t->count == DIRTY_TAB_MAX) {
            dirty_fallback();
            rewrite_dirty_free(dc, false);
            e = dirty_slot(t, tag);
        }
        e->tag = tag;
        t->count++;
    }
    if (e->f == NULL) {
        /* Never linked and never in a fragment table, so no thread reaches it
         * but through here, and with its translations stored a fault never
         * rebuilds it without the marks. */
        SELF_PROTECT_LOCAL(dc, WRITABLE);
        fragment_t *f = build_zmm_marked_bb_fragment(dc, tag);
        SELF_PROTECT_LOCAL(dc, READONLY);
        if (f == NULL)
            return NULL;
        e = dirty_slot(t, tag);
        e->f = f;
        RSTATS_INC(rw_dirty_builds);
    }
    return e->f;
}

/* Whether instr can leave a nonzero upper half in ZMM0-15. */
static bool
writes_zmm_upper(instr_t *instr)
{
    if (!instr->is_avx512_instr)
        return false;
    for (int i = 0; i < instr_num_dsts(instr); ++i) {
        opnd_t dst = written_opnd(instr, i);
        if (opnd_is_reg(dst) && opnd_get_reg(dst) >= DR_REG_ZMM0 && opnd_get_reg(dst) <= DR_REG_ZMM15)
            return true;
    }
    return false;
}

/* The write ran: the block's special exit has d_r_dispatch check what it
 * left. */
static void
zmm_exit_helper(void)
{
    get_thread_private_dcontext()->upcontext.upcontext.exit_reason = EXIT_REASON_ZMM_UPPER;
}

bool
rewrite_zmm_exit(dcontext_t *dc, instrlist_t *ilist, instr_t *instr)
{
    if (marks_on(ilist) || !writes_zmm_upper(instr))
        return false;
    dr_insert_clean_call_ex(dc, ilist, instr_get_next(instr), (void *)zmm_exit_helper, 0, 0);
    return true;
}

/* DR loads a far rip-relative address into a register spilled to
 * TLS_REG0_SLOT and restores it after the instruction, marking all of it as
 * the instruction's mangling. Code placed around the instruction goes
 * outside that region, which must stay whole for fault translation and
 * owns the slot. These return the region's first and last instructions.
 */
static instr_t *
mangle_region_first(instr_t *instr)
{
    while (instr_is_our_mangling(instr) && instr->prev != NULL && instr_is_our_mangling(instr->prev) &&
           !instr_is_our_mangling_epilogue(instr->prev) &&
           instr_get_translation(instr->prev) == instr_get_translation(instr))
        instr = instr->prev;
    return instr;
}

static instr_t *
mangle_region_last(instr_t *instr)
{
    while (instr_is_our_mangling(instr) && instr->next != NULL && instr_is_our_mangling(instr->next) &&
           (instr_is_our_mangling_epilogue(instr->next) ||
            (!instr_is_our_mangling_epilogue(instr) &&
             instr_get_translation(instr->next) == instr_get_translation(instr))))
        instr = instr->next;
    return instr;
}

/* Set the marker after the app operation so a faulting load never clears
 * its destination. VZEROUPPER and VZEROALL can mark all 16 with two stores. */
static void
mark_vex_upper_zero(dcontext_t *dc, instrlist_t *ilist, instr_t *instr, uint writes, uint known_zero)
{
    if (!marks_on(ilist))
        return;
    instr = mangle_region_last(instr);
    if (writes == 0xffff) {
        for (int i = 0; i < 16; i += 8) {
            opnd_t slot = OPND_TLS_FIELD_SZ(TLS_VEX_ZERO_SLOT(i), OPSZ_8);
            instrlist_meta_postinsert(ilist, instr, INSTR_CREATE_mov_st(dc, slot, OPND_CREATE_INT32(-1)));
        }
    } else {
        for (uint regs = writes & ~known_zero; regs; regs &= regs - 1) {
            opnd_t slot = OPND_TLS_FIELD_SZ(TLS_VEX_ZERO_SLOT(__builtin_ctz(regs)), OPSZ_1);
            instrlist_meta_postinsert(ilist, instr, INSTR_CREATE_mov_st(dc, slot, OPND_CREATE_INT8(-1)));
        }
    }
}

/* Include merge destinations and VSIB indices, not just register sources. */
static uint
zmm_operands(instr_t *instr)
{
    uint mask = 0;
    int srcs = instr_num_srcs(instr);
    for (int i = 0; i < srcs + instr_num_dsts(instr); ++i) {
        opnd_t op = i < srcs ? instr_get_src(instr, i) : instr_get_dst(instr, i - srcs);
        reg_id_t reg = opnd_is_reg(op) ? opnd_get_reg(op) :
            opnd_is_base_disp(op) ? opnd_get_index(op) : DR_REG_NULL;
        if (reg >= DR_REG_ZMM0 && reg <= DR_REG_ZMM15)
            mask |= 1U << TO_ZMM_REG_INDEX(reg);
    }
    return mask;
}

/* An unmasked or zero-masked full load never consumes the old destination.
 * Retire its marker only after the load succeeds, in case either half faults. */
static bool
overwrites_zmm(instr_t *instr)
{
    int op = instr_get_opcode(instr);
    return op >= AVX512_FIRST_OP && op <= AVX512_LAST_OP &&
        rewrite_funcs[TO_AVX512_RWFUNC_INDEX(op)] == rw_func_masked_move &&
        instr_num_srcs(instr) == 2 && opnd_is_memory_reference(instr_get_src(instr, 1)) &&
        (opnd_get_reg(instr_get_src(instr, 0)) == DR_REG_K0 || is_avx512_zero_mask(instr));
}

/* Resolve a run of ZMM reads together. Hoisting a resolution only changes
 * the representation of the register, not its value. */
static uint
resolve_vex_upper(dcontext_t *dc, instrlist_t *ilist, instr_t *instr, uint regs, uint resolved)
{
    if (overwrites_zmm(instr)) {
        ASSERT((regs & (regs - 1)) == 0);
        opnd_t slot = OPND_TLS_FIELD_SZ(TLS_VEX_ZERO_SLOT(__builtin_ctz(regs)), OPSZ_1);
        instrlist_meta_postinsert(ilist, mangle_region_last(instr), INSTR_CREATE_mov_st(dc, slot, OPND_CREATE_INT8(0)));
        return regs;
    }
    for (instr_t *i = instr->next; i && i->is_avx512_instr && !overwrites_zmm(i); i = i->next)
        regs |= zmm_operands(i) & ~resolved;
    instr_t *at = mangle_region_first(instr);
    /* For a loop working entirely in ZMMs, skip materialization on later
     * iterations. A test of one bit in each selected byte is sufficient. */
    instr_t *done = NULL;
    uint rest = regs & (regs - 1);
    if (rest & (rest - 1)) {
        instr_t *clear = INSTR_CREATE_label(dc);
        done = INSTR_CREATE_label(dc);
        instrlist_meta_preinsert(ilist, at, SAVE_TO_TLS(dc, DR_REG_RAX, TLS_REG0_SLOT));
        dr_save_arith_flags_to_xax(dc, ilist, at);
        for (uint bits = regs, off = 0; bits; bits >>= 4, off += 4) {
            if (!(bits & 15))
                continue;
            int mask = 0;
            for (int j = 0; j < 4; ++j) {
                if (bits & (1U << j))
                    mask |= 1 << (8 * j);
            }
            opnd_t slot = OPND_TLS_FIELD_SZ(TLS_VEX_ZERO_SLOT(off), OPSZ_4);
            instrlist_meta_preinsert(ilist, at, INSTR_CREATE_test(dc, slot, OPND_CREATE_INT32(mask)));
            instrlist_meta_preinsert(ilist, at, bits > 15 ? INSTR_CREATE_jcc(dc, OP_jnz, opnd_create_instr(clear))
                                                              : INSTR_CREATE_jcc(dc, OP_jz, opnd_create_instr(done)));
        }
        instrlist_meta_preinsert(ilist, at, clear);
    }
    opnd_t tmp = opnd_create_reg(DR_REG_YMM15);
    instrlist_meta_preinsert(ilist, at, SAVE_SIMD_TO_SIZED_TLS(dc, DR_REG_YMM15, TLS_ZMM_idx_SLOT(15), OPSZ_32));
    for (uint bits = regs; bits; bits &= bits - 1) {
        uint i = __builtin_ctz(bits);
        opnd_t pending = OPND_TLS_FIELD_SZ(TLS_VEX_ZERO_SLOT(i), OPSZ_1);
        opnd_t upper = OPND_TLS_FIELD_SZ(TLS_ZMM_idx_SLOT(i) + SIZE_OF_YMM, OPSZ_32);
        instrlist_meta_preinsert(ilist, at, INSTR_CREATE_vpbroadcastb(dc, tmp, pending));
        instrlist_meta_preinsert(ilist, at, INSTR_CREATE_vpandn(dc, tmp, tmp, upper));
        instrlist_meta_preinsert(ilist, at, INSTR_CREATE_vmovdqu(dc, upper, tmp));
        instrlist_meta_preinsert(ilist, at, INSTR_CREATE_mov_st(dc, pending, OPND_CREATE_INT8(0)));
    }
    instrlist_meta_preinsert(ilist, at, RESTORE_SIMD_FROM_SIZED_TLS(dc, DR_REG_YMM15, TLS_ZMM_idx_SLOT(15), OPSZ_32));
    if (done != NULL) {
        instrlist_meta_preinsert(ilist, at, done);
        dr_restore_arith_flags_from_xax(dc, ilist, at);
        instrlist_meta_preinsert(ilist, at, RESTORE_FROM_TLS(dc, DR_REG_RAX, TLS_REG0_SLOT));
    }
    return regs;
}

/* A narrow EVEX operation can lower to one VEX instruction plus a scratch
 * register used solely to zero the virtual upper half. Scalar handlers save
 * it after the operation; vector handlers save it before. A simple store
 * may not use it at all. Match only a complete expansion, leaving the actual
 * operation (including any fault or alignment check) in place. */
static instr_t *
fold_narrow_spill(dcontext_t *dc, instrlist_t *ilist, instr_t *first, instr_t *end)
{
    instr_t *second = first->next;
    if (second == end)
        return NULL;
    instr_t *save = instr_is_meta(first) ? first : second;
    instr_t *op = save == first ? second : first;
    if (!is_simd_tls_move(save) || !opnd_is_reg(instr_get_src(save, 0)) || instr_is_meta(op))
        return NULL;
    opnd_t temp = instr_get_src(save, 0);
    reg_id_t reg = opnd_get_reg(temp);
    if (instr_num_dsts(op) != 1 || !reg_is_strictly_ymm(reg) || instr_uses_reg(op, reg))
        return NULL;
    opnd_t slot = OPND_TLS_FIELD_SZ(TLS_ZMM_idx_SLOT(TO_YMM_REG_INDEX(reg)), OPSZ_32);
    if (!opnd_same(instr_get_dst(save, 0), slot))
        return NULL;
    instr_t *load = second->next;
    if (opnd_is_reg(instr_get_dst(op, 0))) {
        reg_id_t dst = opnd_get_reg(instr_get_dst(op, 0));
        if (!((dst >= DR_REG_XMM0 && dst <= DR_REG_XMM15) || (dst >= DR_REG_YMM0 && dst <= DR_REG_YMM15)))
            return NULL;
        uint index = TO_YMM_REG_INDEX(reg_resize_to_opsz(dst, OPSZ_32));
        /* An immediate ZMM consumer would just materialize the marker again. */
        if (end != NULL && end->is_avx512_instr && (zmm_operands(end) & (1U << index)))
            return NULL;
        instr_t *zero = second->next;
        opnd_t xmm = opnd_create_reg(YMM_TO_XMM(reg));
        if (zero == end || zero->opcode != OP_vpxor ||
            !opnd_same(instr_get_dst(zero, 0), xmm) || !opnd_same(instr_get_src(zero, 0), xmm) ||
            !opnd_same(instr_get_src(zero, 1), xmm))
            return NULL;
        instr_t *store = zero->next;
        opnd_t upper = OPND_TLS_FIELD_SZ(TLS_ZMM_idx_SLOT(index) + SIZE_OF_YMM, OPSZ_32);
        if (store == end || store->opcode != OP_vmovdqu || !opnd_same(instr_get_src(store, 0), temp) ||
            !opnd_same(instr_get_dst(store, 0), upper))
            return NULL;
        load = store->next;
    } else if (op->opcode != OP_vmovdqu && op->opcode != OP_vmovdqa)
        return NULL;
    if (load == end || load->next != end || !is_simd_tls_move(load) ||
        !opnd_same(instr_get_src(load, 0), slot) || !opnd_same(instr_get_dst(load, 0), temp))
        return NULL;
    instrlist_remove(ilist, save);
    instr_destroy(dc, save);
    while (op->next != end) {
        instr_t *i = op->next;
        instrlist_remove(ilist, i);
        instr_destroy(dc, i);
    }
    return op;
}

/* The first successful vector load must mark its upper half before a store
 * can fault. Inline three more trips, each reached only by a taken backedge.
 * No external entry can reach an unmarked load, even on a signal restart or
 * relink. */
static void
unroll_marked_copy(dcontext_t *dc, instrlist_t *ilist)
{
    instr_t *load = ilist->first;
    if (load == NULL || (load->opcode != OP_vmovdqu && load->opcode != OP_vmovdqa) ||
        !instr_is_app(load) || !opnd_is_memory_reference(instr_get_src(load, 0)))
        return;
    instr_t *mark = load->next;
    if (mark == NULL || mark->opcode != OP_mov_st || !instr_is_meta(mark) ||
        !opnd_is_immed_int(instr_get_src(mark, 0)) || opnd_get_immed_int(instr_get_src(mark, 0)) != -1)
        return;
    reg_id_t reg = opnd_get_reg(instr_get_dst(load, 0));
    uint index = TO_YMM_REG_INDEX(reg_resize_to_opsz(reg, OPSZ_32));
    if (index >= 16 || !opnd_same(instr_get_dst(mark, 0), OPND_TLS_FIELD_SZ(TLS_VEX_ZERO_SLOT(index), OPSZ_1)))
        return;
    instr_t *store = mark->next;
    if (store == NULL || (store->opcode != OP_vmovdqu && store->opcode != OP_vmovdqa) ||
        !instr_is_app(store) || !opnd_is_memory_reference(instr_get_dst(store, 0)) ||
        !opnd_same(instr_get_src(store, 0), instr_get_dst(load, 0)))
        return;
    instr_t *branch = ilist->last->prev;
    app_pc start = load->translation != NULL ? load->translation : instr_get_raw_bits(load);
    if (branch->opcode < OP_jo || branch->opcode > OP_jnle || !instr_is_exit_cti(branch) ||
        opnd_get_pc(instr_get_target(branch)) != start)
        return;
    /* No side edges, ZMM accesses or marker resolutions between trips. */
    int count = 0;
    for (instr_t *i = store->next; i != branch; i = i->next) {
        if (i == NULL || ++count > 4 || !instr_is_app(i) ||
            (i->opcode != OP_add && i->opcode != OP_sub && i->opcode != OP_cmp &&
             i->opcode != OP_inc && i->opcode != OP_dec && i->opcode != OP_lea) ||
            instr_reads_memory(i) || instr_writes_memory(i))
            return;
    }
    /* Each trip rejoins the original exit with flags intact, keeping both
     * exits visible to the trace builder and linker. */
    instr_t *last = branch->prev;
    for (int trip = 1; trip < 4; ++trip) {
        instr_t *exit = INSTR_CREATE_jcc(dc, branch->opcode, opnd_create_instr(branch));
        instr_invert_cbr(exit);
        instr_set_translation(exit, branch->translation);
        instrlist_meta_preinsert(ilist, branch, exit);
        for (instr_t *i = load;; i = i->next) {
            if (i != mark)
                instrlist_preinsert(ilist, branch, instr_clone(dc, i));
            if (i == last)
                break;
        }
    }
}

/** @brief binary rewriting driver, single bb (which contain avx512 instrs) as granularity */
void
exec_rewrite_avx512_bb(dcontext_t *dcontext, instrlist_t *ilist)
{
    instr_t *instr, *next_instr, *prev_avx512_instr;
    /* At block entry only the per-thread bytes know the state. Within a
     * block omit repeated marks or resolutions until the opposite access. */
    uint known_zero = 0, resolved = 0;
    instr_t *first_avx512_instr_prev = NULL;
    instr_t *last_avx512_instr_next = NULL;

#ifdef DEBUG
    REWRITE_DEBUG(STD_OUTF, "==== INSTRs before rewrite ====");
    for (instr = instrlist_first(ilist); instr != instrlist_last(ilist); instr = instr_get_next(instr)) {
        instr_disassemble(dcontext, instr, STD_OUTF);
        NEWLINE(STD_OUTF);
    }
    REWRITE_DEBUG(STD_OUTF, "==== INSTRs before rewrite END ====\n\n");
#endif

    for (instr = ilist->first; instr != NULL; instr = next_instr) {
        next_instr = instr->next;
        if (instr->is_avx512_instr) {
            uint regs = zmm_operands(instr);
            if (regs & ~resolved)
                regs = resolve_vex_upper(dcontext, ilist, instr, regs & ~resolved, resolved);
            resolved |= regs;
            known_zero &= ~regs;
            app_pc pc = instr->translation != NULL ? instr->translation : instr_get_raw_bits(instr);
            // get instr before the being rewrited avx512 instr, which serves as the insrt point
            // since the `instr` it self will be removed during the instr rewrite functions call
            prev_avx512_instr = instr->prev;
            if (first_avx512_instr_prev == NULL)
                first_avx512_instr_prev = prev_avx512_instr;
            // every iter will change this, but this will make sure that the last of last is what we need
            last_avx512_instr_next = instr->next;
            uint narrow = narrow_writes(instr);
            instr_t *avx512instrs_rewritten = exec_rewrite_avx512_instr(dcontext, ilist, instr, pc);
            instrlist_postinsert(ilist, prev_avx512_instr, avx512instrs_rewritten);
            instr = fold_narrow_spill(dcontext, ilist, avx512instrs_rewritten, last_avx512_instr_next);
            if (instr == NULL) {
                /* The marker follows the whole expansion, as it follows a VEX write. */
                instr_t *tail = last_avx512_instr_next != NULL ? last_avx512_instr_next->prev : ilist->last;
                if (narrow & ~known_zero)
                    mark_vex_upper_zero(dcontext, ilist, tail, narrow, known_zero);
                known_zero |= narrow;
                resolved &= ~narrow;
                continue;
            }
        } else if (instr_is_app(instr) && rewrite_is_xstate_op(instr)) {
            /* Its helper reads and writes the TLS copy and the markers. A
             * trace rewritten as one list continues past it. */
            known_zero = resolved = 0;
            continue;
        } else if (!instr_is_app(instr) || !instr_get_prefix_flag(instr, PREFIX_VEX_2B | PREFIX_VEX_3B))
            continue;
        uint writes = vector_writes(instr);
        if (writes & ~known_zero)
            mark_vex_upper_zero(dcontext, ilist, instr, writes, known_zero);
        known_zero |= writes;
        resolved &= ~writes;
    }

    coalesce_simd_spills(dcontext, ilist);
    unroll_marked_copy(dcontext, ilist);
    drop_zero_stores(dcontext, ilist);
    if (ilist->need_spill_simd) {

#define COARSE_SPILL

#ifdef COARSE_SPILL
        // spill all non-avx512 regs to tls
        // before this bb's first avx512 instr, and after this bb's last avx512 instr
        // ------------------------------
        // ilist before first avx512 instr
        // <cmsave ymm0-ymm15 to tls>
        // ------------------------------
        // ilist first avx512 instr
        // ------------------------------
        // ilist last avx512 instr
        // <restore ymm0-ymm15 from tls>
        // ------------------------------
        // ilist remaining instrs
        // ------------------------------
        save_simd_to_tls(dcontext, ilist, first_avx512_instr_prev->next);
        restore_simd_from_tls(dcontext, ilist, last_avx512_instr_next);
#elif FINE_SPILL
#endif /* COARSE_SPILL || FINE_SPILL */
    }
}

instr_t *
rewrite_avx512_instr(dcontext_t *dcontext, instrlist_t *ilist, instr_t *instr, app_pc instr_start)
{
    return exec_rewrite_avx512_instr(dcontext, ilist, instr, instr_start);
}

/* Each low YMM's own TLS slot is available as scratch; the upper half of
 * its logical ZMM is live. Save the whole YMM even for VEX.128 operations. */
static void
mask_spill_vectors(dcontext_t *dc, instrlist_t *seq, instr_t *instr, opnd_t *regs, int count, bool xmm)
{
    int n = 0;
    for (reg_id_t reg = DR_REG_YMM15; n < count; --reg) {
        if (instr_uses_reg(instr, reg))
            continue;
        instrlist_append(seq, SAVE_SIMD_TO_SIZED_TLS(dc, reg, TLS_ZMM_idx_SLOT(TO_YMM_REG_INDEX(reg)), OPSZ_32));
        regs[n++] = opnd_create_reg(xmm ? YMM_TO_XMM(reg) : reg);
    }
}

static void
mask_restore_vectors(dcontext_t *dc, instrlist_t *seq, opnd_t *regs, int count)
{
    for (int i = 0; i < count; ++i) {
        reg_id_t reg = reg_resize_to_opsz(opnd_get_reg(regs[i]), OPSZ_32);
        instrlist_append(seq, RESTORE_SIMD_FROM_SIZED_TLS(dc, reg, TLS_ZMM_idx_SLOT(TO_YMM_REG_INDEX(reg)), OPSZ_32));
    }
}

static opnd_t
mask_slot(opnd_t k, opnd_size_t size)
{
    return OPND_TLS_FIELD_SZ(TLS_K_idx_SLOT(TO_K_REG_INDEX(opnd_get_reg(k))), size);
}

/* ======================================== *
 * rewrite functions implementations
 * ======================================== */

instr_t *
rw_func_empty(dcontext_t *dcontext, instrlist_t *ilist, instr_t *instr, app_pc instr_start)
{
    rewrite_failure(dcontext, "unimplemented", instr, instr_start);
    return NULL_INSTR;
}

/**
 * @brief invalid instr that should not be rewrite, in the rewrite funcs array,
 *        we include extra 4 instr(xsavec32, xsavec64, adox, adcx) to calculate
 *        index in rw_funcs based on the index in enum easier.
 */
instr_t *
rw_func_invalid(dcontext_t *dcontext, instrlist_t *ilist, instr_t *instr, app_pc instr_start)
{
    return rw_func_empty(dcontext, ilist, instr, instr_start);
}

/* VEX writes clear the high half of a YMM even for a scalar operation.
 * Borrow full registers, never the application's stack or red zone. The low
 * TLS slot for YMM0 is free: our spill pool only contains YMM10..15.
 */
typedef struct {
    instrlist_t seq;
    reg_id_t saved[6];
    int count;
} scalar_seq_t;

static opnd_t
scalar_tmp(dcontext_t *dc, scalar_seq_t *s, instr_t *instr)
{
    reg_id_t r = s->count == 0 ? XMM_SPILL_SLOT0 : s->saved[s->count - 1] + 1;
    while (r <= XMM_SPILL_SLOTMAX && instr_uses_reg(instr, r))
        ++r;
    ASSERT(r <= XMM_SPILL_SLOTMAX);
    s->saved[s->count++] = r;
    instrlist_append(&s->seq, SAVE_SIMD_TO_SIZED_TLS(dc, XMM_TO_YMM(r),
                     TLS_ZMM_idx_SLOT(TO_XMM_REG_INDEX(r)), OPSZ_32));
    return opnd_create_reg(r);
}

static opnd_t
scalar_src(dcontext_t *dc, scalar_seq_t *s, instr_t *instr, opnd_t src)
{
    if (!opnd_is_reg(src) || !IS_HIGH_XMM_REG(opnd_get_reg(src)))
        return src;
    opnd_t tmp = scalar_tmp(dc, s, instr);
    instrlist_append(&s->seq, RESTORE_SIMD_FROM_SIZED_TLS(dc, opnd_get_reg(tmp),
                     TLS_ZMM_idx_SLOT(TO_XMM_REG_INDEX(opnd_get_reg(src))), OPSZ_16));
    return tmp;
}

static instr_t *
restore_spills(dcontext_t *dc, scalar_seq_t *s, instrlist_t *ilist, instr_t *instr)
{
    for (int i = 0; i < s->count; ++i) {
        reg_id_t r = s->saved[i];
        instrlist_append(&s->seq, RESTORE_SIMD_FROM_SIZED_TLS(dc, XMM_TO_YMM(r),
                         TLS_ZMM_idx_SLOT(TO_XMM_REG_INDEX(r)), OPSZ_32));
    }
    instrlist_remove(ilist, instr);
    instr_destroy(dc, instr);
    return instrlist_first(&s->seq);
}

static instr_t *
scalar_finish(dcontext_t *dc, scalar_seq_t *s, instrlist_t *ilist, instr_t *instr, opnd_t result)
{
    opnd_t dest = instr_get_dst(instr, 0);
    if (opnd_is_reg(dest) && IS_XMM_REG(opnd_get_reg(dest))) {
        ushort slot = TLS_ZMM_idx_SLOT(TO_XMM_REG_INDEX(opnd_get_reg(dest)));
        if (IS_HIGH_XMM_REG(opnd_get_reg(dest)))
            instrlist_append(&s->seq, SAVE_SIMD_TO_SIZED_TLS(dc, XMM_TO_YMM(opnd_get_reg(result)), slot, OPSZ_32));
        opnd_t zero = s->count ? opnd_create_reg(s->saved[0]) : scalar_tmp(dc, s, instr);
        instrlist_append(&s->seq, INSTR_CREATE_vpxor(dc, zero, zero, zero));
        instrlist_append(&s->seq, SAVE_SIMD_TO_SIZED_TLS(dc, XMM_TO_YMM(opnd_get_reg(zero)),
                         slot + SIZE_OF_YMM, OPSZ_32));
    }
    return restore_spills(dc, s, ilist, instr);
}

/* Embedded rounding overrides RC and masks exceptions, but retains the
 * application's FTZ and DAZ settings. Restore its sticky flags afterwards. */
static void
fp_sae(dcontext_t *dc, instrlist_t *seq, instr_t *instr, opnd_t tmp, bool restore)
{
    opnd_t original = OPND_TLS_FIELD_SZ(TLS_ZMM_idx_SLOT(0) + 8, OPSZ_4);
    if (restore) {
        instrlist_append(seq, INSTR_CREATE_vldmxcsr(dc, original));
        return;
    }
    uint rc = (instr_get_prefix_flag(instr, PREFIX_EVEX_LL) ? 2 : 0) |
              (instr_get_prefix_flag(instr, PREFIX_VEX_L) ? 1 : 0);
    opnd_t control = OPND_TLS_FIELD_SZ(TLS_ZMM_idx_SLOT(0) + 16, OPSZ_4);
    opnd_t field = OPND_TLS_FIELD_SZ(TLS_ZMM_idx_SLOT(0) + 16, OPSZ_16);
    instrlist_append(seq, INSTR_CREATE_vstmxcsr(dc, original));
    instrlist_append(seq, INSTR_CREATE_vmovd(dc, tmp, original));
    /* VCVTPS2PH selects rounding via imm8, including the caller's RC. */
    bool keep_rc = instr_get_opcode(instr) == OP_vcvtps2ph;
    instrlist_append(seq, INSTR_CREATE_mov_st(dc, control, OPND_CREATE_INT32(keep_rc ? 0xe040 : 0x8040)));
    instrlist_append(seq, INSTR_CREATE_vpand(dc, tmp, tmp, field));
    instrlist_append(seq, INSTR_CREATE_mov_st(dc, control, OPND_CREATE_INT32(0x1f80 | (keep_rc ? 0 : rc << 13))));
    instrlist_append(seq, INSTR_CREATE_vpor(dc, tmp, tmp, field));
    instrlist_append(seq, INSTR_CREATE_vmovd(dc, control, tmp));
    instrlist_append(seq, INSTR_CREATE_vldmxcsr(dc, control));
}

static opnd_t
scalar_sae(dcontext_t *dc, scalar_seq_t *s, instr_t *instr, bool restore)
{
    if (!instr_get_prefix_flag(instr, PREFIX_EVEX_b))
        return opnd_create_null();
    opnd_t tmp = restore ? opnd_create_null() : scalar_tmp(dc, s, instr);
    fp_sae(dc, &s->seq, instr, tmp, restore);
    return tmp;
}

/* Only k[0] is live. VMASKMOV and VBLENDV use the lane sign bits. */
static void
scalar_mask(dcontext_t *dc, instrlist_t *seq, opnd_t mask, reg_id_t k, bool single)
{
    instrlist_append(seq, INSTR_CREATE_vmovd(dc, mask, OPND_TLS_FIELD_SZ(TLS_K_idx_SLOT(TO_K_REG_INDEX(k)), OPSZ_4)));
    instrlist_append(seq, instr_create_1dst_2src(dc, single ? OP_vpslld : OP_vpsllq, mask,
                                                OPND_CREATE_INT8(single ? 31 : 63), mask));
}

instr_t *
rw_func_scalar_fp(dcontext_t *dc, instrlist_t *ilist, instr_t *instr, app_pc instr_start)
{
    scalar_seq_t s = { 0 };
    instrlist_init(&s.seq);
    int op = instr_get_opcode(instr);
    reg_id_t k = opnd_get_reg(instr_get_src(instr, 0));
    opnd_t merge = scalar_src(dc, &s, instr, instr_get_src(instr, 1));
    opnd_t src = scalar_src(dc, &s, instr, instr_get_src(instr, 2));
    opnd_t dst = instr_get_dst(instr, 0);
    bool high = IS_HIGH_XMM_REG(opnd_get_reg(dst));
    opnd_t scratch = scalar_sae(dc, &s, instr, false);
    if (k == DR_REG_K0) {
        if (high)
            dst = opnd_is_null(scratch) ? scalar_tmp(dc, &s, instr) : scratch;
        instrlist_append(&s.seq, instr_create_1dst_2src(dc, op, dst, merge, src));
        scalar_sae(dc, &s, instr, true);
        return scalar_finish(dc, &s, ilist, instr, dst);
    }

    bool single = op == OP_vaddss || op == OP_vsubss || op == OP_vmulss || op == OP_vdivss ||
                  op == OP_vminss || op == OP_vmaxss || op == OP_vsqrtss || op == OP_vcvtss2sd;
    int blend = single ? OP_vblendvps : OP_vblendvpd;
    opnd_t mask = opnd_is_null(scratch) ? scalar_tmp(dc, &s, instr) : scratch;
    opnd_t a = scalar_tmp(dc, &s, instr), b = scalar_tmp(dc, &s, instr);
    scalar_mask(dc, &s.seq, mask, k, single);
    if (opnd_is_memory_reference(src)) {
        opnd_set_size(&src, OPSZ_16);
        instrlist_append(&s.seq, single ? INSTR_CREATE_vmaskmovps(dc, b, mask, src)
                                        : INSTR_CREATE_vmaskmovpd(dc, b, mask, src));
        src = b;
    }
    /* Blending only the result would still raise exceptions on inactive
     * operands. Evaluate 0 op 0 instead, or 0 / 1 for division. */
    if (op == OP_vdivss || op == OP_vdivsd) {
        opnd_t one = OPND_TLS_FIELD_SZ(TLS_ZMM_idx_SLOT(0), OPSZ_4);
        instrlist_append(&s.seq, INSTR_CREATE_mov_st(dc, one, OPND_CREATE_INT32(single ? 0x3f800000 : 0x3ff00000)));
        instrlist_append(&s.seq, INSTR_CREATE_vmovd(dc, a, one));
        if (!single)
            instrlist_append(&s.seq, INSTR_CREATE_vpsllq(dc, a, OPND_CREATE_INT8(32), a));
    } else
        instrlist_append(&s.seq, INSTR_CREATE_vpxor(dc, a, a, a));
    instrlist_append(&s.seq, instr_create_1dst_3src(dc, blend, b, a, src, mask));
    instrlist_append(&s.seq, INSTR_CREATE_vpxor(dc, a, a, a));
    instrlist_append(&s.seq, instr_create_1dst_3src(dc, blend, a, a, merge, mask));
    instrlist_append(&s.seq, instr_create_1dst_2src(dc, op, a, a, b));
    scalar_sae(dc, &s, instr, true);

    if (op == OP_vcvtss2sd || op == OP_vcvtsd2ss) {
        single = !single;
        scalar_mask(dc, &s.seq, mask, k, single);
    }
    opnd_t prior = dst;
    if (is_avx512_zero_mask(instr)) {
        instrlist_append(&s.seq, INSTR_CREATE_vpxor(dc, b, b, b));
        prior = b;
    } else if (high) {
        instrlist_append(&s.seq, RESTORE_SIMD_FROM_SIZED_TLS(dc, opnd_get_reg(b),
                         TLS_ZMM_idx_SLOT(TO_XMM_REG_INDEX(opnd_get_reg(dst))), OPSZ_16));
        prior = b;
    }
    instrlist_append(&s.seq, instr_create_1dst_3src(dc, single ? OP_vblendvps : OP_vblendvpd, a, prior, a, mask));
    if (high)
        dst = a;
    instrlist_append(&s.seq, instr_create_1dst_2src(dc, single ? OP_vmovss : OP_vmovsd, dst, merge, a));
    return scalar_finish(dc, &s, ilist, instr, dst);
}

/* These moves have no opmask. A store writes one qword; loads and the
 * register forms VMOVHLPS/VMOVLHPS copy the other half from src1. */
instr_t *
rw_func_half_move(dcontext_t *dc, instrlist_t *ilist, instr_t *instr, app_pc instr_start)
{
    scalar_seq_t s = { 0 };
    instrlist_init(&s.seq);
    int op = instr_get_opcode(instr);
    opnd_t dst = instr_get_dst(instr, 0);
    opnd_t first = scalar_src(dc, &s, instr, instr_get_src(instr, 0));
    if (opnd_is_memory_reference(dst))
        instrlist_append(&s.seq, instr_create_1dst_1src(dc, op, dst, first));
    else {
        opnd_t second = scalar_src(dc, &s, instr, instr_get_src(instr, 1));
        if (IS_HIGH_XMM_REG(opnd_get_reg(dst)))
            dst = scalar_tmp(dc, &s, instr);
        instrlist_append(&s.seq, instr_create_1dst_2src(dc, op, dst, first, second));
    }
    return scalar_finish(dc, &s, ilist, instr, dst);
}

instr_t *
rw_func_scalar_move(dcontext_t *dc, instrlist_t *ilist, instr_t *instr, app_pc instr_start)
{
    scalar_seq_t s = { 0 };
    instrlist_init(&s.seq);
    int op = instr_get_opcode(instr);
    bool single = op == OP_vmovss;
    int ns = instr_num_srcs(instr);
    opnd_t src = scalar_src(dc, &s, instr, instr_get_src(instr, ns - 1));
    opnd_t dst = instr_get_dst(instr, 0);
    bool high_dst = opnd_is_reg(dst) && IS_HIGH_XMM_REG(opnd_get_reg(dst));
    if (high_dst)
        dst = scalar_tmp(dc, &s, instr);
    reg_id_t k = ns == 1 ? DR_REG_K0 : opnd_get_reg(instr_get_src(instr, 0));
    opnd_t merge = ns == 3 ? scalar_src(dc, &s, instr, instr_get_src(instr, 1)) : opnd_create_null();
    if (k == DR_REG_K0) {
        instrlist_append(&s.seq, ns == 3 ? instr_create_1dst_2src(dc, op, dst, merge, src)
                                          : instr_create_1dst_1src(dc, op, dst, src));
        return scalar_finish(dc, &s, ilist, instr, dst);
    }

    opnd_t mask = scalar_tmp(dc, &s, instr);
    scalar_mask(dc, &s.seq, mask, k, single);
    if (opnd_is_memory_reference(dst)) {
        opnd_set_size(&dst, OPSZ_16);
        instrlist_append(&s.seq, single ? INSTR_CREATE_vmaskmovps(dc, dst, mask, src)
                                        : INSTR_CREATE_vmaskmovpd(dc, dst, mask, src));
        return scalar_finish(dc, &s, ilist, instr, dst);
    }

    opnd_t value = scalar_tmp(dc, &s, instr);
    if (opnd_is_memory_reference(src)) {
        opnd_set_size(&src, OPSZ_16);
        instrlist_append(&s.seq, single ? INSTR_CREATE_vmaskmovps(dc, value, mask, src)
                                        : INSTR_CREATE_vmaskmovpd(dc, value, mask, src));
        src = value;
    }
    if (is_avx512_zero_mask(instr)) {
        if (ns == 3) {
            instrlist_append(&s.seq, INSTR_CREATE_vpxor(dc, value, value, value));
            instrlist_append(&s.seq, instr_create_1dst_3src(dc, single ? OP_vblendvps : OP_vblendvpd,
                                                           value, value, src, mask));
        }
    } else {
        if (high_dst)
            instrlist_append(&s.seq, RESTORE_SIMD_FROM_SIZED_TLS(dc, opnd_get_reg(dst),
                             TLS_ZMM_idx_SLOT(TO_XMM_REG_INDEX(opnd_get_reg(instr_get_dst(instr, 0)))), OPSZ_16));
        instrlist_append(&s.seq, instr_create_1dst_3src(dc, single ? OP_vblendvps : OP_vblendvpd,
                                                       value, dst, src, mask));
    }
    /* Register forms copy the remaining XMM bits from src1. Loads clear them. */
    if (ns != 3) {
        instrlist_append(&s.seq, INSTR_CREATE_vpxor(dc, mask, mask, mask));
        merge = mask;
    }
    instrlist_append(&s.seq, instr_create_1dst_2src(dc, op, dst, merge, value));
    return scalar_finish(dc, &s, ilist, instr, dst);
}

/* For n >= 2^63 convert (n >> 1) | (n & 1), then double it. The sticky
 * bit avoids double rounding. Shifted inputs always convert to finite normal
 * values, so adding one to their exponent doubles them exactly. */
static void
prepare_unsigned_qwords(dcontext_t *dc, instrlist_t *seq, opnd_t n, opnd_t shift,
                        opnd_t tmp, bool single)
{
    instrlist_append(seq, INSTR_CREATE_vpsrlq(dc, shift, OPND_CREATE_INT8(63), n));
    instrlist_append(seq, INSTR_CREATE_vpand(dc, tmp, n, shift));
    instrlist_append(seq, INSTR_CREATE_vpsrlvq(dc, n, n, shift));
    instrlist_append(seq, INSTR_CREATE_vpor(dc, n, n, tmp));
    instrlist_append(seq, INSTR_CREATE_vpsllq(dc, shift, OPND_CREATE_INT8(single ? 23 : 52), shift));
}

instr_t *
rw_func_int_to_scalar(dcontext_t *dc, instrlist_t *ilist, instr_t *instr, app_pc instr_start)
{
    scalar_seq_t s = { 0 };
    instrlist_init(&s.seq);
    int op = instr_get_opcode(instr);
    bool single = op == OP_vcvtsi2ss || op == OP_vcvtusi2ss;
    bool uns = op == OP_vcvtusi2ss || op == OP_vcvtusi2sd;
    opnd_t merge = scalar_src(dc, &s, instr, instr_get_src(instr, 0));
    opnd_t src = instr_get_src(instr, 1);
    opnd_t dst = instr_get_dst(instr, 0);
    if (IS_HIGH_XMM_REG(opnd_get_reg(dst)))
        dst = scalar_tmp(dc, &s, instr);
    bool wide = opnd_get_size(src) == OPSZ_8;
    opnd_t shift = opnd_create_null();
    if (uns) {
        instrlist_append(&s.seq, SAVE_TO_TLS(dc, DR_REG_RAX, TLS_ZMM_idx_SLOT(0)));
        if (!wide) {
            instrlist_append(&s.seq, INSTR_CREATE_mov_ld(dc, opnd_create_reg(DR_REG_EAX), src));
        } else {
            opnd_t n = scalar_tmp(dc, &s, instr);
            shift = scalar_tmp(dc, &s, instr);
            opnd_t tmp = scalar_tmp(dc, &s, instr);
            instrlist_append(&s.seq, INSTR_CREATE_vmovq(dc, n, src));
            prepare_unsigned_qwords(dc, &s.seq, n, shift, tmp, single);
            instrlist_append(&s.seq, INSTR_CREATE_vmovq(dc, opnd_create_reg(DR_REG_RAX), n));
        }
        src = opnd_create_reg(DR_REG_RAX);
    }
    scalar_sae(dc, &s, instr, false);
    instrlist_append(&s.seq, instr_create_1dst_2src(dc, single ? OP_vcvtsi2ss : OP_vcvtsi2sd, dst, merge, src));
    if (uns && wide)
        instrlist_append(&s.seq, INSTR_CREATE_vpaddq(dc, dst, dst, shift));
    scalar_sae(dc, &s, instr, true);
    if (uns)
        instrlist_append(&s.seq, RESTORE_FROM_TLS(dc, DR_REG_RAX, TLS_ZMM_idx_SLOT(0)));
    return scalar_finish(dc, &s, ilist, instr, dst);
}

instr_t *
rw_func_scalar_to_int(dcontext_t *dc, instrlist_t *ilist, instr_t *instr, app_pc instr_start)
{
    scalar_seq_t s = { 0 };
    instrlist_init(&s.seq);
    opnd_t src = scalar_src(dc, &s, instr, instr_get_src(instr, 0));
    scalar_sae(dc, &s, instr, false);
    instrlist_append(&s.seq, instr_create_1dst_1src(dc, instr_get_opcode(instr), instr_get_dst(instr, 0), src));
    scalar_sae(dc, &s, instr, true);
    return restore_spills(dc, &s, ilist, instr);
}

instr_t *
rw_func_scalar_to_uint(dcontext_t *dc, instrlist_t *ilist, instr_t *instr, app_pc instr_start)
{
    scalar_seq_t s = { 0 };
    instrlist_init(&s.seq);
    int op = instr_get_opcode(instr);
    bool single = op == OP_vcvttss2usi || op == OP_vcvtss2usi;
    bool truncate = op == OP_vcvttss2usi || op == OP_vcvttsd2usi;
    opnd_t src = instr_get_src(instr, 0);
    opnd_t dst = instr_get_dst(instr, 0);
    bool wide = opnd_get_size(dst) == OPSZ_8;
    opnd_t x = scalar_tmp(dc, &s, instr);
    opnd_t exp = scalar_tmp(dc, &s, instr);
    opnd_t bound = scalar_tmp(dc, &s, instr);
    opnd_t high = scalar_tmp(dc, &s, instr);
    opnd_t eax = opnd_create_reg(DR_REG_EAX);
    opnd_t acc = wide ? opnd_create_reg(DR_REG_RAX) : eax;
    int bias = single ? 127 : 1023;
    opnd_t mantissa = OPND_CREATE_INT8(single ? 23 : 52);

    if (opnd_is_reg(src) && IS_HIGH_XMM_REG(opnd_get_reg(src)))
        src = OPND_TLS_FIELD_SZ(TLS_ZMM_idx_SLOT(TO_XMM_REG_INDEX(opnd_get_reg(src))), OPSZ_16);
    int load = opnd_is_reg(src) || opnd_get_size(src) == OPSZ_16 ? OP_vmovdqu : single ? OP_vmovss : OP_vmovsd;
    instrlist_append(&s.seq, instr_create_1dst_1src(dc, load, x, src));
    bool save_rax = !reg_overlap(opnd_get_reg(dst), DR_REG_RAX);
    if (save_rax)
        instrlist_append(&s.seq, SAVE_TO_TLS(dc, DR_REG_RAX, TLS_ZMM_idx_SLOT(0)));

    /* Classify the rounded value so fractions crossing zero or the signed
     * limit use the right range. Suppress precision here: only the final
     * conversion of the original value may set it, never an invalid input. */
    scalar_sae(dc, &s, instr, false);
    if (!truncate)
        instrlist_append(&s.seq, instr_create_1dst_3src(dc, single ? OP_vroundss : OP_vroundsd,
                                                        exp, x, x, OPND_CREATE_INT8(12)));
    instrlist_append(&s.seq, instr_create_1dst_2src(dc, single ? OP_vpsrld : OP_vpsrlq, exp, mantissa,
                                                    truncate ? x : exp));
    instrlist_append(&s.seq, INSTR_CREATE_mov_imm(dc, eax, OPND_CREATE_INT32((single ? 256 : 2048) + bias - 1)));
    instrlist_append(&s.seq, INSTR_CREATE_vmovd(dc, bound, eax));
    instrlist_append(&s.seq, instr_create_1dst_2src(dc, single ? OP_vpcmpgtd : OP_vpcmpgtq, high, exp, bound));
    instrlist_append(&s.seq, INSTR_CREATE_vpor(dc, x, x, high)); /* invalid -> NaN */

    /* Only the top valid binade needs a bias. Subtraction is exact, and
     * masking its input keeps all other values out of the FP operation.
     */
    instrlist_append(&s.seq, INSTR_CREATE_mov_imm(dc, eax, OPND_CREATE_INT32(bias + (wide ? 63 : 31))));
    instrlist_append(&s.seq, INSTR_CREATE_vmovd(dc, bound, eax));
    instrlist_append(&s.seq, instr_create_1dst_2src(dc, single ? OP_vpcmpeqd : OP_vpcmpeqq, high, exp, bound));
    instrlist_append(&s.seq, instr_create_1dst_2src(dc, single ? OP_vpslld : OP_vpsllq, bound, mantissa, bound));
    instrlist_append(&s.seq, INSTR_CREATE_vpand(dc, exp, x, high));
    instrlist_append(&s.seq, instr_create_1dst_2src(dc, single ? OP_vsubss : OP_vsubsd, exp, exp, bound));
    instrlist_append(&s.seq, instr_create_1dst_3src(dc, single ? OP_vblendvps : OP_vblendvpd, x, x, exp, high));
    int convert = truncate ? (single ? OP_vcvttss2si : OP_vcvttsd2si)
                           : (single ? OP_vcvtss2si : OP_vcvtsd2si);
    instrlist_append(&s.seq, instr_create_1dst_1src(dc, convert, acc, x));
    scalar_sae(dc, &s, instr, true);

    /* A negative signed result is the signed indefinite. Convert it to the
     * unsigned indefinite (all ones), then put the bias bit back. */
    int mov = wide ? OP_vmovq : OP_vmovd;
    instrlist_append(&s.seq, instr_create_1dst_1src(dc, mov, x, acc));
    instrlist_append(&s.seq, INSTR_CREATE_vpxor(dc, exp, exp, exp));
    instrlist_append(&s.seq, instr_create_1dst_2src(dc, wide ? OP_vpcmpgtq : OP_vpcmpgtd, exp, exp, x));
    instrlist_append(&s.seq, INSTR_CREATE_vpor(dc, x, x, exp));
    instrlist_append(&s.seq, instr_create_1dst_2src(dc, wide ? OP_vpsllq : OP_vpslld, high,
                                                   OPND_CREATE_INT8(wide ? 63 : 31), high));
    instrlist_append(&s.seq, INSTR_CREATE_vpor(dc, x, x, high));
    if (save_rax)
        instrlist_append(&s.seq, RESTORE_FROM_TLS(dc, DR_REG_RAX, TLS_ZMM_idx_SLOT(0)));
    instrlist_append(&s.seq, instr_create_1dst_1src(dc, mov, dst, x));
    return scalar_finish(dc, &s, ilist, instr, dst);
}

instr_t *
rw_func_scalar_compare(dcontext_t *dc, instrlist_t *ilist, instr_t *instr, app_pc instr_start)
{
    scalar_seq_t s = { 0 };
    instrlist_init(&s.seq);
    opnd_t left = scalar_src(dc, &s, instr, instr_get_src(instr, 0));
    opnd_t right = scalar_src(dc, &s, instr, instr_get_src(instr, 1));
    scalar_sae(dc, &s, instr, false);
    instrlist_append(&s.seq, instr_create_0dst_2src(dc, instr_get_opcode(instr), left, right));
    scalar_sae(dc, &s, instr, true);
    return restore_spills(dc, &s, ilist, instr);
}

instr_t * /* 30 */
rw_func_vmovmskps(dcontext_t *dcontext, instrlist_t *ilist, instr_t *instr, app_pc instr_start)
{
    reg_id_t src1_reg = opnd_get_reg(instr_get_src(instr, 0));
    reg_id_t dst_reg = opnd_get_reg(instr_get_dst(instr, 0));

    instrlist_remove(ilist, instr);
    instr_destroy(dcontext, instr);

    const uint src1_need_spill_flag = NEED_SPILL_XMM(src1_reg) ? 1 : 0;
    const uint dst_need_spill_flag = NEED_SPILL_XMM(dst_reg) ? 2 : 0;
    const uint need_spill_flag = src1_need_spill_flag | dst_need_spill_flag;

    switch (need_spill_flag) {
    case 0: { /* no spill */
        opnd_t op_src1 = opnd_create_reg(src1_reg);
        opnd_t op_dst = opnd_create_reg(dst_reg);
        instr_t *i1 = instr_create_1dst_1src(dcontext, OP_vmovmskps, op_dst, op_src1);
#ifdef DEBUG
        print_rewrite_variadic_instr(dcontext, 1, i1);
#endif
        return i1;
    } break;
    case 1: { /* src1 need spill */
        reg_id_t spill_src1_reg = find_one_available_spill_xmm(dst_reg);
        opnd_t op_spill_src1 = opnd_create_reg(spill_src1_reg);
        opnd_t op_dst = opnd_create_reg(dst_reg);
        // spill_src1_reg -> tls(spill_src1_reg)
        instr_t *i1 = SAVE_SIMD_TO_SIZED_TLS(dcontext, spill_src1_reg,
                                             TLS_ZMM_idx_SLOT(TO_XMM_REG_INDEX(spill_src1_reg)), OPSZ_16);
        // tls(src1_reg) -> spill_src1_reg
        instr_t *i2 = RESTORE_SIMD_FROM_SIZED_TLS(dcontext, spill_src1_reg,
                                                  TLS_ZMM_idx_SLOT(TO_XMM_REG_INDEX(src1_reg)), OPSZ_16);
        // vmovmskps spill_src1_reg -> dst_reg
        instr_t *i3 = instr_create_1dst_1src(dcontext, OP_vmovmskps, op_dst, op_spill_src1);
        // tls(spill_src1_reg) -> spill_src1_reg
        instr_t *i4 = RESTORE_SIMD_FROM_SIZED_TLS(dcontext, spill_src1_reg,
                                                  TLS_ZMM_idx_SLOT(TO_XMM_REG_INDEX(spill_src1_reg)), OPSZ_16);
#ifdef DEBUG
        print_rewrite_variadic_instr(dcontext, 4, i1, i2, i3, i4);
#endif
        instrlist_concat_next_instr(ilist, 4, i1, i2, i3, i4);
        return i1;
    } break;
    case 2: { /* dst need spill */
        reg_id_t spill_dst_reg = XMM_SPILL_SLOT0;
        opnd_t op_src1 = opnd_create_reg(src1_reg);
        opnd_t op_spill_dst = opnd_create_reg(spill_dst_reg);
        // spill_dst -> tls(spill_dst)
        instr_t *i1 =
            SAVE_SIMD_TO_SIZED_TLS(dcontext, spill_dst_reg, TLS_ZMM_idx_SLOT(TO_XMM_REG_INDEX(spill_dst_reg)), OPSZ_16);
        // vmovmskps src1 -> spill_dst
        instr_t *i2 = instr_create_1dst_1src(dcontext, OP_vmovmskps, op_spill_dst, op_src1);
        // spill_dst -> tls(dst)
        instr_t *i3 =
            SAVE_SIMD_TO_SIZED_TLS(dcontext, spill_dst_reg, TLS_ZMM_idx_SLOT(TO_XMM_REG_INDEX(dst_reg)), OPSZ_16);
        // tls(spill_dst) -> spill_dst
        instr_t *i4 = RESTORE_SIMD_FROM_SIZED_TLS(dcontext, spill_dst_reg,
                                                  TLS_ZMM_idx_SLOT(TO_XMM_REG_INDEX(spill_dst_reg)), OPSZ_16);
#ifdef DEBUG
        print_rewrite_variadic_instr(dcontext, 4, i1, i2, i3, i4);
#endif
        instrlist_concat_next_instr(ilist, 4, i1, i2, i3, i4);
        return i1;
    } break;
    case 3: { /* both src1 and dst need spill */
        reg_id_t spill_src1_reg = XMM_SPILL_SLOT0;
        reg_id_t spill_dst_reg = XMM_SPILL_SLOT1;
        opnd_t op_spill_src1 = opnd_create_reg(spill_src1_reg);
        opnd_t op_spill_dst = opnd_create_reg(spill_dst_reg);
        // spill_src1 -> tls(spill_src1)
        instr_t *i1 = SAVE_SIMD_TO_SIZED_TLS(dcontext, spill_src1_reg,
                                             TLS_ZMM_idx_SLOT(TO_XMM_REG_INDEX(spill_src1_reg)), OPSZ_16);
        // spill_dst -> tls(spill_dst)
        instr_t *i2 =
            SAVE_SIMD_TO_SIZED_TLS(dcontext, spill_dst_reg, TLS_ZMM_idx_SLOT(TO_XMM_REG_INDEX(spill_dst_reg)), OPSZ_16);
        // tls(src1) -> spill_src1
        instr_t *i3 = RESTORE_SIMD_FROM_SIZED_TLS(dcontext, spill_src1_reg,
                                                  TLS_ZMM_idx_SLOT(TO_XMM_REG_INDEX(src1_reg)), OPSZ_16);
        // vmovmskps spill_src1 -> spill_dst
        instr_t *i4 = instr_create_1dst_1src(dcontext, OP_vmovmskps, op_spill_dst, op_spill_src1);
        // spill_dst -> tls(dst)
        instr_t *i5 =
            SAVE_SIMD_TO_SIZED_TLS(dcontext, spill_dst_reg, TLS_ZMM_idx_SLOT(TO_XMM_REG_INDEX(dst_reg)), OPSZ_16);
        // tls(spill_src1) -> spill_src1
        instr_t *i6 = RESTORE_SIMD_FROM_SIZED_TLS(dcontext, spill_src1_reg,
                                                  TLS_ZMM_idx_SLOT(TO_XMM_REG_INDEX(spill_src1_reg)), OPSZ_16);
        // tls(spill_dst) -> spill_dst
        instr_t *i7 = RESTORE_SIMD_FROM_SIZED_TLS(dcontext, spill_dst_reg,
                                                  TLS_ZMM_idx_SLOT(TO_XMM_REG_INDEX(spill_dst_reg)), OPSZ_16);
#ifdef DEBUG
        print_rewrite_variadic_instr(dcontext, 7, i1, i2, i3, i4, i5, i6, i7);
#endif
        instrlist_concat_next_instr(ilist, 7, i1, i2, i3, i4, i5, i6, i7);
        return i1;
    } break;
    default: return NULL;
    }
}

instr_t * /* 31 */
rw_func_vmovmskpd(dcontext_t *dcontext, instrlist_t *ilist, instr_t *instr, app_pc instr_start)
{
    reg_id_t src1_reg = opnd_get_reg(instr_get_src(instr, 0));
    reg_id_t dst_reg = opnd_get_reg(instr_get_dst(instr, 0));

    instrlist_remove(ilist, instr);
    instr_destroy(dcontext, instr);

    const uint src1_need_spill_flag = NEED_SPILL_XMM(src1_reg) ? 1 : 0;
    const uint dst_need_spill_flag = NEED_SPILL_XMM(dst_reg) ? 2 : 0;
    const uint need_spill_flag = src1_need_spill_flag | dst_need_spill_flag;

    switch (need_spill_flag) {
    case 0: { /* no spill */
        opnd_t op_src1 = opnd_create_reg(src1_reg);
        opnd_t op_dst = opnd_create_reg(dst_reg);
        instr_t *i1 = instr_create_1dst_1src(dcontext, OP_vmovmskpd, op_dst, op_src1);
#ifdef DEBUG
        print_rewrite_variadic_instr(dcontext, 1, i1);
#endif
        return i1;
    } break;
    case 1: { /* src1 need spill */
        reg_id_t spill_src1_reg = find_one_available_spill_xmm(dst_reg);
        opnd_t op_spill_src1 = opnd_create_reg(spill_src1_reg);
        opnd_t op_dst = opnd_create_reg(dst_reg);
        // spill_src1_reg -> tls(spill_src1_reg)
        instr_t *i1 = SAVE_SIMD_TO_SIZED_TLS(dcontext, spill_src1_reg,
                                             TLS_ZMM_idx_SLOT(TO_XMM_REG_INDEX(spill_src1_reg)), OPSZ_16);
        // tls(src1_reg) -> spill_src1_reg
        instr_t *i2 = RESTORE_SIMD_FROM_SIZED_TLS(dcontext, spill_src1_reg,
                                                  TLS_ZMM_idx_SLOT(TO_XMM_REG_INDEX(src1_reg)), OPSZ_16);
        // vmovmskpd spill_src1_reg -> dst_reg
        instr_t *i3 = instr_create_1dst_1src(dcontext, OP_vmovmskpd, op_dst, op_spill_src1);
        // tls(spill_src1_reg) -> spill_src1_reg
        instr_t *i4 = RESTORE_SIMD_FROM_SIZED_TLS(dcontext, spill_src1_reg,
                                                  TLS_ZMM_idx_SLOT(TO_XMM_REG_INDEX(spill_src1_reg)), OPSZ_16);
#ifdef DEBUG
        print_rewrite_variadic_instr(dcontext, 4, i1, i2, i3, i4);
#endif
        instrlist_concat_next_instr(ilist, 4, i1, i2, i3, i4);
        return i1;
    } break;
    case 2: { /* dst need spill */
        reg_id_t spill_dst_reg = XMM_SPILL_SLOT0;
        opnd_t op_src1 = opnd_create_reg(src1_reg);
        opnd_t op_spill_dst = opnd_create_reg(spill_dst_reg);
        // spill_dst -> tls(spill_dst)
        instr_t *i1 =
            SAVE_SIMD_TO_SIZED_TLS(dcontext, spill_dst_reg, TLS_ZMM_idx_SLOT(TO_XMM_REG_INDEX(spill_dst_reg)), OPSZ_16);
        // vmovmskpd src1 -> spill_dst
        instr_t *i2 = instr_create_1dst_1src(dcontext, OP_vmovmskpd, op_spill_dst, op_src1);
        // spill_dst -> tls(dst)
        instr_t *i3 =
            SAVE_SIMD_TO_SIZED_TLS(dcontext, spill_dst_reg, TLS_ZMM_idx_SLOT(TO_XMM_REG_INDEX(dst_reg)), OPSZ_16);
        // tls(spill_dst) -> spill_dst
        instr_t *i4 = RESTORE_SIMD_FROM_SIZED_TLS(dcontext, spill_dst_reg,
                                                  TLS_ZMM_idx_SLOT(TO_XMM_REG_INDEX(spill_dst_reg)), OPSZ_16);
#ifdef DEBUG
        print_rewrite_variadic_instr(dcontext, 4, i1, i2, i3, i4);
#endif
        instrlist_concat_next_instr(ilist, 4, i1, i2, i3, i4);
        return i1;
    } break;
    case 3: { /* both src1 and dst need spill */
        reg_id_t spill_src1_reg = XMM_SPILL_SLOT0;
        reg_id_t spill_dst_reg = XMM_SPILL_SLOT1;
        opnd_t op_spill_src1 = opnd_create_reg(spill_src1_reg);
        opnd_t op_spill_dst = opnd_create_reg(spill_dst_reg);
        // spill_src1 -> tls(spill_src1)
        instr_t *i1 = SAVE_SIMD_TO_SIZED_TLS(dcontext, spill_src1_reg,
                                             TLS_ZMM_idx_SLOT(TO_XMM_REG_INDEX(spill_src1_reg)), OPSZ_16);
        // spill_dst -> tls(spill_dst)
        instr_t *i2 =
            SAVE_SIMD_TO_SIZED_TLS(dcontext, spill_dst_reg, TLS_ZMM_idx_SLOT(TO_XMM_REG_INDEX(spill_dst_reg)), OPSZ_16);
        // tls(src1) -> spill_src1
        instr_t *i3 = RESTORE_SIMD_FROM_SIZED_TLS(dcontext, spill_src1_reg,
                                                  TLS_ZMM_idx_SLOT(TO_XMM_REG_INDEX(src1_reg)), OPSZ_16);
        // vmovmskpd spill_src1 -> spill_dst
        instr_t *i4 = instr_create_1dst_1src(dcontext, OP_vmovmskpd, op_spill_dst, op_spill_src1);
        // spill_dst -> tls(dst)
        instr_t *i5 =
            SAVE_SIMD_TO_SIZED_TLS(dcontext, spill_dst_reg, TLS_ZMM_idx_SLOT(TO_XMM_REG_INDEX(dst_reg)), OPSZ_16);
        // tls(spill_src1) -> spill_src1
        instr_t *i6 = RESTORE_SIMD_FROM_SIZED_TLS(dcontext, spill_src1_reg,
                                                  TLS_ZMM_idx_SLOT(TO_XMM_REG_INDEX(spill_src1_reg)), OPSZ_16);
        // tls(spill_dst) -> spill_dst
        instr_t *i7 = RESTORE_SIMD_FROM_SIZED_TLS(dcontext, spill_dst_reg,
                                                  TLS_ZMM_idx_SLOT(TO_XMM_REG_INDEX(spill_dst_reg)), OPSZ_16);
#ifdef DEBUG
        print_rewrite_variadic_instr(dcontext, 7, i1, i2, i3, i4, i5, i6, i7);
#endif
        instrlist_concat_next_instr(ilist, 7, i1, i2, i3, i4, i5, i6, i7);
        return i1;
    } break;
    default: return NULL;
    }
}

/* Return a VEX-sized register, a TLS slot or a slice of application memory. */
static opnd_t
vector_part(opnd_t src, opnd_size_t width, int part)
{
    if (opnd_is_reg(src)) {
        reg_id_t r = reg_resize_to_opsz(opnd_get_reg(src), OPSZ_32);
        if (part || IS_HIGH_YMM_REG(r))
            return OPND_TLS_FIELD_SZ(TLS_ZMM_idx_SLOT(TO_YMM_REG_INDEX(r)) + part * SIZE_OF_YMM, width);
        return opnd_create_reg(reg_resize_to_opsz(r, width));
    }
    if (part) {
        if (opnd_is_rel_addr(src))
            return opnd_create_rel_addr((byte *)opnd_get_addr(src) + SIZE_OF_YMM, width);
        opnd_set_disp(&src, opnd_get_disp(src) + SIZE_OF_YMM);
    }
    opnd_set_size(&src, width);
    return src;
}

/* Constants that approx_reciprocal reads; RCP14_* index approx_dwords/qwords. */
enum {
    RCP14_ABS,
    RCP14_ZERO,
    RCP14_MAGIC, /* 2^52: VSUBPD turns a double's fraction into its value */
    RCP14_BIAS,  /* exponent added by normalizing a denormal input */
    RCP14_M23,
    RCP14_ONE,
    RCP14_HALF_BIAS,
    RCP14_EXACT_ROW,
    RCP14_NAN_ROW,
    RCP14_D_MASK,
    RCP14_D_MID,
    RCP14_COEF,
    RCP14_VALUE,
    RCP14_FRACTION,
    RCP14_EXP_OFFSET,
    RCP14_EXP_BASE,
    RCP14_MINUS_TWO,
    RCP14_ALL_ONES,
    RCP14_EXP_LIMIT,
    RCP14_EXP_MAX,
    RCP14_INF,
    RCP14_SIGN,
    RCP14_QUIET,
    RCP14_EIGHT,
    RCP14_COUNT
};
/* Rows per opcode, in groups of eight for VPERMD: 64 intervals, the exact
 * row (fraction 0), its copy for odd exponents, the default-NaN row
 * (fraction 0x400000), and padding. */
#define RCP14_GROUPS 9

/* Constants that expansions address rip-relative. Like the gencode's AVX-512
 * flag they live in reachable heap, which every code cache can reach. */
typedef struct {
    /* Shifting element j of a broadcast mask by its count moves k bit j to the
     * element's sign bit. */
    uint64 qword_counts[8];
    uint dword_counts[16];
    /* mask_expand ANDs a broadcast k with an element's bit and compares.
     * Bytes and words first shuffle one k byte into each group of eight. */
    byte sel_bytes[64];
    ushort sel_words[32];
    uint sel_dwords[8];
    uint64 sel_qwords[8];
    /* VPSHUFB tables repeat per 128-bit lane. Row h of gf_inverse holds the
     * GF(2^8) inverses of 16h..16h+15; row i of gf_row selects byte 7-i of
     * each qword; qword_base is each byte's qword start within its lane. */
    byte gf_inverse[16][32];
    byte gf_row[8][32];
    byte qword_base[32];
    byte splat_01[32], splat_10[32], splat_1b[32], splat_70[32];
    /* VRCP14 and VRSQRT14: one vector per RCP14_* value, in dword and qword
     * lanes, and the interpolation rows (see approx_reciprocal). */
    uint approx_dwords[RCP14_COUNT][8];
    uint64 approx_qwords[RCP14_COUNT][4];
    uint approx_rows[2][RCP14_GROUPS][8];
} rewrite_consts_t;

/* Intel's reference implementation of VRCP14 and VRSQRT14 (recip14.c, which
 * the SDM names as their exact definition) interpolates linearly within 64
 * intervals of [1, 2) or, for RSQRT14, 32 intervals each of [1, 2) and [2, 4):
 * result = c - d * (x - y), with x truncated and the result truncated to 16
 * fraction bits. These are its (d, c) pairs; RSQRT14 interleaves even- and
 * odd-exponent intervals. */
static const uint rcp14_coeff[128] = {
    1009, 260119, 977, 256148, 949, 252296, 921, 248558, 893, 244929, 869, 241405, 843, 237981, 821, 234652,
    797,  231416, 777, 228266, 755, 225202, 735, 222220, 717, 219314, 699, 216485, 681, 213727, 663, 211038,
    647,  208417, 631, 205859, 617, 203364, 601, 200929, 587, 198551, 573, 196229, 561, 193960, 547, 191743,
    535,  189576, 523, 187458, 513, 185387, 501, 183360, 491, 181377, 479, 179439, 469, 177540, 459, 175681,
    451,  173860, 441, 172077, 433, 170330, 423, 168618, 415, 166940, 407, 165295, 399, 163682, 391, 162101,
    385,  160550, 377, 159027, 369, 157535, 363, 156069, 357, 154631, 349, 153219, 343, 151832, 337, 150470,
    331,  149133, 325, 147819, 319, 146528, 315, 145260, 309, 144012, 303, 142787, 299, 141582, 293, 140397,
    289,  139232, 285, 138085, 279, 136959, 275, 135853, 271, 134763, 267, 133689, 263, 132631, 259, 131589
};
static const uint rsqrt14_coeff[128] = {
    1001, 520261, 707, 367881, 955, 512437, 675, 362349, 915, 504953, 647, 357056, 877, 497790, 619, 351992,
    841,  490922, 595, 347136, 807, 484331, 571, 342475, 775, 478001, 549, 337997, 747, 471909, 527, 333693,
    719,  466046, 509, 329545, 693, 460397, 491, 325551, 669, 454947, 473, 321697, 647, 449688, 457, 317977,
    625,  444606, 441, 314385, 603, 439694, 427, 310910, 585, 434939, 413, 307549, 567, 430335, 401, 304295,
    549,  425875, 389, 301139, 533, 421551, 377, 298079, 517, 417355, 365, 295115, 501, 413284, 355, 292237,
    487,  409329, 345, 289439, 473, 405487, 335, 286722, 461, 401748, 325, 284080, 449, 398111, 317, 281508,
    437,  394571, 309, 279006, 425, 391127, 301, 276569, 415, 387770, 293, 274195, 403, 384498, 285, 271882,
    393,  381307, 279, 269625, 385, 378194, 271, 267425, 375, 375155, 265, 265276, 367, 372190, 259, 263178
};
static const uint approx_dwords[RCP14_COUNT] = {
    0x7fffffff, 0, 0, 150, 0x7fffff, 1, 128, 64, 66, 1023, 512, 0x1fff, 0xffffff80, 0x7fff80,
    126, 253, (uint)-2, 0xffffffff, 254, 255, 0x7f800000, 0x80000000, 0x400000, 8
};
static const uint64 approx_qwords[RCP14_COUNT] = {
    0x7fffffffffffffffULL, 0, 0x4330000000000000ULL, 1074, 0x7fffff, 1, 3072, 64, 66, 1023, 512,
    0x1fff, 0x3ffff80, 0xffff000000000ULL, (uint64)-2, 2045, (uint64)-2, ~0ULL, 2046, 2047,
    0x7ff0000000000000ULL, 0x8000000000000000ULL, 0x8000000000000ULL, 0x0000000800000008ULL
};

static const byte sel_bytes[] = {
    1,2,4,8,16,32,64,128, 1,2,4,8,16,32,64,128, 1,2,4,8,16,32,64,128, 1,2,4,8,16,32,64,128,
    0,0,0,0,0,0,0,0, 1,1,1,1,1,1,1,1, 2,2,2,2,2,2,2,2, 3,3,3,3,3,3,3,3
};
static const ushort sel_words[] = {
    1,2,4,8,16,32,64,128, 1,2,4,8,16,32,64,128,
    0,0,0,0,0,0,0,0, 0x101,0x101,0x101,0x101,0x101,0x101,0x101,0x101
};

static byte *consts_alloc;
/* The executable view, which differs from the written one under
 * -satisfy_w_xor_x. */
static rewrite_consts_t *consts;
#define CONSTS_ALLOC_SIZE (sizeof(rewrite_consts_t) + 32)

/* Product in GF(2^8) modulo x^8 + x^4 + x^3 + x + 1, as GFNI defines it. */
static uint
gf_multiply(uint a, uint b)
{
    uint product = 0;
    for (; b != 0; b >>= 1, a = (a << 1) ^ (a & 0x80 ? 0x11b : 0)) {
        if (b & 1)
            product ^= a;
    }
    return product;
}

static opnd_t
const_part(void *table, opnd_t like)
{
    return opnd_create_rel_addr(table, opnd_get_size(like));
}

void
rewrite_init(void)
{
    dirty_t0 = query_time_millis();
    consts_alloc = heap_reachable_alloc(GLOBAL_DCONTEXT, CONSTS_ALLOC_SIZE HEAPACCT(ACCT_OTHER));
    rewrite_consts_t *w = (rewrite_consts_t *)ALIGN_FORWARD(consts_alloc, 32);
    for (int j = 0; j < 8; ++j)
        w->qword_counts[j] = 63 - j;
    for (int j = 0; j < 16; ++j)
        w->dword_counts[j] = 31 - j;
    memcpy(w->sel_bytes, sel_bytes, sizeof(sel_bytes));
    memcpy(w->sel_words, sel_words, sizeof(sel_words));
    for (int j = 0; j < 8; ++j)
        w->sel_dwords[j] = w->sel_qwords[j] = 1U << j;
    for (uint v = 0; v < 256; ++v) {
        /* v^254 is the inverse of v, and 0 for v = 0. */
        uint inverse = 1, power = v;
        for (uint e = 254; e != 0; e >>= 1, power = gf_multiply(power, power)) {
            if (e & 1)
                inverse = gf_multiply(inverse, power);
        }
        w->gf_inverse[v >> 4][v & 15] = w->gf_inverse[v >> 4][16 + (v & 15)] = (byte)inverse;
    }
    for (int j = 0; j < 32; ++j) {
        for (int i = 0; i < 8; ++i)
            w->gf_row[i][j] = (byte)((j & 8) + 7 - i);
        w->qword_base[j] = (byte)(j & 8);
        w->splat_01[j] = 0x01;
        w->splat_10[j] = 0x10;
        w->splat_1b[j] = 0x1b;
        w->splat_70[j] = 0x70;
    }
    for (int c = 0; c < RCP14_COUNT; ++c) {
        for (int j = 0; j < 8; ++j)
            w->approx_dwords[c][j] = approx_dwords[c];
        for (int j = 0; j < 4; ++j)
            w->approx_qwords[c][j] = approx_qwords[c];
    }
    /* Row j holds d | v << 13, with v = 2c for RCP14 so that both opcodes
     * compute T = 128 * v - d * D. An exact row has T = 2^25 and the NaN row
     * T = 3 * 2^24. */
    for (int s = 0; s < 2; ++s) {
        uint *rows = &w->approx_rows[s][0][0];
        const uint *coeff = s ? rsqrt14_coeff : rcp14_coeff;
        for (int j = 0; j < RCP14_GROUPS * 8; ++j)
            rows[j] = j < 64 ? coeff[2 * j] | (coeff[2 * j + 1] << (s ? 13 : 14)) : j < 66 ? 0x80000000 : j == 66 ? 0xc0000000 : 0;
    }
    consts = (rewrite_consts_t *)vmcode_get_executable_addr((byte *)w);
    ASSERT(rel32_reachable_from_vmcode((byte *)consts) && rel32_reachable_from_vmcode((byte *)(consts + 1)));
}

void
rewrite_exit(void)
{
    heap_reachable_free(GLOBAL_DCONTEXT, consts_alloc, CONSTS_ALLOC_SIZE HEAPACCT(ACCT_OTHER));
    consts_alloc = NULL;
    consts = NULL;
}

/* AVX2 masked memory operations and blends only inspect each sign bit. */
static void
vector_mask(dcontext_t *dc, instrlist_t *seq, reg_id_t k, int part, bool qword, opnd_t mask)
{
    opnd_t bits = OPND_TLS_FIELD_SZ(TLS_K_idx_SLOT(TO_K_REG_INDEX(k)), qword ? OPSZ_8 : OPSZ_4);
    opnd_t counts = opnd_create_rel_addr(qword ? (void *)&consts->qword_counts[4 * part]
                                               : (void *)&consts->dword_counts[8 * part], opnd_get_size(mask));
    instrlist_append(seq, qword ? INSTR_CREATE_vpbroadcastq(dc, mask, bits) : INSTR_CREATE_vpbroadcastd(dc, mask, bits));
    instrlist_append(seq, qword ? INSTR_CREATE_vpsllvq(dc, mask, mask, counts)
                                : INSTR_CREATE_vpsllvd(dc, mask, mask, counts));
}

/* Broadcast from memory exactly once. Ignore k bits beyond VL when deciding
 * whether the access must be suppressed. Only the low element may load. */
static opnd_t
masked_scalar_load(dcontext_t *dc, instrlist_t *seq, opnd_t mem, reg_id_t k, int lanes,
                   bool qword, opnd_t mask, opnd_t value)
{
    int eq = qword ? OP_vpcmpeqq : OP_vpcmpeqd;
    instrlist_append(seq, INSTR_CREATE_vmovd(dc, mask, OPND_TLS_FIELD_SZ(TLS_K_idx_SLOT(TO_K_REG_INDEX(k)), OPSZ_4)));
    instrlist_append(seq, instr_create_1dst_2src(dc, qword ? OP_vpsllq : OP_vpslld, mask,
                                                OPND_CREATE_INT8((qword ? 64 : 32) - lanes), mask));
    instrlist_append(seq, INSTR_CREATE_vpxor(dc, value, value, value));
    instrlist_append(seq, instr_create_1dst_2src(dc, eq, mask, mask, value));
    instrlist_append(seq, instr_create_1dst_2src(dc, eq, mask, mask, value));
    opnd_set_size(&mem, OPSZ_16);
    instrlist_append(seq, qword ? INSTR_CREATE_vmaskmovpd(dc, value, mask, mem)
                                : INSTR_CREATE_vmaskmovps(dc, value, mask, mem));
    return value;
}

/* DD, DQ and QQ split by destination width. DQ consumes only 128 index
 * bits per 256-bit result; the other two consume a full YMM of indices. */
instr_t *
rw_func_gather(dcontext_t *dc, instrlist_t *ilist, instr_t *instr, app_pc instr_start)
{
    scalar_seq_t s = { 0 };
    instrlist_init(&s.seq);
    int op = instr_get_opcode(instr);
    bool dq = op == OP_vpgatherdq || op == OP_vgatherdpd;
    bool dd = op == OP_vpgatherdd || op == OP_vgatherdps;
    reg_id_t k = opnd_get_reg(instr_get_src(instr, 0));
    opnd_t mem = instr_get_src(instr, 1);
    reg_id_t index = opnd_get_index(mem);
    reg_id_t idx = reg_resize_to_opsz(index, OPSZ_32);
    opnd_t dest = instr_get_dst(instr, 0);
    reg_id_t d = opnd_get_reg(dest);
    bool split = IS_ZMM_REG(d);
    opnd_size_t width = IS_XMM_REG(d) ? OPSZ_16 : OPSZ_32;
    /* Debug opnd_get_reg evaluates its operand twice. Allocate each spill once.
     * A second register only stages indices. */
    opnd_t mask_xmm = scalar_tmp(dc, &s, instr);
    reg_id_t m = opnd_get_reg(mask_xmm);
    opnd_t mask = opnd_create_reg(reg_resize_to_opsz(m, width));
    opnd_t tmp_xmm = opnd_create_null(), tmp = opnd_create_null();
    reg_id_t t = DR_REG_NULL;
    if (split || IS_HIGH_YMM_REG(idx)) {
        tmp_xmm = scalar_tmp(dc, &s, instr);
        t = opnd_get_reg(tmp_xmm);
        tmp = opnd_create_reg(reg_resize_to_opsz(t, width));
    }
    reg_id_t spill = DR_REG_NULL;
    if (split || IS_HIGH_YMM_REG(reg_resize_to_opsz(d, OPSZ_32))) {
        opnd_t result_xmm = scalar_tmp(dc, &s, instr);
        spill = opnd_get_reg(result_xmm);
    }
    for (int part = 0; part < (split ? 2 : 1); ++part) {
        vector_mask(dc, &s.seq, k, part, !dd, mask);
        opnd_t addr = mem;
        reg_id_t selected = reg_resize_to_opsz(idx, width);
        if (IS_HIGH_YMM_REG(idx) || part) {
            if (dq && !IS_HIGH_YMM_REG(idx)) {
                instrlist_append(&s.seq, INSTR_CREATE_vextracti128(dc, tmp_xmm,
                                 opnd_create_reg(idx), OPND_CREATE_INT8(1)));
            } else {
                opnd_size_t size = dq ? OPSZ_16 : width;
                ushort slot = TLS_ZMM_idx_SLOT(TO_YMM_REG_INDEX(idx)) + part * (dq ? SIZE_OF_XMM : SIZE_OF_YMM);
                instrlist_append(&s.seq, RESTORE_SIMD_FROM_SIZED_TLS(dc, reg_resize_to_opsz(t, size), slot, size));
            }
            selected = opnd_get_reg(tmp);
        }
        opnd_replace_reg(&addr, index, selected);
        opnd_t dst = vector_part(dest, width, part);
        opnd_t result = dst;
        if (!opnd_is_reg(dst)) {
            result = opnd_create_reg(reg_resize_to_opsz(spill, width));
            instrlist_append(&s.seq, INSTR_CREATE_vmovdqu(dc, result, dst));
        }
        instrlist_append(&s.seq, instr_create_2dst_2src(dc, op, result, mask, addr, mask));
        if (!opnd_is_reg(dst)) {
            opnd_set_size(&dst, OPSZ_32);
            instrlist_append(&s.seq, INSTR_CREATE_vmovdqu(dc, dst, opnd_create_reg(XMM_TO_YMM(spill))));
        }
    }
    /* The completed AVX2 gather leaves the entire mask vector zero. */
    instrlist_append(&s.seq, INSTR_CREATE_vmovq(dc, OPND_TLS_FIELD_SZ(TLS_K_idx_SLOT(TO_K_REG_INDEX(k)), OPSZ_8),
                                             mask_xmm));
    if (!split) {
        reg_id_t r = reg_resize_to_opsz(d, OPSZ_32);
        instrlist_append(&s.seq, SAVE_SIMD_TO_SIZED_TLS(dc, XMM_TO_YMM(m),
                         TLS_ZMM_idx_SLOT(TO_YMM_REG_INDEX(r)) + SIZE_OF_YMM, OPSZ_32));
    }
    return restore_spills(dc, &s, ilist, instr);
}

/* Both QD and QPS gather raw dwords. DR sizes the vector operands by the
 * index vector, although the CPU writes only half as many destination bytes.
 */
instr_t *
rw_func_vpgatherqd(dcontext_t *dc, instrlist_t *ilist, instr_t *instr, app_pc instr_start)
{
    opnd_t mem = instr_get_src(instr, 1);
    reg_id_t index = opnd_get_index(mem);
    reg_id_t idx = reg_resize_to_opsz(index, OPSZ_32);
    reg_id_t dst = reg_resize_to_opsz(opnd_get_reg(instr_get_dst(instr, 0)), OPSZ_32);
    ushort kslot = TLS_K_idx_SLOT(TO_K_REG_INDEX(opnd_get_reg(instr_get_src(instr, 0))));
    ushort dslot = TLS_ZMM_idx_SLOT(TO_YMM_REG_INDEX(dst));
    bool split = IS_ZMM_REG(index);
    opnd_size_t vl = IS_XMM_REG(index) ? OPSZ_16 : OPSZ_32;
    /* A split gather stages its halves through a scratch register: gathering the
     * second half into the destination itself would leave that half's lanes in
     * the low half of the register a fault reports and a restart reads.
     */
    bool scratch = split || IS_HIGH_YMM_REG(dst);
    reg_id_t result = scratch ? find_available_spill_ymm_avoiding(idx, dst, DR_REG_NULL) : dst;
    reg_id_t mask = find_available_spill_ymm_avoiding_variadic(3, idx, result, dst);
    /* tmp only stages indices from TLS. */
    bool staged = split || IS_HIGH_YMM_REG(idx);
    reg_id_t tmp = staged ? find_available_spill_ymm_avoiding_variadic(4, idx, result, mask, dst) : DR_REG_NULL;
    reg_id_t spills[3] = { mask };
    int nspill = 1;
    if (staged)
        spills[nspill++] = tmp;
    if (scratch)
        spills[nspill++] = result;
    instrlist_t seq;
    instrlist_init(&seq);
    for (int i = 0; i < nspill; ++i)
        instrlist_append(&seq, SAVE_SIMD_TO_SIZED_TLS(dc, spills[i],
                         TLS_ZMM_idx_SLOT(TO_YMM_REG_INDEX(spills[i])), OPSZ_32));
    if (split && !IS_HIGH_YMM_REG(dst))
        instrlist_append(&seq, SAVE_SIMD_TO_SIZED_TLS(dc, dst, dslot, OPSZ_32));

    for (int part = 0; part < (split ? 2 : 1); ++part) {
        /* Shift k[4*part+i] into the sign bit of each AVX2 mask lane. */
        opnd_t counts = opnd_create_rel_addr(&consts->dword_counts[4 * part], OPSZ_16);
        opnd_t bits = opnd_create_reg(YMM_TO_XMM(mask));
        instrlist_append(&seq, INSTR_CREATE_vpbroadcastd(dc, bits, OPND_TLS_FIELD_SZ(kslot, OPSZ_4)));
        instrlist_append(&seq, INSTR_CREATE_vpsllvd(dc, bits, bits, counts));

        opnd_t addr = mem;
        if (part != 0 || IS_HIGH_YMM_REG(idx)) {
            instrlist_append(&seq, RESTORE_SIMD_FROM_SIZED_TLS(dc, tmp,
                             TLS_ZMM_idx_SLOT(TO_YMM_REG_INDEX(idx)) + part * SIZE_OF_YMM, OPSZ_32));
            opnd_replace_reg(&addr, index, reg_resize_to_opsz(tmp, vl));
        } else if (split)
            opnd_replace_reg(&addr, index, idx);
        if (split || IS_HIGH_YMM_REG(dst))
            instrlist_append(&seq, RESTORE_SIMD_FROM_SIZED_TLS(dc, YMM_TO_XMM(result),
                             dslot + part * SIZE_OF_XMM, OPSZ_16));
        instrlist_append(&seq, INSTR_CREATE_vpgatherqd(dc, opnd_create_reg(reg_resize_to_opsz(result, vl)),
                         addr, opnd_create_reg(reg_resize_to_opsz(mask, vl))));
        if (split)
            instrlist_append(&seq, SAVE_SIMD_TO_SIZED_TLS(dc, YMM_TO_XMM(result),
                             dslot + part * SIZE_OF_XMM, OPSZ_16));
    }
    if (split && !IS_HIGH_YMM_REG(dst))
        instrlist_append(&seq, RESTORE_SIMD_FROM_SIZED_TLS(dc, dst, dslot, OPSZ_32));
    if (!split && IS_HIGH_YMM_REG(dst))
        instrlist_append(&seq, SAVE_SIMD_TO_SIZED_TLS(dc, result, dslot, OPSZ_32));
    /* A completed AVX2 gather has cleared its entire vector mask. */
    instrlist_append(&seq, INSTR_CREATE_vmovq(dc, OPND_TLS_FIELD_SZ(kslot, OPSZ_8),
                                             opnd_create_reg(YMM_TO_XMM(mask))));
    instrlist_append(&seq, SAVE_SIMD_TO_SIZED_TLS(dc, mask, dslot + SIZE_OF_YMM, OPSZ_32));
    for (int i = 0; i < nspill; ++i)
        instrlist_append(&seq, RESTORE_SIMD_FROM_SIZED_TLS(dc, spills[i],
                         TLS_ZMM_idx_SLOT(TO_YMM_REG_INDEX(spills[i])), OPSZ_32));
    instrlist_remove(ilist, instr);
    instr_destroy(dc, instr);
    return instrlist_first(&seq);
}

instr_t *
rw_func_broadcast(dcontext_t *dc, instrlist_t *ilist, instr_t *instr, app_pc instr_start)
{
    scalar_seq_t s = { 0 };
    instrlist_init(&s.seq);
    int op = instr_get_opcode(instr);
    bool qword = op == OP_vpbroadcastq || op == OP_vbroadcastsd;
    reg_id_t k = opnd_get_reg(instr_get_src(instr, 0));
    opnd_t src = instr_get_src(instr, 1);
    opnd_t dst = instr_get_dst(instr, 0);
    reg_id_t d = opnd_get_reg(dst);
    opnd_size_t width = IS_XMM_REG(d) ? OPSZ_16 : OPSZ_32;
    opnd_t x = scalar_tmp(dc, &s, instr);
    opnd_t splat = opnd_create_reg(reg_resize_to_opsz(opnd_get_reg(x), width));
    opnd_t mask = opnd_create_null(), tmp = opnd_create_null();
    if (k != DR_REG_K0) {
        opnd_t m = scalar_tmp(dc, &s, instr);
        opnd_t t = scalar_tmp(dc, &s, instr);
        mask = opnd_create_reg(reg_resize_to_opsz(opnd_get_reg(m), width));
        tmp = opnd_create_reg(reg_resize_to_opsz(opnd_get_reg(t), width));
        if (opnd_is_memory_reference(src)) {
            int lanes = opnd_size_in_bytes(opnd_get_size(dst)) / (qword ? 8 : 4);
            src = masked_scalar_load(dc, &s.seq, src, k, lanes, qword, m, x);
        }
    }
    if (opnd_is_reg(src) && reg_is_gpr(opnd_get_reg(src))) {
        instrlist_append(&s.seq, instr_create_1dst_1src(dc, qword ? OP_vmovq : OP_vmovd, x, src));
        src = x;
    } else if (opnd_is_reg(src) && IS_HIGH_XMM_REG(opnd_get_reg(src))) {
        src = OPND_TLS_FIELD_SZ(TLS_ZMM_idx_SLOT(TO_XMM_REG_INDEX(opnd_get_reg(src))), qword ? OPSZ_8 : OPSZ_4);
    }
    instrlist_append(&s.seq, instr_create_1dst_1src(dc, qword ? OP_vpbroadcastq : OP_vpbroadcastd, splat, src));
    for (int part = 0; part < (IS_ZMM_REG(d) ? 2 : 1); ++part) {
        opnd_t dest = vector_part(dst, width, part);
        opnd_t value = splat;
        if (k != DR_REG_K0) {
            vector_mask(dc, &s.seq, k, part, qword, mask);
            if (is_avx512_zero_mask(instr))
                instrlist_append(&s.seq, INSTR_CREATE_vpxor(dc, tmp, tmp, tmp));
            else
                instrlist_append(&s.seq, INSTR_CREATE_vmovdqu(dc, tmp, dest));
            instrlist_append(&s.seq, instr_create_1dst_3src(dc, qword ? OP_vblendvpd : OP_vblendvps,
                                                           tmp, tmp, splat, mask));
            value = tmp;
        }
        if (!opnd_is_reg(dest) && width == OPSZ_16) {
            opnd_set_size(&dest, OPSZ_32);
            value = opnd_create_reg(XMM_TO_YMM(opnd_get_reg(value)));
        }
        instrlist_append(&s.seq, INSTR_CREATE_vmovdqu(dc, dest, value));
    }
    if (!IS_ZMM_REG(d)) {
        reg_id_t r = reg_resize_to_opsz(d, OPSZ_32);
        instrlist_append(&s.seq, INSTR_CREATE_vpxor(dc, x, x, x));
        instrlist_append(&s.seq, SAVE_SIMD_TO_SIZED_TLS(dc, XMM_TO_YMM(opnd_get_reg(x)),
                         TLS_ZMM_idx_SLOT(TO_YMM_REG_INDEX(r)) + SIZE_OF_YMM, OPSZ_32));
    }
    return restore_spills(dc, &s, ilist, instr);
}

static opnd_t
mask_xmm(opnd_t vec)
{
    return opnd_create_reg(reg_resize_to_opsz(opnd_get_reg(vec), OPSZ_16));
}

static opnd_t
mask_mem_part(opnd_t mem, uint offset, opnd_size_t size)
{
    if (opnd_is_rel_addr(mem))
        return opnd_create_far_rel_addr(opnd_get_segment(mem), (byte *)opnd_get_addr(mem) + offset, size);
    if (opnd_is_abs_addr(mem) && !opnd_is_base_disp(mem))
        return opnd_create_far_abs_addr(opnd_get_segment(mem), (byte *)opnd_get_addr(mem) + offset, size);
    opnd_set_size(&mem, size);
    opnd_set_disp(&mem, opnd_get_disp(mem) + offset);
    return mem;
}

/* Address the low 256 bits of registers 0-15 directly. All other halves
 * are backed by TLS, independently of which physical register is scratch. */
static opnd_t
mask_vector_part(opnd_t vec, uint offset, opnd_size_t size)
{
    if (!opnd_is_reg(vec))
        return mask_mem_part(vec, offset, size);
    reg_id_t reg = opnd_get_reg(vec);
    uint index = TO_ZMM_REG_INDEX(reg_resize_to_opsz(reg, OPSZ_64));
    if (index < 16 && offset == 0)
        return opnd_create_reg(reg_resize_to_opsz(reg, size));
    return OPND_TLS_FIELD_SZ(TLS_ZMM_idx_SLOT(index) + offset, size);
}

/* Keep RAX available as an address register while using BT to guard
 * individual memory references. Never push into the application's red zone. */
static void
mask_save_flags(dcontext_t *dc, instrlist_t *seq)
{
    instrlist_append(seq, SAVE_TO_TLS(dc, DR_REG_RAX, TLS_REG2_SLOT));
    dr_save_arith_flags_to_xax(dc, seq, NULL);
    instrlist_append(seq, SAVE_TO_TLS(dc, DR_REG_RAX, TLS_REG3_SLOT));
    instrlist_append(seq, RESTORE_FROM_TLS(dc, DR_REG_RAX, TLS_REG2_SLOT));
}

static void
mask_restore_flags(dcontext_t *dc, instrlist_t *seq)
{
    instrlist_append(seq, RESTORE_FROM_TLS(dc, DR_REG_RAX, TLS_REG3_SLOT));
    dr_restore_arith_flags_from_xax(dc, seq, NULL);
    instrlist_append(seq, RESTORE_FROM_TLS(dc, DR_REG_RAX, TLS_REG2_SLOT));
}

/* AVX2 lacks fault-suppressing byte and word loads/stores. Only touch
 * active elements, even when an inactive lane lies on an unmapped page. */
static void
mask_narrow_memory(dcontext_t *dc, instrlist_t *seq, opnd_t mem, opnd_t vec, opnd_t tmp, opnd_t k,
                   uint offset, uint width, bool store)
{
    /* A conversion can read or write less than one XMM. Ignore mask bits
     * beyond the actual memory tuple, even if they are set. */
    uint bytes = MIN(opnd_size_in_bytes(opnd_get_size(vec)),
                     opnd_size_in_bytes(opnd_get_size(mem)) - offset);
    mask_save_flags(dc, seq);
    for (uint pos = 0; pos < bytes; pos += 16) {
        opnd_t part = mask_xmm(pos == 0 ? vec : tmp);
        if (!store)
            instrlist_append(seq, INSTR_CREATE_vpxor(dc, part, part, part));
        else if (pos != 0)
            instrlist_append(seq, INSTR_CREATE_vextracti128(dc, part, vec, OPND_CREATE_INT8(1)));
        for (uint i = 0; i < 16 && pos + i < bytes; i += width) {
            instr_t *skip = INSTR_CREATE_label(dc);
            uint addr = offset + pos + i;
            opnd_t lane = mask_mem_part(mem, addr, opnd_size_from_bytes(width));
            opnd_t index = OPND_CREATE_INT8(i / width);
            instrlist_append(seq, INSTR_CREATE_bt(dc, mask_slot(k, OPSZ_8), OPND_CREATE_INT8(addr / width)));
            instrlist_meta_append(seq, INSTR_CREATE_jcc(dc, OP_jnb, opnd_create_instr(skip)));
            if (store)
                instrlist_append(seq, instr_create_1dst_2src(dc, width == 1 ? OP_vpextrb : OP_vpextrw, lane, part, index));
            else
                instrlist_append(seq, instr_create_1dst_3src(dc, width == 1 ? OP_vpinsrb : OP_vpinsrw, part, part, lane, index));
            instrlist_append(seq, skip);
        }
        if (!store && pos != 0)
            instrlist_append(seq, INSTR_CREATE_vinserti128(dc, vec, vec, part, OPND_CREATE_INT8(1)));
    }
    mask_restore_flags(dc, seq);
}

static void
mask_address(dcontext_t *dc, instrlist_t *seq, opnd_t ptr, opnd_t mem);

/* Rewritten masked stores write one element or part at a time, so one that
 * faults on its second page has already changed the first; hardware
 * changes nothing. Unless the operand lies within one page, read and write
 * back each active element in ascending order before the real stores: the
 * first fault then comes before any change, on the page hardware reports.
 * packed: the active elements are stored contiguously (compress). */
static void
mask_store_guard(dcontext_t *dc, instrlist_t *seq, opnd_t mem, opnd_t k, uint width, uint bytes,
                 bool packed, opnd_t tmp)
{
    if ((opnd_is_rel_addr(mem) || opnd_is_abs_addr(mem)) &&
        ((ptr_uint_t)opnd_get_addr(mem) & (PAGE_SIZE - 1)) <= PAGE_SIZE - bytes)
        return;
    instr_t *done = INSTR_CREATE_label(dc);
    opnd_t rax = opnd_create_reg(DR_REG_RAX), x = mask_xmm(tmp);
    mask_save_flags(dc, seq);
    mask_address(dc, seq, rax, mem);
    instrlist_append(seq, INSTR_CREATE_and(dc, opnd_create_reg(DR_REG_EAX), OPND_CREATE_INT32(PAGE_SIZE - 1)));
    instrlist_append(seq, INSTR_CREATE_cmp(dc, opnd_create_reg(DR_REG_EAX), OPND_CREATE_INT32(PAGE_SIZE - bytes)));
    instrlist_meta_append(seq, INSTR_CREATE_jcc(dc, OP_jbe, opnd_create_instr(done)));
    /* The page test overwrote RAX, which mem may use as base or index. */
    instrlist_append(seq, RESTORE_FROM_TLS(dc, DR_REG_RAX, TLS_REG2_SLOT));
    if (packed)
        mask_address(dc, seq, rax, mem);
    opnd_size_t size = opnd_size_from_bytes(width);
    for (uint i = 0; i < bytes; i += width) {
        instr_t *skip = INSTR_CREATE_label(dc);
        opnd_t lane = packed ? opnd_create_far_base_disp(opnd_get_segment(mem), DR_REG_RAX, DR_REG_NULL, 0, 0, size)
                             : mask_mem_part(mem, i, size);
        if (opnd_get_reg(k) != DR_REG_K0) {
            instrlist_append(seq, INSTR_CREATE_bt(dc, mask_slot(k, OPSZ_8), OPND_CREATE_INT8(i / width)));
            instrlist_meta_append(seq, INSTR_CREATE_jcc(dc, OP_jnb, opnd_create_instr(skip)));
        }
        if (width < 4) {
            opnd_t zero = OPND_CREATE_INT8(0);
            instrlist_append(seq, instr_create_1dst_3src(dc, width == 1 ? OP_vpinsrb : OP_vpinsrw, x, x, lane, zero));
            instrlist_append(seq, instr_create_1dst_2src(dc, width == 1 ? OP_vpextrb : OP_vpextrw, lane, x, zero));
        } else {
            int move = width == 4 ? OP_vmovd : OP_vmovq;
            instrlist_append(seq, instr_create_1dst_1src(dc, move, x, lane));
            instrlist_append(seq, instr_create_1dst_1src(dc, move, lane, x));
        }
        if (packed)
            instrlist_append(seq, INSTR_CREATE_lea(dc, rax, OPND_CREATE_MEM_lea(DR_REG_RAX, DR_REG_NULL, 0, width)));
        instrlist_append(seq, skip);
    }
    instrlist_append(seq, done);
    mask_restore_flags(dc, seq);
}

static void
mask_expand(dcontext_t *dc, instrlist_t *seq, opnd_t k, uint offset, uint width, opnd_t mask)
{
    void *pattern = width == 1 ? (void *)consts->sel_bytes : width == 2 ? (void *)consts->sel_words :
        width == 4 ? (void *)consts->sel_dwords : (void *)(consts->sel_qwords + offset / 8);
    int eq = width == 1 ? OP_vpcmpeqb : width == 2 ? OP_vpcmpeqw : width == 4 ? OP_vpcmpeqd : OP_vpcmpeqq;
    int off = TLS_K_idx_SLOT(TO_K_REG_INDEX(opnd_get_reg(k))) + offset / width / 8;
    opnd_t bits = opnd_create_rel_addr(pattern, opnd_get_size(mask));
    instrlist_append(seq, INSTR_CREATE_vpbroadcastd(dc, mask, OPND_TLS_FIELD_SZ(off, OPSZ_4)));
    if (width < 4)
        instrlist_append(seq, INSTR_CREATE_vpshufb(dc, mask, mask,
                                                   opnd_create_rel_addr((byte *)pattern + 32, opnd_get_size(mask))));
    instrlist_append(seq, INSTR_CREATE_vpand(dc, mask, mask, bits));
    instrlist_append(seq, instr_create_1dst_2src(dc, eq, mask, mask, bits));
}

static void
mask_load_operand(dcontext_t *dc, instrlist_t *seq, opnd_t src, opnd_t k, uint offset, uint width,
                  opnd_t dst, opnd_t mask, opnd_t tmp)
{
    bool masked = opnd_get_reg(k) != DR_REG_K0 && !opnd_is_reg(src);
    opnd_size_t size = opnd_get_size(dst);
    if (!opnd_is_reg(src) && opnd_size_in_bytes(opnd_get_size(src)) == width) {
        /* A broadcast reads one scalar if any lane is active. */
        instr_t *skip = INSTR_CREATE_label(dc);
        if (masked) {
            mask_save_flags(dc, seq);
            uint lanes = opnd_size_in_bytes(size) / width;
            uint active = ((1U << lanes) - 1) << (offset / width);
            instrlist_append(seq, INSTR_CREATE_vpxor(dc, dst, dst, dst));
            instrlist_append(seq, INSTR_CREATE_test(dc, mask_slot(k, OPSZ_4), OPND_CREATE_INT32(active)));
            instrlist_meta_append(seq, INSTR_CREATE_jcc(dc, OP_jz, opnd_create_instr(skip)));
        }
        instrlist_append(seq, instr_create_1dst_1src(dc, width == 4 ? OP_vpbroadcastd : OP_vpbroadcastq, dst, src));
        instrlist_append(seq, skip);
        if (masked)
            mask_restore_flags(dc, seq);
    } else if (!masked) {
        instrlist_append(seq, INSTR_CREATE_vmovdqu(dc, dst, mask_vector_part(src, offset, size)));
    } else {
        /* Callers write the first part's result before reading the second.
         * Read the second part's active elements into tmp, which the masked
         * paths clobber anyway, so a fault there comes before any write. */
        bool probe = offset == 0 && opnd_size_in_bytes(opnd_get_size(src)) == 64;
        if (width < 4) {
            mask_narrow_memory(dc, seq, src, dst, tmp, k, offset, width, false);
            if (probe)
                mask_narrow_memory(dc, seq, src, tmp, tmp, k, 32, width, false);
            return;
        }
        for (uint part = offset; part <= (probe ? 32 : offset); part += 32) {
            opnd_t to = part == offset ? dst : tmp, mem = mask_mem_part(src, part, size);
            mask_expand(dc, seq, k, part, width, mask);
            instrlist_append(seq, width == 4 ? INSTR_CREATE_vpmaskmovd(dc, to, mask, mem)
                                             : INSTR_CREATE_vpmaskmovq(dc, to, mask, mem));
        }
        if (probe)
            mask_expand(dc, seq, k, offset, width, mask);
    }
}

/* VEX.128 zeroes the physical YMM high lane. All other upper lanes live in TLS. */
static void
mask_zero_upper(dcontext_t *dc, instrlist_t *seq, opnd_t dst, uint bytes, opnd_t tmp)
{
    if (bytes == 64 || !opnd_is_reg(dst))
        return;
    opnd_t xmm = mask_xmm(tmp);
    instrlist_append(seq, INSTR_CREATE_vpxor(dc, xmm, xmm, xmm));
    if (bytes == 16 && !opnd_is_reg(mask_vector_part(dst, 0, OPSZ_16)))
        instrlist_append(seq, INSTR_CREATE_vmovdqu(dc, mask_vector_part(dst, 16, OPSZ_16), xmm));
    opnd_t ymm = opnd_create_reg(reg_resize_to_opsz(opnd_get_reg(tmp), OPSZ_32));
    instrlist_append(seq, INSTR_CREATE_vmovdqu(dc, mask_vector_part(dst, 32, OPSZ_32), ymm));
}

static void
mask_merge(dcontext_t *dc, instrlist_t *seq, opnd_t value, opnd_t inactive, bool zero,
           opnd_t mask, opnd_t tmp)
{
    if (zero)
        instrlist_append(seq, INSTR_CREATE_vpand(dc, value, value, mask));
    else {
        instrlist_append(seq, INSTR_CREATE_vmovdqu(dc, tmp, inactive));
        instrlist_append(seq, INSTR_CREATE_vpblendvb(dc, value, tmp, value, mask));
    }
}

static void
mask_address(dcontext_t *dc, instrlist_t *seq, opnd_t ptr, opnd_t mem)
{
    if (opnd_is_rel_addr(mem) || opnd_is_abs_addr(mem))
        instrlist_append(seq, INSTR_CREATE_mov_imm(dc, ptr, OPND_CREATE_INTPTR(opnd_get_addr(mem))));
    else {
        opnd_set_size(&mem, OPSZ_lea);
        instrlist_append(seq, INSTR_CREATE_lea(dc, ptr, mem));
    }
}

static void
mask_check_alignment(dcontext_t *dc, instrlist_t *seq, opnd_t mem, uint bytes,
                     uint width, opnd_t k, opnd_t tmp);

instr_t *
rw_func_stream(dcontext_t *dc, instrlist_t *ilist, instr_t *instr, app_pc instr_start)
{
    /* DR models both VEX and EVEX VMOVNTDQA with memory in the dst slot,
     * just like the streaming stores. Only VMOVNTDQA writes the register. */
    int op = instr_get_opcode(instr);
    bool load = op == OP_vmovntdqa;
    opnd_t mem = instr_get_dst(instr, 0), vec = instr_get_src(instr, 0);
    uint bytes = opnd_size_in_bytes(opnd_get_size(vec));
    instrlist_t seq;
    instrlist_init(&seq);
    opnd_t tmp;
    mask_spill_vectors(dc, &seq, instr, &tmp, 1, bytes == 16);
    /* Two aligned YMM accesses can still violate ZMM alignment. Fault before
     * either half touches memory, even if the second page is inaccessible. */
    if (bytes == 64)
        mask_check_alignment(dc, &seq, mem, bytes, bytes, opnd_create_reg(DR_REG_K0), tmp);
    opnd_size_t size = opnd_get_size(tmp);
    for (uint offset = 0; offset < bytes; offset += 32) {
        opnd_t part = mask_vector_part(vec, offset, size);
        opnd_t reg = opnd_is_reg(part) ? part : tmp;
        if (!load && !opnd_is_reg(part))
            instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, reg, part));
        instrlist_append(&seq, instr_create_1dst_1src(dc, op, mask_mem_part(mem, offset, size), reg));
        if (load && !opnd_is_reg(part))
            instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, part, reg));
    }
    if (load)
        mask_zero_upper(dc, &seq, vec, bytes, tmp);
    mask_restore_vectors(dc, &seq, &tmp, 1);
    instrlist_remove(ilist, instr);
    instr_destroy(dc, instr);
    return seq.first;
}

/* Fold the write mask onto the input tuple. An element is read if any
 * copy is selected; the rest may lie on an inaccessible page. */
static void
broadcast_tuple(dcontext_t *dc, instrlist_t *seq, opnd_t src, opnd_t k, uint width,
                uint bytes, opnd_t value, opnd_t mask, opnd_t tmp)
{
    uint tuple = opnd_is_reg(src) ? 8 : opnd_size_in_bytes(opnd_get_size(src));
    opnd_t lo = mask_xmm(value);
    if (opnd_is_reg(src)) {
        opnd_t input = mask_vector_part(src, 0, OPSZ_16);
        if (!opnd_is_reg(input))
            opnd_set_size(&input, OPSZ_8);
        instrlist_append(seq, INSTR_CREATE_vpbroadcastq(dc, value, input));
        return;
    }
    if (opnd_get_reg(k) == DR_REG_K0) {
        int op = tuple == 8 ? OP_vpbroadcastq : tuple == 16 ? OP_vbroadcasti128 : OP_vmovdqu;
        instrlist_append(seq, instr_create_1dst_1src(dc, op, value, src));
        return;
    }
    mask_expand(dc, seq, k, 0, width, mask);
    if (bytes == 64) {
        mask_expand(dc, seq, k, 32, width, value);
        instrlist_append(seq, INSTR_CREATE_vpor(dc, mask, mask, value));
    }
    if (tuple < 32) {
        if (bytes >= 32)
            instrlist_append(seq, INSTR_CREATE_vextracti128(dc, lo, mask, OPND_CREATE_INT8(1)));
        mask = mask_xmm(mask);
        if (bytes >= 32)
            instrlist_append(seq, INSTR_CREATE_vpor(dc, mask, mask, lo));
        if (tuple == 8) {
            instrlist_append(seq, INSTR_CREATE_vpsrldq(dc, lo, OPND_CREATE_INT8(8), mask));
            instrlist_append(seq, INSTR_CREATE_vpor(dc, mask, mask, lo));
            instrlist_append(seq, INSTR_CREATE_vmovq(dc, mask, mask));
            opnd_set_size(&src, OPSZ_16);
        }
    }
    opnd_t load = tuple == 32 ? value : lo;
    instrlist_append(seq, width == 4 ? INSTR_CREATE_vpmaskmovd(dc, load, mask, src)
                                     : INSTR_CREATE_vpmaskmovq(dc, load, mask, src));
    if (tuple == 8)
        instrlist_append(seq, INSTR_CREATE_vpbroadcastq(dc, value, lo));
    else if (tuple == 16)
        instrlist_append(seq, INSTR_CREATE_vinserti128(dc, value, value, lo, OPND_CREATE_INT8(1)));
}

instr_t *
rw_func_broadcast_group(dcontext_t *dc, instrlist_t *ilist, instr_t *instr, app_pc instr_start)
{
    int op = instr_get_opcode(instr);
    bool from_k = op == OP_vpbroadcastmb2q || op == OP_vpbroadcastmw2d;
    opnd_t k = from_k ? opnd_create_reg(DR_REG_K0) : instr_get_src(instr, 0);
    opnd_t src = instr_get_src(instr, (from_k ? 0 : 1)), dst = instr_get_dst(instr, 0);
    bool masked = opnd_get_reg(k) != DR_REG_K0;
    uint bytes = opnd_size_in_bytes(opnd_get_size(dst));
    uint width = op == OP_vpbroadcastb ? 1 : op == OP_vpbroadcastw ? 2 :
        op == OP_vbroadcastf64x2 || op == OP_vbroadcastf64x4 ||
        op == OP_vbroadcasti64x2 || op == OP_vbroadcasti64x4 ? 8 : 4;
    instrlist_t seq;
    instrlist_init(&seq);
    opnd_t regs[4] = { 0 };
    int count = masked ? 4 : 1;
    mask_spill_vectors(dc, &seq, instr, regs, count, bytes == 16);
    opnd_t value = regs[0], mask = regs[1], tmp = regs[2], x = mask_xmm(value);
    if (from_k) {
        bool byte_mask = op == OP_vpbroadcastmb2q;
        instrlist_append(&seq, instr_create_1dst_1src(dc, byte_mask ? OP_vpbroadcastb : OP_vpbroadcastw,
                                                       value, mask_slot(src, byte_mask ? OPSZ_1 : OPSZ_2)));
        instrlist_append(&seq, instr_create_1dst_2src(dc, byte_mask ? OP_vpsrlq : OP_vpsrld, value,
                                                       OPND_CREATE_INT8(byte_mask ? 56 : 16), value));
    } else if (width < 4) {
        bool guarded = masked && !opnd_is_reg(src);
        instr_t *skip = NULL;
        if (guarded) {
            skip = INSTR_CREATE_label(dc);
            mask_save_flags(dc, &seq);
            instrlist_append(&seq, INSTR_CREATE_vpxor(dc, x, x, x));
            opnd_t active = mask_slot(k, opnd_size_from_bytes(bytes / width / 8));
            instrlist_append(&seq, INSTR_CREATE_cmp(dc, active, OPND_CREATE_INT8(0)));
            instrlist_meta_append(&seq, INSTR_CREATE_jcc(dc, OP_jz, opnd_create_instr(skip)));
        }
        if (opnd_is_reg(src) && reg_is_gpr(opnd_get_reg(src))) {
            instrlist_append(&seq, INSTR_CREATE_vmovd(dc, x, src));
            src = x;
        } else if (opnd_is_reg(src) && IS_HIGH_XMM_REG(opnd_get_reg(src)))
            src = OPND_TLS_FIELD_SZ(TLS_ZMM_idx_SLOT(TO_XMM_REG_INDEX(opnd_get_reg(src))), opnd_size_from_bytes(width));
        instrlist_append(&seq, instr_create_1dst_1src(dc, op, value, src));
        if (guarded) {
            instrlist_append(&seq, skip);
            mask_restore_flags(dc, &seq);
        }
    } else
        broadcast_tuple(dc, &seq, src, k, width, bytes, value, mask, tmp);
    for (uint offset = 0; offset < bytes; offset += 32) {
        opnd_t out = mask_vector_part(dst, offset, opnd_get_size(value));
        opnd_t result = value;
        if (masked) {
            result = regs[3];
            instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, result, value));
            mask_expand(dc, &seq, k, offset, width, mask);
            mask_merge(dc, &seq, result, out, is_avx512_zero_mask(instr), mask, tmp);
        }
        instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, out, result));
    }
    mask_zero_upper(dc, &seq, dst, bytes, value);
    mask_restore_vectors(dc, &seq, regs, count);
    instrlist_remove(ilist, instr);
    instr_destroy(dc, instr);
    return seq.first;
}

/* Narrow register results always clear the unused high bytes, including
 * for merge masking. Memory tuples can be as short as two bytes. */
static void
narrow_store(dcontext_t *dc, instrlist_t *seq, instr_t *instr, uint bytes, uint width,
             opnd_t value, opnd_t mask, opnd_t tmp)
{
    opnd_t dst = instr_get_dst(instr, 0), k = instr_get_src(instr, 0);
    bool masked = opnd_get_reg(k) != DR_REG_K0;
    if (bytes < 32) {
        value = mask_xmm(value);
        mask = mask_xmm(mask);
        tmp = mask_xmm(tmp);
    }
    opnd_size_t size = opnd_get_size(value);
    if (opnd_is_reg(dst)) {
        opnd_t out = mask_vector_part(dst, 0, size);
        if (masked) {
            mask_expand(dc, seq, k, 0, width, mask);
            mask_merge(dc, seq, value, out, is_avx512_zero_mask(instr), mask, tmp);
        }
        if (bytes < 16) {
            opnd_t shift = OPND_CREATE_INT8(16 - bytes);
            instrlist_append(seq, INSTR_CREATE_vpslldq(dc, value, shift, value));
            instrlist_append(seq, INSTR_CREATE_vpsrldq(dc, value, shift, value));
        }
        instrlist_append(seq, INSTR_CREATE_vmovdqu(dc, out, value));
        mask_zero_upper(dc, seq, dst, opnd_size_in_bytes(size), tmp);
    } else if (masked && width < 4) {
        mask_store_guard(dc, seq, dst, k, width, bytes, false, tmp);
        mask_narrow_memory(dc, seq, dst, value, tmp, k, 0, width, true);
    } else if (masked) {
        mask_expand(dc, seq, k, 0, width, mask);
        if (bytes == 8)
            instrlist_append(seq, INSTR_CREATE_vmovq(dc, mask, mask));
        opnd_set_size(&dst, size);
        instrlist_append(seq, INSTR_CREATE_vpmaskmovd(dc, dst, value, mask));
    } else if (bytes == 2)
        instrlist_append(seq, INSTR_CREATE_vpextrw(dc, dst, value, OPND_CREATE_INT8(0)));
    else
        instrlist_append(seq, instr_create_1dst_1src(dc, bytes == 4 ? OP_vmovd : bytes == 8 ? OP_vmovq : OP_vmovdqu,
                                                    dst, value));
}

instr_t *
rw_func_narrow(dcontext_t *dc, instrlist_t *ilist, instr_t *instr, app_pc instr_start)
{
    int op = instr_get_opcode(instr);
    bool sign = op >= OP_vpmovsdb && op <= OP_vpmovswb;
    bool uns = op >= OP_vpmovusdb && op <= OP_vpmovuswb;
    uint from = op == OP_vpmovwb || op == OP_vpmovswb || op == OP_vpmovuswb ? 2 :
        op == OP_vpmovdb || op == OP_vpmovdw || op == OP_vpmovsdb || op == OP_vpmovsdw ||
        op == OP_vpmovusdb || op == OP_vpmovusdw ? 4 : 8;
    uint to = op == OP_vpmovqd || op == OP_vpmovsqd || op == OP_vpmovusqd ? 4 :
        op == OP_vpmovqw || op == OP_vpmovsqw || op == OP_vpmovusqw || op == OP_vpmovdw ||
        op == OP_vpmovsdw || op == OP_vpmovusdw ? 2 : 1;
    opnd_t src = instr_get_src(instr, 1);
    uint bytes = opnd_size_in_bytes(opnd_get_size(src));
    instrlist_t seq;
    instrlist_init(&seq);
    opnd_t r[4];
    mask_spill_vectors(dc, &seq, instr, r, 4, bytes == 16);
    opnd_t limit = r[2], tmp = r[3], order = OPND_CREATE_INT8((int8_t)0xd8);
    int parts = bytes == 64 ? 2 : 1;
    for (int i = 0; i < parts; ++i)
        instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, r[i], mask_vector_part(src, i * 32, opnd_get_size(r[i]))));
    for (uint width = from; width > to; width /= 2) {
        for (int i = 0; i < parts; ++i) {
            opnd_t v = r[i];
            if (width == 8) {
                /* AVX2 has no qword pack. Clamp before gathering the low dwords. */
                if (sign) {
                    instrlist_append(&seq, INSTR_CREATE_vpcmpeqd(dc, limit, limit, limit));
                    instrlist_append(&seq, INSTR_CREATE_vpsrlq(dc, limit, OPND_CREATE_INT8(33), limit));
                    instrlist_append(&seq, INSTR_CREATE_vpcmpgtq(dc, tmp, v, limit));
                    instrlist_append(&seq, INSTR_CREATE_vpblendvb(dc, v, v, limit, tmp));
                    instrlist_append(&seq, INSTR_CREATE_vpcmpeqd(dc, tmp, tmp, tmp));
                    instrlist_append(&seq, INSTR_CREATE_vpxor(dc, limit, limit, tmp));
                    instrlist_append(&seq, INSTR_CREATE_vpcmpgtq(dc, tmp, limit, v));
                    instrlist_append(&seq, INSTR_CREATE_vpblendvb(dc, v, v, limit, tmp));
                } else if (uns) {
                    instrlist_append(&seq, INSTR_CREATE_vpxor(dc, limit, limit, limit));
                    instrlist_append(&seq, INSTR_CREATE_vpsrlq(dc, tmp, OPND_CREATE_INT8(32), v));
                    instrlist_append(&seq, INSTR_CREATE_vpcmpgtq(dc, tmp, tmp, limit));
                    instrlist_append(&seq, INSTR_CREATE_vpor(dc, v, v, tmp));
                }
                instrlist_append(&seq, INSTR_CREATE_vpshufd(dc, v, v, order));
            } else if (!sign) {
                /* PACKUS treats inputs as signed. First constrain each input
                 * to the target's unsigned range, or truncate by masking. */
                instrlist_append(&seq, INSTR_CREATE_vpcmpeqd(dc, limit, limit, limit));
                instrlist_append(&seq, instr_create_1dst_2src(dc, width == 4 ? OP_vpsrld : OP_vpsrlw,
                                                              limit, OPND_CREATE_INT8(width * 4), limit));
                int clamp = !uns ? OP_vpand : width == 4 ? OP_vpminud : OP_vpminuw;
                instrlist_append(&seq, instr_create_1dst_2src(dc, clamp, v, v, limit));
            }
        }
        int pack = width == 8 ? OP_vpunpcklqdq : width == 4 ? (sign ? OP_vpackssdw : OP_vpackusdw)
                                                             : (sign ? OP_vpacksswb : OP_vpackuswb);
        instrlist_append(&seq, instr_create_1dst_2src(dc, pack, r[0], r[0], r[parts - 1]));
        /* PACK interleaves the two halves at 128-bit lane boundaries. */
        if (bytes != 16)
            instrlist_append(&seq, INSTR_CREATE_vpermq(dc, r[0], r[0], order));
        parts = 1;
    }
    narrow_store(dc, &seq, instr, bytes / from * to, to, r[0], limit, tmp);
    mask_restore_vectors(dc, &seq, r, 4);
    instrlist_remove(ilist, instr);
    instr_destroy(dc, instr);
    return seq.first;
}

/* F16C converts eight floats at once. Collect all half words before writing
 * the destination: it may alias either half of the wide operand. */
instr_t *
rw_func_half_fp(dcontext_t *dc, instrlist_t *ilist, instr_t *instr, app_pc instr_start)
{
    bool narrow = instr_get_opcode(instr) == OP_vcvtps2ph;
    bool sae = instr_get_prefix_flag(instr, PREFIX_EVEX_b);
    opnd_t src = instr_get_src(instr, 1), dst = instr_get_dst(instr, 0), k = instr_get_src(instr, 0);
    bool masked = opnd_get_reg(k) != DR_REG_K0;
    uint bytes = opnd_size_in_bytes(opnd_get_size(narrow ? src : dst));
    instrlist_t seq;
    instrlist_init(&seq);
    opnd_t regs[5];
    mask_spill_vectors(dc, &seq, instr, regs, 5, bytes == 16);
    opnd_t wide = regs[0], part = mask_xmm(regs[1]), mask = regs[2], tmp = regs[3];
    opnd_t half = bytes == 64 ? regs[4] : mask_xmm(regs[4]);
    opnd_size_t size = opnd_get_size(half);
    if (sae)
        fp_sae(dc, &seq, instr, part, false);
    if (!narrow) {
        if (masked && !opnd_is_reg(src))
            mask_narrow_memory(dc, &seq, src, half, tmp, k, 0, 2, false);
        else if (bytes == 16 && !opnd_is_reg(src))
            instrlist_append(&seq, INSTR_CREATE_vmovq(dc, half, src));
        else
            instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, half, mask_vector_part(src, 0, size)));
        if (masked && opnd_is_reg(src)) {
            opnd_t m = bytes == 64 ? mask : mask_xmm(mask);
            mask_expand(dc, &seq, k, 0, 2, m);
            instrlist_append(&seq, INSTR_CREATE_vpand(dc, half, half, m));
        }
    }
    for (uint offset = 0; offset < bytes; offset += 32) {
        /* DR's Wh_x names the register at the wide vector length, even
         * though F16C reads or writes only its low half. */
        opnd_t fp = mask_vector_part(narrow ? src : dst, offset, opnd_get_size(wide));
        if (masked)
            mask_expand(dc, &seq, k, offset, 4, mask);
        if (narrow) {
            instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, wide, fp));
            if (masked)
                instrlist_append(&seq, INSTR_CREATE_vpand(dc, wide, wide, mask));
            opnd_t imm = OPND_CREATE_INT8(opnd_get_immed_int(instr_get_src(instr, 2)) & 7);
            instrlist_append(&seq, INSTR_CREATE_vcvtps2ph(dc, offset ? regs[1] : regs[4], wide, imm));
            if (offset)
                instrlist_append(&seq, INSTR_CREATE_vinserti128(dc, half, half, part, OPND_CREATE_INT8(1)));
        } else {
            if (offset)
                instrlist_append(&seq, INSTR_CREATE_vextracti128(dc, part, half, OPND_CREATE_INT8(1)));
            instrlist_append(&seq, INSTR_CREATE_vcvtph2ps(dc, wide, offset ? regs[1] : regs[4]));
            if (masked && !is_avx512_zero_mask(instr))
                mask_merge(dc, &seq, wide, fp, false, mask, tmp);
            instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, fp, wide));
        }
    }
    if (sae)
        fp_sae(dc, &seq, instr, part, true);
    if (narrow)
        narrow_store(dc, &seq, instr, bytes / 2, 2, half, mask, tmp);
    else
        mask_zero_upper(dc, &seq, dst, bytes, wide);
    mask_restore_vectors(dc, &seq, regs, 5);
    instrlist_remove(ilist, instr);
    instr_destroy(dc, instr);
    return seq.first;
}

/* Load the whole narrow source before overwriting an aliased destination.
 * For VL=128 there are only two source dwords, even for broadcast masks. */
static void
load_dword_pair(dcontext_t *dc, instrlist_t *seq, opnd_t src, opnd_t k, opnd_t value,
                opnd_t mask, opnd_t tmp)
{
    bool broadcast = opnd_get_size(src) == OPSZ_4;
    if (opnd_get_reg(k) == DR_REG_K0) {
        instrlist_append(seq, instr_create_1dst_1src(dc, broadcast ? OP_vpbroadcastd : OP_vmovq, value, src));
        return;
    }
    mask_expand(dc, seq, k, 0, 4, mask);
    instrlist_append(seq, INSTR_CREATE_vmovq(dc, mask, mask));
    if (broadcast) {
        instrlist_append(seq, INSTR_CREATE_vpsrldq(dc, tmp, OPND_CREATE_INT8(4), mask));
        instrlist_append(seq, INSTR_CREATE_vpor(dc, mask, mask, tmp));
        instrlist_append(seq, INSTR_CREATE_vpslldq(dc, mask, OPND_CREATE_INT8(12), mask));
        instrlist_append(seq, INSTR_CREATE_vpsrldq(dc, mask, OPND_CREATE_INT8(12), mask));
    }
    opnd_set_size(&src, OPSZ_16);
    instrlist_append(seq, INSTR_CREATE_vpmaskmovd(dc, value, mask, src));
    if (broadcast)
        instrlist_append(seq, INSTR_CREATE_vpbroadcastd(dc, value, value));
}

instr_t *
rw_func_widen(dcontext_t *dc, instrlist_t *ilist, instr_t *instr, app_pc instr_start)
{
    int op = instr_get_opcode(instr);
    int form = op >= OP_vpmovzxbw ? op - OP_vpmovzxbw + OP_vpmovsxbw : op;
    uint from = form <= OP_vpmovsxbq ? 1 : form == OP_vpmovsxdq ? 4 : 2;
    uint to = form == OP_vpmovsxbw ? 2 : form == OP_vpmovsxbd || form == OP_vpmovsxwd ? 4 : 8;
    opnd_t k = instr_get_src(instr, 0), src = instr_get_src(instr, 1), dst = instr_get_dst(instr, 0);
    uint bytes = opnd_size_in_bytes(opnd_get_size(dst)), tuple = bytes / to * from;
    bool masked = opnd_get_reg(k) != DR_REG_K0;
    bool stage = bytes == 64 || (masked && !opnd_is_reg(src));
    instrlist_t seq;
    instrlist_init(&seq);
    opnd_t r[4] = { 0 };
    int count = masked ? 4 : stage ? 2 : 1;
    mask_spill_vectors(dc, &seq, instr, r, count, bytes == 16);
    opnd_t value = r[0], mask = r[2], tmp = r[3];
    opnd_t input;
    if (stage) {
        /* Capture both halves before overwriting an aliased source. Guard
         * memory by input lane, including tuples shorter than an XMM. */
        opnd_t data = tuple == 32 ? r[1] : mask_xmm(r[1]);
        input = mask_xmm(data);
        if (opnd_is_reg(src))
            instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, data, mask_vector_part(src, 0, opnd_get_size(data))));
        else {
            opnd_set_size(&src, opnd_size_from_bytes(tuple));
            if (!masked)
                instrlist_append(&seq, instr_create_1dst_1src(dc, tuple == 8 ? OP_vmovq : OP_vmovdqu, data, src));
            else if (from < 4)
                mask_narrow_memory(dc, &seq, src, data, tmp, k, 0, from, false);
            else if (tuple == 8)
                load_dword_pair(dc, &seq, src, k, data, mask, tmp);
            else
                mask_load_operand(dc, &seq, src, k, 0, from, data, tuple == 32 ? mask : mask_xmm(mask),
                                  tuple == 32 ? tmp : mask_xmm(tmp));
        }
    } else {
        input = mask_vector_part(src, 0, OPSZ_16);
        if (!opnd_is_reg(input))
            opnd_set_size(&input, opnd_size_from_bytes(tuple));
    }
    for (uint offset = 0; offset < bytes; offset += 32) {
        if (offset && tuple == 32)
            instrlist_append(&seq, INSTR_CREATE_vextracti128(dc, input, r[1], OPND_CREATE_INT8(1)));
        else if (offset)
            instrlist_append(&seq, INSTR_CREATE_vpsrldq(dc, input, OPND_CREATE_INT8(tuple / 2), input));
        opnd_t out = mask_vector_part(dst, offset, opnd_get_size(value));
        bool direct = !masked && opnd_is_reg(out);
        /* DR models VEX.256 sources as a partial read of a YMM register. */
        opnd_t part = opnd_is_reg(input) ? mask_vector_part(input, 0, opnd_get_size(value)) : input;
        instrlist_append(&seq, instr_create_1dst_1src(dc, op, direct ? out : value, part));
        if (masked) {
            mask_expand(dc, &seq, k, offset, to, mask);
            mask_merge(dc, &seq, value, out, is_avx512_zero_mask(instr), mask, tmp);
        }
        if (!direct)
            instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, out, value));
    }
    mask_zero_upper(dc, &seq, dst, bytes, value);
    mask_restore_vectors(dc, &seq, r, count);
    instrlist_remove(ilist, instr);
    instr_destroy(dc, instr);
    return seq.first;
}

static void
fp_splat_dword(dcontext_t *dc, instrlist_t *seq, opnd_t dst, uint value)
{
    opnd_t slot = OPND_TLS_FIELD_SZ(TLS_REG2_SLOT, OPSZ_4);
    instrlist_append(seq, INSTR_CREATE_mov_st(dc, slot, OPND_CREATE_INT32((int32_t)value)));
    instrlist_append(seq, INSTR_CREATE_vpbroadcastd(dc, dst, slot));
}

/* Compact a qword predicate to the dword lanes of a narrowing result. */
static opnd_t
compact_predicate(dcontext_t *dc, instrlist_t *seq, opnd_t mask)
{
    opnd_t order = OPND_CREATE_INT8((int8_t)0xd8);
    instrlist_append(seq, INSTR_CREATE_vpshufd(dc, mask, mask, order));
    if (opnd_get_size(mask) == OPSZ_32)
        instrlist_append(seq, INSTR_CREATE_vpermq(dc, mask, mask, order));
    return mask_xmm(mask);
}

/* AVX2 only converts signed qwords one at a time. Read the input lanes
 * from one TLS snapshot and assemble pairs in registers. Reloading a whole
 * vector after separate scalar stores would stall on store forwarding. */
static void
convert_qwords(dcontext_t *dc, instrlist_t *seq, opnd_t *r, bool to_fp,
               bool single, bool truncate)
{
    opnd_t in = r[0], out = r[1];
    opnd_t a = mask_xmm(in), b = mask_xmm(r[3]), lo = mask_xmm(out);
    opnd_size_t size = opnd_get_size(out);
    int count = opnd_size_in_bytes(size) / 8;
    int base = TLS_ZMM_idx_SLOT(1);
    int stride = !to_fp && single ? 4 : 8;
    opnd_size_t lane = stride == 4 ? OPSZ_4 : OPSZ_8;
    opnd_t rax = opnd_create_reg(DR_REG_RAX);
    if (!to_fp)
        instrlist_append(seq, SAVE_TO_TLS(dc, DR_REG_RAX, TLS_REG3_SLOT));
    instrlist_append(seq, INSTR_CREATE_vmovdqu(dc, OPND_TLS_FIELD_SZ(base, size), in));
    for (int i = 0; i < count; i += 2) {
        opnd_t first = OPND_TLS_FIELD_SZ(base + stride * i, lane);
        opnd_t second = OPND_TLS_FIELD_SZ(base + stride * (i + 1), lane);
        opnd_t pair = i == 0 ? lo : a;
        if (to_fp) {
            int op = single ? OP_vcvtsi2ss : OP_vcvtsi2sd;
            instrlist_append(seq, instr_create_1dst_2src(dc, op, a, a, first));
            instrlist_append(seq, instr_create_1dst_2src(dc, op, b, b, second));
            instrlist_append(seq, instr_create_1dst_2src(dc, single ? OP_vunpcklps : OP_vunpcklpd, pair, a, b));
        } else {
            int op = truncate ? (single ? OP_vcvttss2si : OP_vcvttsd2si)
                              : (single ? OP_vcvtss2si : OP_vcvtsd2si);
            instrlist_append(seq, instr_create_1dst_1src(dc, op, rax, first));
            instrlist_append(seq, INSTR_CREATE_vmovq(dc, pair, rax));
            instrlist_append(seq, instr_create_1dst_1src(dc, op, rax, second));
            instrlist_append(seq, INSTR_CREATE_vpinsrq(dc, pair, pair, rax, OPND_CREATE_INT8(1)));
        }
    }
    if (!to_fp)
        instrlist_append(seq, RESTORE_FROM_TLS(dc, DR_REG_RAX, TLS_REG3_SLOT));
    if (to_fp && single)
        instrlist_append(seq, count == 2 ? INSTR_CREATE_vmovq(dc, lo, lo)
                                         : INSTR_CREATE_vpunpcklqdq(dc, lo, lo, a));
    else if (count == 4)
        instrlist_append(seq, INSTR_CREATE_vinserti128(dc, out, out, a, OPND_CREATE_INT8(1)));
}

static void
packed_to_int(dcontext_t *dc, instrlist_t *seq, opnd_t *r, bool single, bool wide,
              bool uns, bool truncate)
{
    opnd_t x = r[0], out = r[1], high = r[2], exp = r[3], bound = out;
    if (uns) {
        /* Classify after rounding, but convert the original fraction for MXCSR.
         * Only values in the top valid binade need the signed-limit bias. */
        int bias = single ? 127 : 1023;
        opnd_t shift = OPND_CREATE_INT8(single ? 23 : 52);
        if (single && wide && opnd_get_size(x) == OPSZ_16)
            instrlist_append(seq, INSTR_CREATE_vmovq(dc, x, x));
        if (!truncate)
            instrlist_append(seq, instr_create_1dst_2src(dc, single ? OP_vroundps : OP_vroundpd,
                                                         exp, x, OPND_CREATE_INT8(12)));
        instrlist_append(seq, instr_create_1dst_2src(dc, single ? OP_vpsrld : OP_vpsrlq,
                                                     exp, shift, truncate ? x : exp));
        if (!single)
            instrlist_append(seq, INSTR_CREATE_vpshufd(dc, exp, exp, OPND_CREATE_INT8((int8_t)0xa0)));
        fp_splat_dword(dc, seq, bound, (single ? 256 : 2048) + bias - 1);
        instrlist_append(seq, INSTR_CREATE_vpcmpgtd(dc, high, exp, bound));
        instrlist_append(seq, INSTR_CREATE_vpor(dc, x, x, high)); /* negative integer -> NaN */
        fp_splat_dword(dc, seq, bound, bias + (wide ? 63 : 31));
        instrlist_append(seq, INSTR_CREATE_vpcmpeqd(dc, high, exp, bound));
        instrlist_append(seq, instr_create_1dst_2src(dc, single ? OP_vpslld : OP_vpsllq, bound, shift, bound));
        instrlist_append(seq, INSTR_CREATE_vpand(dc, exp, x, high));
        instrlist_append(seq, instr_create_1dst_2src(dc, single ? OP_vsubps : OP_vsubpd, exp, exp, bound));
        instrlist_append(seq, INSTR_CREATE_vpblendvb(dc, x, x, exp, high));
    }
    if (wide)
        convert_qwords(dc, seq, r, false, single, truncate);
    else {
        int op = truncate ? (single ? OP_vcvttps2dq : OP_vcvttpd2dq)
                          : (single ? OP_vcvtps2dq : OP_vcvtpd2dq);
        instrlist_append(seq, instr_create_1dst_1src(dc, op, out, x));
    }
    if (!uns)
        return;
    if (single && wide)
        instrlist_append(seq, INSTR_CREATE_vpmovsxdq(dc, high, high));
    else if (!single && !wide) {
        high = compact_predicate(dc, seq, high);
        out = mask_xmm(out);
        exp = mask_xmm(exp);
    }
    /* Turn the signed indefinite into all ones, then put the bias back. */
    instrlist_append(seq, INSTR_CREATE_vpxor(dc, exp, exp, exp));
    instrlist_append(seq, instr_create_1dst_2src(dc, wide ? OP_vpcmpgtq : OP_vpcmpgtd, exp, exp, out));
    instrlist_append(seq, INSTR_CREATE_vpor(dc, out, out, exp));
    instrlist_append(seq, instr_create_1dst_2src(dc, wide ? OP_vpsllq : OP_vpslld, high,
                                                 OPND_CREATE_INT8(wide ? 63 : 31), high));
    instrlist_append(seq, INSTR_CREATE_vpor(dc, out, out, high));
}

instr_t *
rw_func_packed_convert(dcontext_t *dc, instrlist_t *ilist, instr_t *instr, app_pc instr_start)
{
    int op = instr_get_opcode(instr);
    bool truncate = op >= OP_vcvttpd2qq && op <= OP_vcvttps2uqq;
    int cvt = truncate ? op - OP_vcvttpd2qq + OP_vcvtpd2qq : op;
    bool to_int = cvt >= OP_vcvtpd2qq && cvt <= OP_vcvtps2uqq;
    bool to_qq = to_int && cvt != OP_vcvtpd2udq && cvt != OP_vcvtps2udq;
    bool from_qq = op == OP_vcvtqq2pd || op == OP_vcvtqq2ps || op == OP_vcvtuqq2pd || op == OP_vcvtuqq2ps;
    bool widen = op == OP_vcvtdq2pd || op == OP_vcvtudq2pd || op == OP_vcvtps2pd ||
                 cvt == OP_vcvtps2qq || cvt == OP_vcvtps2uqq;
    bool narrow = op == OP_vcvtpd2ps || op == OP_vcvtpd2dq || op == OP_vcvttpd2dq ||
                  cvt == OP_vcvtpd2udq || op == OP_vcvtqq2ps || op == OP_vcvtuqq2ps;
    uint width = narrow || to_qq || from_qq || widen ? 8 : 4;
    opnd_t k = instr_get_src(instr, 0), src = instr_get_src(instr, 1), dst = instr_get_dst(instr, 0);
    bool masked = opnd_get_reg(k) != DR_REG_K0;
    bool sae = opnd_is_reg(src) && instr_get_prefix_flag(instr, PREFIX_EVEX_b);
    uint bytes = opnd_size_in_bytes(opnd_get_size(dst));
    instrlist_t seq;
    instrlist_init(&seq);
    opnd_t r[5];
    mask_spill_vectors(dc, &seq, instr, r, 5, bytes == 16);
    opnd_t in = r[0], out = r[1], mask = r[2], tmp = r[3], half = r[4];
    opnd_size_t size = opnd_get_size(in);
    if (sae)
        fp_sae(dc, &seq, instr, mask_xmm(tmp), false);
    if (widen) {
        opnd_t h = bytes == 64 ? half : mask_xmm(half);
        opnd_t m = bytes == 64 ? mask : mask_xmm(mask);
        opnd_t t = bytes == 64 ? tmp : mask_xmm(tmp);
        if (bytes == 16 && !opnd_is_reg(src))
            load_dword_pair(dc, &seq, src, k, h, m, t);
        else
            mask_load_operand(dc, &seq, src, k, 0, 4, h, m, t);
        if (masked) {
            mask_expand(dc, &seq, k, 0, 4, m);
            instrlist_append(&seq, INSTR_CREATE_vpand(dc, h, h, m));
        }
    }
    for (uint offset = 0; offset < bytes; offset += 32) {
        if (widen) {
            if (offset)
                instrlist_append(&seq, INSTR_CREATE_vextracti128(dc, mask_xmm(in), half, OPND_CREATE_INT8(1)));
            else
                instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, mask_xmm(in), mask_xmm(half)));
        } else {
            mask_load_operand(dc, &seq, src, k, offset, width, in, mask, tmp);
            if (masked) {
                mask_expand(dc, &seq, k, offset, width, mask);
                instrlist_append(&seq, INSTR_CREATE_vpand(dc, in, in, mask));
            }
        }
        if (to_int) {
            bool uns = cvt != OP_vcvtps2qq && cvt != OP_vcvtpd2qq;
            packed_to_int(dc, &seq, r, cvt >= OP_vcvtps2qq, to_qq, uns, truncate);
        } else if (from_qq) {
            bool uns = op == OP_vcvtuqq2pd || op == OP_vcvtuqq2ps;
            if (uns)
                prepare_unsigned_qwords(dc, &seq, in, mask, tmp, narrow);
            convert_qwords(dc, &seq, r, true, narrow, false);
            if (uns) {
                opnd_t m = narrow ? compact_predicate(dc, &seq, mask) : mask;
                opnd_t f = narrow ? mask_xmm(out) : out;
                instrlist_append(&seq, instr_create_1dst_2src(dc, narrow ? OP_vpaddd : OP_vpaddq, f, f, m));
            }
        } else if (op == OP_vcvtudq2pd) {
            /* Signed conversion is exact. Add 2^32 only for negative dwords. */
            opnd_t bias = OPND_TLS_FIELD_SZ(TLS_ZMM_idx_SLOT(0), OPSZ_4);
            instrlist_append(&seq, INSTR_CREATE_vcvtdq2pd(dc, out, in));
            instrlist_append(&seq, INSTR_CREATE_vpsrad(dc, in, OPND_CREATE_INT8(31), in));
            instrlist_append(&seq, INSTR_CREATE_vpmovsxdq(dc, in, in));
            instrlist_append(&seq, INSTR_CREATE_mov_st(dc, bias, OPND_CREATE_INT32(0x41f00000)));
            instrlist_append(&seq, INSTR_CREATE_vpbroadcastd(dc, tmp, bias));
            instrlist_append(&seq, INSTR_CREATE_vpsllq(dc, tmp, OPND_CREATE_INT8(32), tmp));
            instrlist_append(&seq, INSTR_CREATE_vpand(dc, tmp, tmp, in));
            instrlist_append(&seq, INSTR_CREATE_vaddpd(dc, out, out, tmp));
        } else if (op == OP_vcvtudq2ps) {
            /* Both 16-bit pieces are exact floats. Only the last add rounds. */
            instrlist_append(&seq, INSTR_CREATE_vpsrld(dc, tmp, OPND_CREATE_INT8(16), in));
            instrlist_append(&seq, INSTR_CREATE_vpslld(dc, tmp, OPND_CREATE_INT8(15), tmp));
            instrlist_append(&seq, INSTR_CREATE_vcvtdq2ps(dc, tmp, tmp));
            instrlist_append(&seq, INSTR_CREATE_vaddps(dc, tmp, tmp, tmp));
            instrlist_append(&seq, INSTR_CREATE_vpslld(dc, in, OPND_CREATE_INT8(16), in));
            instrlist_append(&seq, INSTR_CREATE_vpsrld(dc, in, OPND_CREATE_INT8(16), in));
            instrlist_append(&seq, INSTR_CREATE_vcvtdq2ps(dc, out, in));
            instrlist_append(&seq, INSTR_CREATE_vaddps(dc, out, out, tmp));
        } else
            instrlist_append(&seq, instr_create_1dst_1src(dc, op, out, in));
        if (narrow) {
            if (offset)
                instrlist_append(&seq, INSTR_CREATE_vinserti128(dc, half, half, mask_xmm(out), OPND_CREATE_INT8(1)));
            else
                instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, mask_xmm(half), mask_xmm(out)));
        } else {
            opnd_t dst_part = mask_vector_part(dst, offset, size);
            if (masked && !is_avx512_zero_mask(instr)) {
                mask_expand(dc, &seq, k, offset, width, mask);
                mask_merge(dc, &seq, out, dst_part, false, mask, tmp);
            }
            instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, dst_part, out));
        }
    }
    if (sae)
        fp_sae(dc, &seq, instr, mask_xmm(tmp), true);
    if (narrow)
        narrow_store(dc, &seq, instr, bytes / 2, 4, half, mask, tmp);
    else
        mask_zero_upper(dc, &seq, dst, bytes, tmp);
    mask_restore_vectors(dc, &seq, r, 5);
    instrlist_remove(ilist, instr);
    instr_destroy(dc, instr);
    return seq.first;
}

/* Keep the significand normal until the last multiply. Splitting a large
 * exponent among several multiplies can flush an intermediate subnormal or
 * round it twice. For doubles the exponent arithmetic uses the low dword. */
static void
scale_fp(dcontext_t *dc, instrlist_t *seq, opnd_t *r, bool single)
{
    opnd_t x = r[0], b = r[1], inf = r[2], tmp = r[3], p = r[4];
    opnd_t special = r[5], factor = r[6], bias = r[7], zero = r[8];
    int left = single ? OP_vpslld : OP_vpsllq, right = single ? OP_vpsrld : OP_vpsrlq;
    int eq = single ? OP_vpcmpeqd : OP_vpcmpeqq, mul = single ? OP_vmulps : OP_vmulpd;
    int fraction = single ? 23 : 52, normal = single ? 127 : 1023;
    opnd_t shift = OPND_CREATE_INT8(fraction);
    instrlist_append(seq, INSTR_CREATE_vpxor(dc, zero, zero, zero));
    fp_splat_dword(dc, seq, bias, normal);
    fp_splat_dword(dc, seq, tmp, 2 * normal + 1);
    instrlist_append(seq, instr_create_1dst_2src(dc, left, inf, shift, tmp));

    /* Normalize subnormals, remembering the extra exponent to subtract. */
    instrlist_append(seq, INSTR_CREATE_vpand(dc, tmp, x, inf));
    instrlist_append(seq, instr_create_1dst_2src(dc, eq, p, tmp, zero));
    fp_splat_dword(dc, seq, tmp, normal + fraction);
    instrlist_append(seq, INSTR_CREATE_vpblendvb(dc, bias, bias, tmp, p));
    instrlist_append(seq, instr_create_1dst_2src(dc, left, factor, shift, bias));

    /* For nonfinite b use a multiplier of +Inf, +0, or the NaN itself.
     * An infinite scale overrides a quiet NaN in x, but not a signaling one. */
    instrlist_append(seq, INSTR_CREATE_vpand(dc, tmp, b, inf));
    instrlist_append(seq, instr_create_1dst_2src(dc, eq, special, tmp, inf));
    instrlist_append(seq, INSTR_CREATE_vpblendvb(dc, factor, factor, b, special));
    instrlist_append(seq, instr_create_1dst_2src(dc, left, tmp, OPND_CREATE_INT8(1), b));
    instrlist_append(seq, instr_create_1dst_2src(dc, left, p, OPND_CREATE_INT8(1), inf));
    instrlist_append(seq, instr_create_1dst_2src(dc, eq, tmp, tmp, p));
    instrlist_append(seq, instr_create_1dst_3src(dc, single ? OP_vblendvps : OP_vblendvpd, p, inf, zero, b));
    instrlist_append(seq, INSTR_CREATE_vpblendvb(dc, factor, factor, p, tmp));
    instrlist_append(seq, INSTR_CREATE_vpandn(dc, b, special, b));
    instrlist_append(seq, instr_create_1dst_2src(dc, right, p, OPND_CREATE_INT8(1), inf));
    instrlist_append(seq, INSTR_CREATE_vpor(dc, p, p, inf));
    instrlist_append(seq, INSTR_CREATE_vpand(dc, special, p, x));
    instrlist_append(seq, instr_create_1dst_2src(dc, eq, special, special, p));
    instrlist_append(seq, INSTR_CREATE_vpand(dc, special, special, tmp));
    instrlist_append(seq, instr_create_1dst_2src(dc, right, p, OPND_CREATE_INT8(1), inf));
    instrlist_append(seq, INSTR_CREATE_vpand(dc, p, p, inf));
    instrlist_append(seq, INSTR_CREATE_vpblendvb(dc, x, x, p, special));
    instrlist_append(seq, instr_create_1dst_2src(dc, mul, x, x, factor));

    /* Round down without raising precision or denormal for the scale.
     * Clamp before the integer conversion, beyond all possible exponents. */
    instrlist_append(seq, instr_create_1dst_2src(dc, single ? OP_vroundps : OP_vroundpd, b, b, OPND_CREATE_INT8(9)));
    fp_splat_dword(dc, seq, tmp, normal + 12);
    instrlist_append(seq, instr_create_1dst_2src(dc, left, tmp, shift, tmp));
    instrlist_append(seq, instr_create_1dst_2src(dc, single ? OP_vminps : OP_vminpd, b, b, tmp));
    instrlist_append(seq, instr_create_1dst_2src(dc, single ? OP_vsubps : OP_vsubpd, tmp, zero, tmp));
    instrlist_append(seq, instr_create_1dst_2src(dc, single ? OP_vmaxps : OP_vmaxpd, b, b, tmp));
    if (single)
        instrlist_append(seq, INSTR_CREATE_vcvttps2dq(dc, b, b));
    else {
        instrlist_append(seq, INSTR_CREATE_vcvttpd2dq(dc, b, b));
        instrlist_append(seq, INSTR_CREATE_vpmovzxdq(dc, b, b));
    }
    instrlist_append(seq, INSTR_CREATE_vpand(dc, p, x, inf));
    instrlist_append(seq, instr_create_1dst_2src(dc, eq, special, p, inf));
    instrlist_append(seq, instr_create_1dst_2src(dc, eq, tmp, p, zero));
    instrlist_append(seq, INSTR_CREATE_vpor(dc, special, special, tmp));
    instrlist_append(seq, instr_create_1dst_2src(dc, right, p, shift, p));
    instrlist_append(seq, INSTR_CREATE_vpaddd(dc, b, b, p));
    instrlist_append(seq, INSTR_CREATE_vpsubd(dc, b, b, bias));
    fp_splat_dword(dc, seq, bias, normal);
    instrlist_append(seq, INSTR_CREATE_vpaddd(dc, b, b, bias));

    /* Split the desired biased exponent between x and a power of two.
     * Both are normal, so only the final multiply can overflow/underflow. */
    fp_splat_dword(dc, seq, tmp, 1);
    instrlist_append(seq, INSTR_CREATE_vpaddd(dc, factor, bias, bias));
    instrlist_append(seq, INSTR_CREATE_vpmaxsd(dc, p, b, tmp));
    instrlist_append(seq, INSTR_CREATE_vpminsd(dc, p, p, factor));
    instrlist_append(seq, INSTR_CREATE_vpsubd(dc, b, b, p));
    instrlist_append(seq, INSTR_CREATE_vpaddd(dc, b, b, bias));
    instrlist_append(seq, INSTR_CREATE_vpmaxsd(dc, b, b, tmp));
    instrlist_append(seq, INSTR_CREATE_vpminsd(dc, b, b, factor));
    instrlist_append(seq, instr_create_1dst_2src(dc, left, b, shift, b));
    instrlist_append(seq, instr_create_1dst_2src(dc, left, p, shift, p));
    instrlist_append(seq, INSTR_CREATE_vpandn(dc, tmp, inf, x));
    instrlist_append(seq, INSTR_CREATE_vpor(dc, p, p, tmp));
    instrlist_append(seq, INSTR_CREATE_vpblendvb(dc, x, p, x, special));
    instrlist_append(seq, instr_create_1dst_2src(dc, mul, x, x, b));
}

/* Each token selects a nibble in both the response and exception tables.
 * FIXUPIMM sets the reported sticky bits and traps on an unmasked one.
 * Part 0 is a whole vector; a 512-bit vector is part 1 then part 2, and
 * part 1 carries its flags to part 2, which raises the trap for both. */
static void
fixup_flags(dcontext_t *dc, instrlist_t *seq, opnd_t token, opnd_t mask, opnd_t csr, opnd_t flags, opnd_t tmp, byte imm,
            bool masked, bool scalar, int part)
{
    uint table = ((imm & 0x10) ? 1 << 4 : 0) | ((imm & 1) ? 4 << 8 : 0) |
        ((imm & 2) ? 1 << 8 : 0) | ((imm & 4) ? 4 << 12 : 0) | ((imm & 8) ? 1 << 12 : 0) |
        ((imm & 0x20) ? 1 << 16 : 0) | ((imm & 0x80) ? 1 << 20 : 0) | ((imm & 0x40) ? 1 << 24 : 0);
    fp_splat_dword(dc, seq, flags, table);
    instrlist_append(seq, INSTR_CREATE_vpsrlvd(dc, flags, flags, token));
    if (masked)
        instrlist_append(seq, INSTR_CREATE_vpand(dc, flags, flags, mask));
    if (!scalar) {
        if (opnd_get_size(flags) == OPSZ_32) {
            instrlist_append(seq, INSTR_CREATE_vextracti128(dc, mask_xmm(tmp), flags, OPND_CREATE_INT8(1)));
            instrlist_append(seq, INSTR_CREATE_vpor(dc, flags, flags, tmp));
        }
        for (int bytes = 8; bytes >= 4; bytes /= 2) {
            instrlist_append(seq, INSTR_CREATE_vpsrldq(dc, tmp, OPND_CREATE_INT8(bytes), flags));
            instrlist_append(seq, INSTR_CREATE_vpor(dc, flags, flags, tmp));
        }
    }
    fp_splat_dword(dc, seq, tmp, 5);
    instrlist_append(seq, INSTR_CREATE_vpand(dc, flags, flags, tmp));
    opnd_t f = mask_xmm(flags), t = mask_xmm(tmp);
    opnd_t carry = OPND_TLS_FIELD_SZ(TLS_ZMM_idx_SLOT(0), OPSZ_4);
    if (part == 1)
        instrlist_append(seq, INSTR_CREATE_vmovd(dc, carry, f));
    if (part == 2) {
        instrlist_append(seq, INSTR_CREATE_vmovd(dc, t, carry));
        instrlist_append(seq, INSTR_CREATE_vpor(dc, f, f, t));
    }
    instrlist_append(seq, INSTR_CREATE_vmovd(dc, t, csr));
    instrlist_append(seq, INSTR_CREATE_vpor(dc, t, t, f));
    instrlist_append(seq, INSTR_CREATE_vmovd(dc, csr, t));
    instrlist_append(seq, INSTR_CREATE_vldmxcsr(dc, csr));
    if (part == 1)
        return;
    /* An unmasked report traps before the destination is written, with every
     * reported flag in MXCSR so the kernel picks the same si_code. Raise #IE
     * with a signaling compare of a NaN and #ZE with a division by zero; for an
     * unreported exception both see normal values and raise nothing. */
    instrlist_append(seq, INSTR_CREATE_vpslld(dc, t, OPND_CREATE_INT8(31), f));
    instrlist_append(seq, INSTR_CREATE_vpsrad(dc, t, OPND_CREATE_INT8(31), t));
    instrlist_append(seq, INSTR_CREATE_vcmpss(dc, t, t, t, OPND_CREATE_INT8(1 /* LT_OS */)));
    instrlist_append(seq, INSTR_CREATE_vpcmpeqd(dc, t, t, t));
    instrlist_append(seq, INSTR_CREATE_vpsrld(dc, t, OPND_CREATE_INT8(2), t));
    instrlist_append(seq, INSTR_CREATE_vpslld(dc, f, OPND_CREATE_INT8(29), f));
    instrlist_append(seq, INSTR_CREATE_vpsrad(dc, f, OPND_CREATE_INT8(31), f));
    instrlist_append(seq, INSTR_CREATE_vpandn(dc, f, f, t));
    instrlist_append(seq, INSTR_CREATE_vdivss(dc, f, t, f));
}

static void
fixup_fp(dcontext_t *dc, instrlist_t *seq, opnd_t *r, opnd_t old, byte imm, bool single, bool scalar, bool masked,
         int part)
{
    static const uint values32[] = {
        0, 0, 0, 0xffc00000, 0xff800000, 0x7f800000, 0, 0x80000000,
        0, 0xbf800000, 0x3f800000, 0x3f000000, 0x42b40000, 0x3fc90fdb, 0x7f7fffff, 0xff7fffff
    };
    static const uint64 values64[] = {
        0, 0, 0, 0xfff8000000000000, 0xfff0000000000000, 0x7ff0000000000000, 0, 0x8000000000000000,
        0, 0xbff0000000000000, 0x3ff0000000000000, 0x3fe0000000000000, 0x4056800000000000,
        0x3ff921fb54442d18, 0x7fefffffffffffff, 0xffefffffffffffff
    };
    opnd_t x = r[0], table = r[1], token = r[2], mask = r[3], tmp = r[4];
    opnd_t mag = r[5], inf = r[6], qnan = r[7], test = r[8], value = r[9];
    opnd_t csr = OPND_TLS_FIELD_SZ(TLS_REG1_SLOT, OPSZ_4);
    int left = single ? OP_vpslld : OP_vpsllq, right = single ? OP_vpsrld : OP_vpsrlq;
    int eq = single ? OP_vpcmpeqd : OP_vpcmpeqq, gt = single ? OP_vpcmpgtd : OP_vpcmpgtq;
    int blend = single ? OP_vblendvps : OP_vblendvpd;
    int fraction = single ? 23 : 52;
    fp_splat_dword(dc, seq, inf, single ? 255 : 2047);
    instrlist_append(seq, instr_create_1dst_2src(dc, left, inf, OPND_CREATE_INT8(fraction), inf));
    instrlist_append(seq, instr_create_1dst_2src(dc, right, qnan, OPND_CREATE_INT8(1), inf));
    instrlist_append(seq, INSTR_CREATE_vpor(dc, qnan, qnan, inf));

    /* DAZ flushes the source to signed zero. Classify using integer bits
     * so neither a denormal nor a signaling NaN raises an FP exception. */
    instrlist_append(seq, INSTR_CREATE_vstmxcsr(dc, csr));
    instrlist_append(seq, INSTR_CREATE_vpbroadcastd(dc, tmp, csr));
    instrlist_append(seq, INSTR_CREATE_vpslld(dc, tmp, OPND_CREATE_INT8(25), tmp));
    instrlist_append(seq, INSTR_CREATE_vpsrad(dc, tmp, OPND_CREATE_INT8(31), tmp));
    instrlist_append(seq, INSTR_CREATE_vpxor(dc, value, value, value));
    instrlist_append(seq, INSTR_CREATE_vpand(dc, test, x, inf));
    instrlist_append(seq, instr_create_1dst_2src(dc, eq, test, test, value));
    instrlist_append(seq, instr_create_1dst_2src(dc, left, mag, OPND_CREATE_INT8(1), x));
    instrlist_append(seq, instr_create_1dst_2src(dc, right, mag, OPND_CREATE_INT8(1), mag));
    instrlist_append(seq, INSTR_CREATE_vpand(dc, tmp, tmp, test));
    instrlist_append(seq, INSTR_CREATE_vpand(dc, tmp, tmp, mag));
    instrlist_append(seq, INSTR_CREATE_vpxor(dc, x, x, tmp));
    instrlist_append(seq, INSTR_CREATE_vpxor(dc, mag, mag, tmp));

    /* Token offsets: negative/positive finite 24/28, infinities 16/20,
     * zero 8, +1 12, signaling/quiet NaN 4/0. */
    fp_splat_dword(dc, seq, token, 28);
    fp_splat_dword(dc, seq, tmp, 24);
    instrlist_append(seq, instr_create_1dst_3src(dc, blend, token, token, tmp, x));
    fp_splat_dword(dc, seq, tmp, 8);
    instrlist_append(seq, instr_create_1dst_2src(dc, eq, test, mag, inf));
    instrlist_append(seq, INSTR_CREATE_vpand(dc, test, test, tmp));
    instrlist_append(seq, INSTR_CREATE_vpsubd(dc, token, token, test));
    instrlist_append(seq, instr_create_1dst_2src(dc, eq, test, mag, value));
    instrlist_append(seq, INSTR_CREATE_vpblendvb(dc, token, token, tmp, test));
    instrlist_append(seq, instr_create_1dst_2src(dc, right, test, OPND_CREATE_INT8(1), inf));
    instrlist_append(seq, INSTR_CREATE_vpand(dc, test, test, inf));
    instrlist_append(seq, instr_create_1dst_2src(dc, eq, test, x, test));
    fp_splat_dword(dc, seq, tmp, 12);
    instrlist_append(seq, INSTR_CREATE_vpblendvb(dc, token, token, tmp, test));
    instrlist_append(seq, instr_create_1dst_2src(dc, gt, test, mag, inf));
    fp_splat_dword(dc, seq, tmp, 4);
    instrlist_append(seq, INSTR_CREATE_vpblendvb(dc, token, token, tmp, test));
    instrlist_append(seq, INSTR_CREATE_vpand(dc, test, mag, qnan));
    instrlist_append(seq, instr_create_1dst_2src(dc, eq, test, test, qnan));
    instrlist_append(seq, INSTR_CREATE_vpandn(dc, token, test, token));
    if (imm)
        fixup_flags(dc, seq, token, mask, csr, value, tmp, imm, masked, scalar, part);

    /* Gather the constant actions. The low nibble in each dword/qword
     * bounds the address, regardless of the application's table contents. */
    instrlist_append(seq, INSTR_CREATE_vpsrlvd(dc, table, table, token));
    opnd_t shift = OPND_CREATE_INT8(single ? 28 : 60);
    instrlist_append(seq, instr_create_1dst_2src(dc, left, table, shift, table));
    instrlist_append(seq, instr_create_1dst_2src(dc, right, table, shift, table));
    instrlist_append(seq, INSTR_CREATE_vpcmpeqd(dc, test, test, test));
    const void *values = single ? (const void *)values32 : (const void *)values64;
    instrlist_append(seq, SAVE_TO_TLS(dc, DR_REG_RAX, TLS_REG2_SLOT));
    instrlist_append(seq, INSTR_CREATE_mov_imm(dc, opnd_create_reg(DR_REG_RAX), OPND_CREATE_INTPTR(values)));
    opnd_t addr = opnd_create_base_disp(DR_REG_RAX, opnd_get_reg(table), single ? 4 : 8, 0, single ? OPSZ_4 : OPSZ_8);
    instrlist_append(seq, instr_create_2dst_2src(dc, single ? OP_vpgatherdd : OP_vpgatherqq, value, test, addr, test));
    instrlist_append(seq, RESTORE_FROM_TLS(dc, DR_REG_RAX, TLS_REG2_SLOT));
    if (!single)
        instrlist_append(seq, INSTR_CREATE_vpshufd(dc, table, table, OPND_CREATE_INT8((sbyte)0xa0)));
    /* Actions 0, 1, 2 and 6 depend on the old destination or input bits. */
    static const byte actions[] = { 0, 1, 2, 6 };
    for (int i = 0; i < BUFFER_SIZE_ELEMENTS(actions); ++i) {
        int action = actions[i];
        fp_splat_dword(dc, seq, tmp, action);
        instrlist_append(seq, INSTR_CREATE_vpcmpeqd(dc, test, table, tmp));
        if (action == 0)
            instrlist_append(seq, INSTR_CREATE_vmovdqu(dc, tmp, old));
        else if (action == 2)
            instrlist_append(seq, INSTR_CREATE_vpor(dc, tmp, x, qnan));
        else if (action == 6) {
            instrlist_append(seq, INSTR_CREATE_vpxor(dc, tmp, mag, x));
            instrlist_append(seq, INSTR_CREATE_vpor(dc, tmp, tmp, inf));
        }
        instrlist_append(seq, INSTR_CREATE_vpblendvb(dc, value, value, action == 1 ? x : tmp, test));
    }
    instrlist_append(seq, INSTR_CREATE_vmovdqu(dc, x, value));
}

static void
range_fp(dcontext_t *dc, instrlist_t *seq, opnd_t *r, bool single, byte imm)
{
    opnd_t a = r[0], b = r[1], ma = r[2], mb = r[3], sign = r[4];
    opnd_t inf = r[5], test = r[6], tmp = r[7], value = r[8], quiet = r[9];
    int left = single ? OP_vpslld : OP_vpsllq, right = single ? OP_vpsrld : OP_vpsrlq;
    int gt = single ? OP_vpcmpgtd : OP_vpcmpgtq, eq = single ? OP_vpcmpeqd : OP_vpcmpeqq;
    int cmp = single ? OP_vcmpps : OP_vcmppd;
    bool max = (imm & 1) != 0;
    instrlist_append(seq, INSTR_CREATE_vpcmpeqd(dc, sign, sign, sign));
    instrlist_append(seq, instr_create_1dst_2src(dc, left, sign, OPND_CREATE_INT8(single ? 31 : 63), sign));
    instrlist_append(seq, INSTR_CREATE_vpandn(dc, ma, sign, a));
    instrlist_append(seq, INSTR_CREATE_vpandn(dc, mb, sign, b));
    fp_splat_dword(dc, seq, inf, single ? 255 : 2047);
    instrlist_append(seq, instr_create_1dst_2src(dc, left, inf, OPND_CREATE_INT8(single ? 23 : 52), inf));

    /* Quiet comparisons raise invalid only for signaling NaNs. An unordered
     * pair selects b unless b is a NaN, in which case a wins. */
    opnd_t x = imm & 2 ? ma : a, y = imm & 2 ? mb : b;
    instrlist_append(seq, instr_create_1dst_3src(dc, cmp, test, x, y, OPND_CREATE_INT8(max ? 30 : 17)));
    instrlist_append(seq, instr_create_1dst_2src(dc, gt, tmp, mb, inf));
    instrlist_append(seq, INSTR_CREATE_vpor(dc, test, test, tmp));
    instrlist_append(seq, INSTR_CREATE_vpblendvb(dc, value, b, a, test));
    if ((imm & 12) == 4) {
        /* Opposite-signed ties, including +/-0, pick - for min and + for max. */
        instrlist_append(seq, instr_create_1dst_3src(dc, cmp, test, x, y, OPND_CREATE_INT8(0)));
        instrlist_append(seq, instr_create_1dst_2src(dc, max ? OP_vpand : OP_vpor, tmp, a, b));
        instrlist_append(seq, INSTR_CREATE_vpblendvb(dc, value, value, tmp, test));
    } else if ((imm & 12) == 12)
        instrlist_append(seq, INSTR_CREATE_vpor(dc, value, value, sign));
    else {
        instrlist_append(seq, INSTR_CREATE_vpandn(dc, value, sign, value));
        if ((imm & 12) == 0) {
            instrlist_append(seq, INSTR_CREATE_vpand(dc, tmp, a, sign));
            instrlist_append(seq, INSTR_CREATE_vpor(dc, value, value, tmp));
        }
    }

    /* A signaling NaN overrides sign control. Process a last for priority. */
    instrlist_append(seq, instr_create_1dst_2src(dc, right, quiet, OPND_CREATE_INT8(1), inf));
    instrlist_append(seq, INSTR_CREATE_vpor(dc, quiet, quiet, inf));
    for (int i = 1; i >= 0; --i) {
        opnd_t mag = i ? mb : ma;
        instrlist_append(seq, instr_create_1dst_2src(dc, gt, test, mag, inf));
        instrlist_append(seq, instr_create_1dst_2src(dc, gt, tmp, quiet, mag));
        instrlist_append(seq, INSTR_CREATE_vpand(dc, test, test, tmp));
        instrlist_append(seq, INSTR_CREATE_vpor(dc, tmp, r[i], quiet));
        instrlist_append(seq, INSTR_CREATE_vpblendvb(dc, value, value, tmp, test));
    }
    /* DAZ affects the selected value as well as the comparison. Preserve
     * its sign without an FP operation that would apply FTZ or raise DE. */
    opnd_t csr = OPND_TLS_FIELD_SZ(TLS_REG1_SLOT, OPSZ_4);
    instrlist_append(seq, INSTR_CREATE_vstmxcsr(dc, csr));
    instrlist_append(seq, INSTR_CREATE_vpbroadcastd(dc, tmp, csr));
    instrlist_append(seq, INSTR_CREATE_vpslld(dc, tmp, OPND_CREATE_INT8(25), tmp));
    instrlist_append(seq, INSTR_CREATE_vpsrad(dc, tmp, OPND_CREATE_INT8(31), tmp));
    instrlist_append(seq, INSTR_CREATE_vpxor(dc, a, a, a));
    instrlist_append(seq, INSTR_CREATE_vpand(dc, test, value, inf));
    instrlist_append(seq, instr_create_1dst_2src(dc, eq, test, test, a));
    instrlist_append(seq, INSTR_CREATE_vpand(dc, test, test, tmp));
    instrlist_append(seq, INSTR_CREATE_vpand(dc, sign, sign, value));
    instrlist_append(seq, INSTR_CREATE_vpblendvb(dc, a, value, sign, test));
}

/* VEX FMA3 has the same destructive destination and operand order as EVEX.
 * Keep that ordering even when the application aliases all three inputs. */
instr_t *
rw_func_vector_fp(dcontext_t *dc, instrlist_t *ilist, instr_t *instr, app_pc instr_start)
{
    int op = instr_get_opcode(instr);
    bool fma = op >= OP_vfmadd132ps && op <= OP_vfnmsub231sd;
    bool scale = op >= OP_vscalefpd && op <= OP_vscalefss;
    bool fixup = op >= OP_vfixupimmpd && op <= OP_vfixupimmss;
    bool range = op >= OP_vrangepd && op <= OP_vrangess;
    bool scalar = op == OP_vscalefss || op == OP_vscalefsd || op == OP_vfixupimmss || op == OP_vfixupimmsd ||
                  op == OP_vrangess || op == OP_vrangesd ||
                  (op >= OP_vfmadd132ss && op <= OP_vfmadd231sd) ||
                  (op >= OP_vfmsub132ss && op <= OP_vfmsub231sd) ||
                  (op >= OP_vfnmadd132ss && op <= OP_vfnmadd231sd) ||
                  (op >= OP_vfnmsub132ss && op <= OP_vfnmsub231sd);
    bool unary = op == OP_vsqrtps || op == OP_vsqrtpd;
    /* FMA opcodes are consecutive single/double pairs. */
    bool single = fma ? (op - OP_vfmadd132ps) % 2 == 0 :
        op == OP_vsqrtps || op == OP_vaddps || op == OP_vsubps || op == OP_vmulps ||
        op == OP_vdivps || op == OP_vminps || op == OP_vmaxps || op == OP_vandps ||
        op == OP_vandnps || op == OP_vorps || op == OP_vxorps || op == OP_vscalefps || op == OP_vscalefss ||
        op == OP_vfixupimmps || op == OP_vfixupimmss || op == OP_vrangeps || op == OP_vrangess;
    opnd_t k = instr_get_src(instr, 0), dst = instr_get_dst(instr, 0);
    int first = fixup || range ? 2 : 1;
    opnd_t right = instr_get_src(instr, unary ? 1 : first + 1);
    bool masked = opnd_get_reg(k) != DR_REG_K0;
    bool sae = opnd_is_reg(right) && instr_get_prefix_flag(instr, PREFIX_EVEX_b);
    byte faults = fixup && !sae ? (byte)opnd_get_immed_int(instr_get_src(instr, 1)) : 0;
    uint width = single ? 4 : 8, bytes = scalar ? 16 : opnd_size_in_bytes(opnd_get_size(dst));
    /* A trap in the upper half of a 512-bit FIXUPIMM must find the destination
     * unchanged, so the lower half's result waits in an extra register. */
    bool defer = faults != 0 && bytes == 64;
    instrlist_t seq;
    instrlist_init(&seq);
    opnd_t regs[11] = { 0 };
    int count = defer ? 11 : fixup || range ? 10 : scale ? 9 : masked ? 5 : fma ? 3 : 2;
    mask_spill_vectors(dc, &seq, instr, regs, count, bytes == 16);
    opnd_t a = regs[0], b = regs[1], result = fma ? regs[2] : a, mask = regs[3], tmp = regs[4];
    opnd_size_t size = opnd_get_size(a);
    if (sae && !fixup)
        fp_sae(dc, &seq, instr, mask_xmm(a), false);
    for (uint offset = 0; offset < bytes; offset += 32) {
        opnd_t out = mask_vector_part(dst, offset, size);
        if (scalar && !opnd_is_reg(right)) {
            if (masked) {
                scalar_mask(dc, &seq, mask, opnd_get_reg(k), single);
                opnd_set_size(&right, OPSZ_16);
                instrlist_append(&seq, single ? INSTR_CREATE_vmaskmovps(dc, b, mask, right)
                                              : INSTR_CREATE_vmaskmovpd(dc, b, mask, right));
            } else
                instrlist_append(&seq, instr_create_1dst_1src(dc, single ? OP_vmovd : OP_vmovq, b, right));
        } else
            mask_load_operand(dc, &seq, right, k, offset, width, b, mask, tmp);
        if (!unary) {
            opnd_t left = mask_vector_part(instr_get_src(instr, first), offset, size);
            instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, a, left));
        }
        if (fma)
            instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, result, out));
        if (masked) {
            /* Do not evaluate inactive sNaNs or divide by inactive zeros. */
            mask_expand(dc, &seq, k, offset, width, mask);
            if (!unary)
                instrlist_append(&seq, INSTR_CREATE_vpand(dc, a, a, mask));
            if (fma)
                instrlist_append(&seq, INSTR_CREATE_vpand(dc, result, result, mask));
            if (op == OP_vdivps || op == OP_vdivpd) {
                opnd_t one = OPND_TLS_FIELD_SZ(TLS_ZMM_idx_SLOT(0), OPSZ_4);
                instrlist_append(&seq, INSTR_CREATE_mov_st(dc, one, OPND_CREATE_INT32(single ? 0x3f800000 : 0x3ff00000)));
                instrlist_append(&seq, INSTR_CREATE_vpbroadcastd(dc, tmp, one));
                if (!single)
                    instrlist_append(&seq, INSTR_CREATE_vpsllq(dc, tmp, OPND_CREATE_INT8(32), tmp));
                instrlist_append(&seq, INSTR_CREATE_vpblendvb(dc, b, tmp, b, mask));
            } else
                instrlist_append(&seq, INSTR_CREATE_vpand(dc, b, b, mask));
        }
        if (fixup)
            fixup_fp(dc, &seq, regs, out, faults, single, scalar, masked, defer ? 1 + offset / 32 : 0);
        else if (scale || range) {
            if (scalar) {
                opnd_t shift = OPND_CREATE_INT8(16 - width);
                instrlist_append(&seq, INSTR_CREATE_vpslldq(dc, a, shift, a));
                instrlist_append(&seq, INSTR_CREATE_vpsrldq(dc, a, shift, a));
                instrlist_append(&seq, INSTR_CREATE_vpslldq(dc, b, shift, b));
                instrlist_append(&seq, INSTR_CREATE_vpsrldq(dc, b, shift, b));
            }
            if (range)
                range_fp(dc, &seq, regs, single, (byte)opnd_get_immed_int(instr_get_src(instr, 1)));
            else
                scale_fp(dc, &seq, regs, single);
            if (masked)
                mask_expand(dc, &seq, k, offset, width, mask);
        } else if (fma)
            instrlist_append(&seq, instr_create_1dst_3src(dc, op, result, a, b, result));
        else if (unary)
            instrlist_append(&seq, instr_create_1dst_1src(dc, op, result, b));
        else
            instrlist_append(&seq, instr_create_1dst_2src(dc, op, result, a, b));
        if (masked)
            mask_merge(dc, &seq, result, out, is_avx512_zero_mask(instr), mask, tmp);
        if (scalar && (masked || !fma)) {
            /* Scalar FMA preserves the old destination's other lanes. */
            opnd_t merge = fma ? out : mask_vector_part(instr_get_src(instr, first), 0, size);
            instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, tmp, merge));
            instrlist_append(&seq, instr_create_1dst_2src(dc, single ? OP_vmovss : OP_vmovsd,
                                                           result, tmp, result));
        }
        instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, defer && offset == 0 ? regs[10] : out, result));
    }
    if (defer)
        instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, mask_vector_part(dst, 0, size), regs[10]));
    if (sae && !fixup)
        fp_sae(dc, &seq, instr, mask_xmm(a), true);
    mask_zero_upper(dc, &seq, dst, bytes, a);
    mask_restore_vectors(dc, &seq, regs, count);
    instrlist_remove(ilist, instr);
    instr_destroy(dc, instr);
    return seq.first;
}

instr_t *
rw_func_vector_lane(dcontext_t *dc, instrlist_t *ilist, instr_t *instr, app_pc instr_start)
{
    int op = instr_get_opcode(instr);
    bool insert = instr_num_srcs(instr) == 4;
    bool qword = op == OP_vextracti64x2 || op == OP_vextracti64x4 || op == OP_vextractf64x2 ||
        op == OP_vextractf64x4 || op == OP_vinserti64x2 || op == OP_vinserti64x4 ||
        op == OP_vinsertf64x2 || op == OP_vinsertf64x4;
    opnd_t k = instr_get_src(instr, 0), src = instr_get_src(instr, 2), dst = instr_get_dst(instr, 0);
    opnd_t lane = insert ? instr_get_src(instr, 3) : dst;
    bool masked = opnd_get_reg(k) != DR_REG_K0;
    uint bytes = opnd_size_in_bytes(opnd_get_size(dst));
    uint chunk = opnd_size_in_bytes(opnd_get_size(lane));
    uint vl = insert ? bytes : IS_ZMM_REG(opnd_get_reg(src)) ? 64 : 32;
    uint start = (opnd_get_immed_int(instr_get_src(instr, 1)) & (vl / chunk - 1)) * chunk;
    instrlist_t seq;
    instrlist_init(&seq);
    opnd_t regs[3];
    int count = masked ? 3 : 1;
    mask_spill_vectors(dc, &seq, instr, regs, count, bytes == 16);
    opnd_t value = regs[0];
    opnd_size_t size = opnd_get_size(value);
    /* Write the high half first: the inserted XMM/YMM can alias the low
     * half of the destination even when selecting lane 2 or 3. */
    for (int offset = bytes == 64 ? 32 : 0; offset >= 0; offset -= 32) {
        opnd_t out = mask_vector_part(dst, offset, size);
        if (insert) {
            bool selected = start / 32 == offset / 32;
            opnd_t base = selected && chunk == 32 ? mask_vector_part(lane, 0, size)
                                                   : mask_vector_part(src, offset, size);
            instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, value, base));
            if (selected && chunk == 16)
                instrlist_append(&seq, INSTR_CREATE_vinserti128(dc, value, value,
                                 mask_vector_part(lane, 0, OPSZ_16), OPND_CREATE_INT8((start / 16) & 1)));
        } else {
            opnd_t low = mask_vector_part(src, 0, OPSZ_32);
            if (start == 16 && opnd_is_reg(low))
                instrlist_append(&seq, INSTR_CREATE_vextracti128(dc, value, low, OPND_CREATE_INT8(1)));
            else
                instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, value, mask_vector_part(src, start, size)));
        }
        if (masked) {
            opnd_t mask = regs[1], tmp = regs[2];
            mask_expand(dc, &seq, k, offset, qword ? 8 : 4, mask);
            if (!opnd_is_reg(dst)) {
                instrlist_append(&seq, qword ? INSTR_CREATE_vpmaskmovq(dc, out, value, mask)
                                             : INSTR_CREATE_vpmaskmovd(dc, out, value, mask));
                continue;
            }
            mask_merge(dc, &seq, value, out, is_avx512_zero_mask(instr), mask, tmp);
        }
        instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, out, value));
    }
    mask_zero_upper(dc, &seq, dst, bytes, value);
    mask_restore_vectors(dc, &seq, regs, count);
    instrlist_remove(ilist, instr);
    instr_destroy(dc, instr);
    return seq.first;
}

/* AVX-512CD uses a dword or qword per result. Subtracting the comparison
 * mask appends a one bit to the doubled accumulator for matching lanes. */
instr_t *
rw_func_conflict_detection(dcontext_t *dc, instrlist_t *ilist, instr_t *instr, app_pc instr_start)
{
    int op = instr_get_opcode(instr);
    bool conflict = op == OP_vpconflictd || op == OP_vpconflictq;
    bool wide = op == OP_vpconflictq || op == OP_vplzcntq;
    int width = wide ? 8 : 4;
    int eq = wide ? OP_vpcmpeqq : OP_vpcmpeqd;
    int sub = wide ? OP_vpsubq : OP_vpsubd;
    opnd_t k = instr_get_src(instr, 0), src = instr_get_src(instr, 1);
    opnd_t dst = instr_get_dst(instr, 0);
    int bytes = opnd_size_in_bytes(opnd_get_size(dst));
    instrlist_t seq;
    instrlist_init(&seq);
    opnd_t r[5];
    int count = conflict ? 4 : 5;
    mask_spill_vectors(dc, &seq, instr, r, count, bytes == 16);
    opnd_t value = r[0], x = r[1], test = r[2], zero = r[3];
    opnd_size_t size = opnd_get_size(value);
    int chunk = opnd_size_in_bytes(size);
    for (int offset = 0; offset < bytes; offset += chunk) {
        opnd_t out = mask_vector_part(dst, offset, size);
        /* Even disabled input lanes participate in later conflict results. */
        opnd_t load_mask = conflict ? opnd_create_reg(DR_REG_K0) : k;
        mask_load_operand(dc, &seq, src, load_mask, offset, width, x, test, zero);
        instrlist_append(&seq, INSTR_CREATE_vpxor(dc, zero, zero, zero));
        instrlist_append(&seq, INSTR_CREATE_vpxor(dc, value, value, value));
        if (conflict) {
            /* Keep the low half intact for high-half comparisons when dst == src. */
            opnd_t saved = OPND_TLS_FIELD_SZ(TLS_ZMM_idx_SLOT(offset / 32), size);
            instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, saved, x));
            for (int i = offset + chunk - 2 * width; i >= 0; i -= width) {
                opnd_t lane = OPND_TLS_FIELD_SZ(TLS_ZMM_idx_SLOT(i / 32) + i % 32, wide ? OPSZ_8 : OPSZ_4);
                instrlist_append(&seq, instr_create_1dst_1src(dc, wide ? OP_vpbroadcastq : OP_vpbroadcastd, test, lane));
                instrlist_append(&seq, instr_create_1dst_2src(dc, eq, test, test, x));
                if (i >= offset) {
                    int earlier = (1 << ((i - offset + width) / 4)) - 1;
                    instrlist_append(&seq, INSTR_CREATE_vpblendd(dc, test, test, zero, OPND_CREATE_INT8(earlier)));
                }
                instrlist_append(&seq, INSTR_CREATE_vpaddd(dc, value, value, value));
                instrlist_append(&seq, instr_create_1dst_2src(dc, sub, value, value, test));
            }
        } else {
            /* Binary search for the first one, keeping each remaining prefix
             * left aligned. An all-zero input needs one extra count. */
            for (int n = width * 4; n; n >>= 1) {
                opnd_t shift = OPND_CREATE_INT8(width * 8 - n);
                instrlist_append(&seq, instr_create_1dst_2src(dc, wide ? OP_vpsrlq : OP_vpsrld, test, shift, x));
                instrlist_append(&seq, instr_create_1dst_2src(dc, eq, test, test, zero));
                instrlist_append(&seq, INSTR_CREATE_vpaddd(dc, value, value, value));
                instrlist_append(&seq, instr_create_1dst_2src(dc, sub, value, value, test));
                instrlist_append(&seq, instr_create_1dst_2src(dc, wide ? OP_vpsllq : OP_vpslld, r[4], OPND_CREATE_INT8(n), x));
                instrlist_append(&seq, INSTR_CREATE_vpblendvb(dc, x, x, r[4], test));
            }
            instrlist_append(&seq, instr_create_1dst_2src(dc, eq, test, x, zero));
            instrlist_append(&seq, instr_create_1dst_2src(dc, sub, value, value, test));
        }
        if (opnd_get_reg(k) != DR_REG_K0) {
            mask_expand(dc, &seq, k, offset, width, test);
            mask_merge(dc, &seq, value, out, is_avx512_zero_mask(instr), test, zero);
        }
        instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, out, value));
    }
    mask_zero_upper(dc, &seq, dst, bytes, value);
    mask_restore_vectors(dc, &seq, r, count);
    instrlist_remove(ilist, instr);
    instr_destroy(dc, instr);
    return seq.first;
}

/* The destination element, not the input element, determines the mask bit.
 * In particular VPMUL[U]DQ consumes a qword per product and ignores its high dword. */
static uint
integer_width(int op)
{
    switch (op) {
    case OP_vpabsb: case OP_vpaddb: case OP_vpsubb: case OP_vpavgb:
    case OP_vpaddsb: case OP_vpaddusb: case OP_vpsubsb: case OP_vpsubusb:
    case OP_vpminsb: case OP_vpminub: case OP_vpmaxsb: case OP_vpmaxub:
    case OP_vpopcntb: case OP_vgf2p8mulb: return 1;
    case OP_vpopcntw:
    case OP_vpabsw: case OP_vpaddw: case OP_vpsubw: case OP_vpavgw:
    case OP_vpaddsw: case OP_vpaddusw: case OP_vpsubsw: case OP_vpsubusw:
    case OP_vpminsw: case OP_vpminuw: case OP_vpmaxsw: case OP_vpmaxuw:
    case OP_vpmullw: case OP_vpmulhw: case OP_vpmulhuw: case OP_vpmulhrsw:
    case OP_vpmaddubsw: return 2;
    case OP_vpdpbusd: case OP_vpdpbusds: case OP_vpdpwssd: case OP_vpdpwssds: case OP_vpopcntd:
    case OP_vpabsd: case OP_vpaddd: case OP_vpsubd: case OP_vpmulld: case OP_vpmaddwd:
    case OP_vpminsd: case OP_vpminud: case OP_vpmaxsd: case OP_vpmaxud:
    case OP_vpandd: case OP_vpandnd: case OP_vpord: case OP_vpxord: return 4;
    default: return 8;
    }
}

/* Split each 52-bit input at bit 26. Add the carry from the low product
 * before shifting the cross products, so no partial sum exceeds 53 bits. */
static void
multiply_high52(dcontext_t *dc, instrlist_t *seq, opnd_t *r)
{
    opnd_t a = r[0], b = r[1], ah = r[2], bh = r[3], high = r[4];
    opnd_t shift = OPND_CREATE_INT8(26);
    instrlist_append(seq, INSTR_CREATE_vpcmpeqd(dc, high, high, high));
    instrlist_append(seq, INSTR_CREATE_vpsrlq(dc, high, OPND_CREATE_INT8(38), high));
    instrlist_append(seq, INSTR_CREATE_vpsrlq(dc, ah, shift, a));
    instrlist_append(seq, INSTR_CREATE_vpsrlq(dc, bh, shift, b));
    for (int i = 0; i < 4; ++i)
        instrlist_append(seq, INSTR_CREATE_vpand(dc, r[i], r[i], high));
    instrlist_append(seq, INSTR_CREATE_vpmuludq(dc, high, ah, bh));
    instrlist_append(seq, INSTR_CREATE_vpmuludq(dc, ah, ah, b));
    instrlist_append(seq, INSTR_CREATE_vpmuludq(dc, bh, bh, a));
    instrlist_append(seq, INSTR_CREATE_vpmuludq(dc, a, a, b));
    instrlist_append(seq, INSTR_CREATE_vpaddq(dc, ah, ah, bh));
    instrlist_append(seq, INSTR_CREATE_vpsrlq(dc, a, shift, a));
    instrlist_append(seq, INSTR_CREATE_vpaddq(dc, a, a, ah));
    instrlist_append(seq, INSTR_CREATE_vpsrlq(dc, a, shift, a));
    instrlist_append(seq, INSTR_CREATE_vpaddq(dc, a, a, high));
}

/* Count bits in pairs, then nibbles, then bytes. PMADDUBSW sums two byte
 * counts, PSADBW eight; a multiply by 0x01010101 sums four into the top byte. */
static void
packed_popcount(dcontext_t *dc, instrlist_t *seq, opnd_t *r, uint width)
{
    opnd_t a = r[0], x = r[1], mask = r[2];
    fp_splat_dword(dc, seq, mask, 0x55555555);
    instrlist_append(seq, INSTR_CREATE_vpsrld(dc, a, OPND_CREATE_INT8(1), x));
    instrlist_append(seq, INSTR_CREATE_vpand(dc, a, a, mask));
    instrlist_append(seq, INSTR_CREATE_vpsubd(dc, x, x, a));
    fp_splat_dword(dc, seq, mask, 0x33333333);
    instrlist_append(seq, INSTR_CREATE_vpsrld(dc, a, OPND_CREATE_INT8(2), x));
    instrlist_append(seq, INSTR_CREATE_vpand(dc, x, x, mask));
    instrlist_append(seq, INSTR_CREATE_vpand(dc, a, a, mask));
    instrlist_append(seq, INSTR_CREATE_vpaddd(dc, x, x, a));
    fp_splat_dword(dc, seq, mask, 0x0f0f0f0f);
    instrlist_append(seq, INSTR_CREATE_vpsrld(dc, a, OPND_CREATE_INT8(4), x));
    instrlist_append(seq, INSTR_CREATE_vpaddd(dc, a, a, x));
    instrlist_append(seq, INSTR_CREATE_vpand(dc, a, a, mask));
    if (width == 2) {
        instrlist_append(seq, INSTR_CREATE_vpmaddubsw(dc, a, a, const_part(consts->splat_01, a)));
    } else if (width == 8) {
        instrlist_append(seq, INSTR_CREATE_vpxor(dc, x, x, x));
        instrlist_append(seq, INSTR_CREATE_vpsadbw(dc, a, a, x));
    } else if (width == 4) {
        fp_splat_dword(dc, seq, mask, 0x01010101);
        instrlist_append(seq, INSTR_CREATE_vpmulld(dc, a, a, mask));
        instrlist_append(seq, INSTR_CREATE_vpsrld(dc, a, OPND_CREATE_INT8(24), a));
    }
}

/* Add a's multiples for each set bit of b, low bit first. Doubling a
 * reduces by 0x1b whenever its top bit shifts out. VPBLENDVB tests the
 * sign bit, so shift bit i of each byte of b up to bit 7. */
static void
gf_multiply_bytes(dcontext_t *dc, instrlist_t *seq, opnd_t *r)
{
    opnd_t a = r[0], b = r[1], product = r[2], sum = r[3], test = r[4];
    instrlist_append(seq, INSTR_CREATE_vpxor(dc, product, product, product));
    for (int i = 0; i < 8; ++i) {
        if (i < 7)
            instrlist_append(seq, INSTR_CREATE_vpsllw(dc, test, OPND_CREATE_INT8(7 - i), b));
        instrlist_append(seq, INSTR_CREATE_vpxor(dc, sum, product, a));
        instrlist_append(seq, INSTR_CREATE_vpblendvb(dc, product, product, sum, i < 7 ? test : b));
        if (i == 7)
            break;
        instrlist_append(seq, INSTR_CREATE_vpaddb(dc, sum, a, a));
        instrlist_append(seq, INSTR_CREATE_vpxor(dc, test, sum, const_part(consts->splat_1b, sum)));
        instrlist_append(seq, INSTR_CREATE_vpblendvb(dc, a, sum, test, a));
    }
    instrlist_append(seq, INSTR_CREATE_vmovdqa(dc, a, product));
}

static void
integer_dot_product(dcontext_t *dc, instrlist_t *seq, opnd_t *r, opnd_t old, int op)
{
    opnd_t a = r[0], b = r[1], dot = r[2], tmp = r[3];
    if (op == OP_vpdpbusd || op == OP_vpdpbusds) {
        /* Keep even and odd products separate until the dword sum. A pair
         * of full byte products could saturate VPMADDUBSW prematurely. */
        fp_splat_dword(dc, seq, tmp, 0x00ff00ff);
        instrlist_append(seq, INSTR_CREATE_vpand(dc, dot, a, tmp));
        instrlist_append(seq, INSTR_CREATE_vpandn(dc, a, tmp, a));
        instrlist_append(seq, INSTR_CREATE_vpmaddubsw(dc, dot, dot, b));
        instrlist_append(seq, INSTR_CREATE_vpmaddubsw(dc, a, a, b));
        fp_splat_dword(dc, seq, tmp, 0x00010001);
        instrlist_append(seq, INSTR_CREATE_vpmaddwd(dc, dot, dot, tmp));
        instrlist_append(seq, INSTR_CREATE_vpmaddwd(dc, a, a, tmp));
        instrlist_append(seq, INSTR_CREATE_vpaddd(dc, dot, dot, a));
    } else
        instrlist_append(seq, INSTR_CREATE_vpmaddwd(dc, dot, a, b));
    instrlist_append(seq, INSTR_CREATE_vpaddd(dc, a, dot, old));
    if (op == OP_vpdpbusd || op == OP_vpdpwssd)
        return;
    if (op == OP_vpdpwssds) {
        /* The only dot product encoded as INT_MIN is actually +2^31.
         * Correct its sign for overflow detection after the wrapping add. */
        fp_splat_dword(dc, seq, tmp, 0x80000000);
        instrlist_append(seq, INSTR_CREATE_vpcmpeqd(dc, tmp, dot, tmp));
        instrlist_append(seq, INSTR_CREATE_vpxor(dc, dot, dot, tmp));
    }
    /* Overflow iff old and dot share a sign and the sum changes it. */
    instrlist_append(seq, INSTR_CREATE_vpxor(dc, dot, dot, old));
    instrlist_append(seq, INSTR_CREATE_vpxor(dc, tmp, a, old));
    instrlist_append(seq, INSTR_CREATE_vpandn(dc, dot, dot, tmp));
    instrlist_append(seq, INSTR_CREATE_vmovdqu(dc, b, old));
    instrlist_append(seq, INSTR_CREATE_vpsrad(dc, b, OPND_CREATE_INT8(31), b));
    fp_splat_dword(dc, seq, tmp, 0x7fffffff);
    instrlist_append(seq, INSTR_CREATE_vpxor(dc, b, b, tmp));
    instrlist_append(seq, INSTR_CREATE_vblendvps(dc, a, a, b, dot));
}

instr_t *
rw_func_integer(dcontext_t *dc, instrlist_t *ilist, instr_t *instr, app_pc instr_start)
{
    int op = instr_get_opcode(instr), vex = op;
    switch (op) {
    case OP_vpandd: case OP_vpandq: vex = OP_vpand; break;
    case OP_vpandnd: case OP_vpandnq: vex = OP_vpandn; break;
    case OP_vpord: case OP_vporq: vex = OP_vpor; break;
    case OP_vpxord: case OP_vpxorq: vex = OP_vpxor; break;
    }
    bool unary = instr_num_srcs(instr) == 2;
    opnd_t k = instr_get_src(instr, 0), left = instr_get_src(instr, 1);
    opnd_t right = instr_get_src(instr, unary ? 1 : 2);
    opnd_t dst = instr_get_dst(instr, 0);
    bool minmax = op >= OP_vpmaxsq && op <= OP_vpminuq;
    bool madd52 = op == OP_vpmadd52huq || op == OP_vpmadd52luq;
    bool dot = op >= OP_vpdpbusd && op <= OP_vpdpwssds;
    bool popcount = op == OP_vpopcntd || op == OP_vpopcntq || op == OP_vpopcntb || op == OP_vpopcntw;
    bool emulate = minmax || madd52 || dot || popcount || op == OP_vpmullq || op == OP_vpabsq ||
        op == OP_vgf2p8mulb;
    bool masked = opnd_get_reg(k) != DR_REG_K0;
    bool broadcast = instr_get_prefix_flag(instr, PREFIX_EVEX_b);
    uint width = integer_width(op);
    uint bytes = opnd_size_in_bytes(opnd_get_size(dst));
    instrlist_t seq;
    instrlist_init(&seq);
    opnd_t regs[5] = { 0 };
    int count = op == OP_vpmadd52huq || op == OP_vgf2p8mulb ? 5 : emulate || masked ? 4 : broadcast ? 2 : 1;
    mask_spill_vectors(dc, &seq, instr, regs, count, bytes == 16);
    opnd_t a = regs[0], b = regs[1], cross = regs[2], tmp = regs[3];
    opnd_size_t size = opnd_get_size(a);
    for (uint offset = 0; offset < bytes; offset += 32) {
        opnd_t out = mask_vector_part(dst, offset, size);
        opnd_t lhs = mask_vector_part(left, offset, size);
        if (!unary && (emulate || !opnd_is_reg(lhs))) {
            instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, a, lhs));
            lhs = a;
        }
        /* VPMADDWD/UBSW have full-tuple memory semantics even for k=0. */
        bool suppress = masked && op != OP_vpmaddwd && op != OP_vpmaddubsw;
        opnd_t rhs = b;
        if (emulate || broadcast || (suppress && !opnd_is_reg(right)))
            mask_load_operand(dc, &seq, right, k, offset, width, b, cross, tmp);
        else
            rhs = mask_vector_part(right, offset, size);
        bool direct = !masked && !emulate && opnd_is_reg(out);
        opnd_t result = direct ? out : a;
        if (dot) {
            integer_dot_product(dc, &seq, regs, out, op);
        } else if (popcount) {
            packed_popcount(dc, &seq, regs, width);
        } else if (op == OP_vgf2p8mulb) {
            gf_multiply_bytes(dc, &seq, regs);
        } else if (op == OP_vpmadd52huq) {
            multiply_high52(dc, &seq, regs);
        } else if (op == OP_vpmullq || op == OP_vpmadd52luq) {
            /* Only the low dword of each cross product contributes to the
             * result modulo 2^64. VPMULUDQ supplies the full low product. */
            instrlist_append(&seq, INSTR_CREATE_vpshufd(dc, cross, b, OPND_CREATE_INT8((int8_t)0xb1)));
            instrlist_append(&seq, INSTR_CREATE_vpmulld(dc, cross, cross, a));
            instrlist_append(&seq, INSTR_CREATE_vpsrlq(dc, tmp, OPND_CREATE_INT8(32), cross));
            instrlist_append(&seq, INSTR_CREATE_vpaddd(dc, cross, cross, tmp));
            instrlist_append(&seq, INSTR_CREATE_vpsllq(dc, cross, OPND_CREATE_INT8(32), cross));
            instrlist_append(&seq, INSTR_CREATE_vpmuludq(dc, a, a, b));
            instrlist_append(&seq, INSTR_CREATE_vpaddq(dc, a, a, cross));
            if (op == OP_vpmadd52luq) {
                instrlist_append(&seq, INSTR_CREATE_vpsllq(dc, a, OPND_CREATE_INT8(12), a));
                instrlist_append(&seq, INSTR_CREATE_vpsrlq(dc, a, OPND_CREATE_INT8(12), a));
            }
        } else if (op == OP_vpabsq) {
            instrlist_append(&seq, INSTR_CREATE_vpxor(dc, a, a, a));
            instrlist_append(&seq, INSTR_CREATE_vpsubq(dc, a, a, b));
            instrlist_append(&seq, INSTR_CREATE_vblendvpd(dc, a, b, a, b));
        } else if (minmax) {
            bool uns = op == OP_vpminuq || op == OP_vpmaxuq;
            bool min = op == OP_vpminsq || op == OP_vpminuq;
            if (uns) {
                instrlist_append(&seq, INSTR_CREATE_vpcmpeqd(dc, tmp, tmp, tmp));
                instrlist_append(&seq, INSTR_CREATE_vpsllq(dc, tmp, OPND_CREATE_INT8(63), tmp));
                instrlist_append(&seq, INSTR_CREATE_vpxor(dc, a, a, tmp));
                instrlist_append(&seq, INSTR_CREATE_vpxor(dc, b, b, tmp));
            }
            instrlist_append(&seq, INSTR_CREATE_vpcmpgtq(dc, cross, a, b));
            instrlist_append(&seq, INSTR_CREATE_vpblendvb(dc, a, min ? a : b, min ? b : a, cross));
            if (uns)
                instrlist_append(&seq, INSTR_CREATE_vpxor(dc, a, a, tmp));
        } else if (unary)
            instrlist_append(&seq, instr_create_1dst_1src(dc, vex, result, rhs));
        else
            instrlist_append(&seq, instr_create_1dst_2src(dc, vex, result, lhs, rhs));
        if (madd52)
            instrlist_append(&seq, INSTR_CREATE_vpaddq(dc, a, a, out));
        if (masked) {
            mask_expand(dc, &seq, k, offset, width, cross);
            mask_merge(dc, &seq, a, out, is_avx512_zero_mask(instr), cross, tmp);
        }
        if (!direct)
            instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, out, a));
    }
    mask_zero_upper(dc, &seq, dst, bytes, a);
    mask_restore_vectors(dc, &seq, regs, count);
    instrlist_remove(ilist, instr);
    instr_destroy(dc, instr);
    return seq.first;
}

/* Bit i of each result byte is the parity of x AND byte 7-i of the matrix
 * qword, XOR bit i of imm8. GF2P8AFFINEINVQB first replaces x by its
 * inverse. Hardware reads the matrix even under a zero mask. */
instr_t *
rw_func_gf2p8affine(dcontext_t *dc, instrlist_t *ilist, instr_t *instr, app_pc instr_start)
{
    bool inverse = instr_get_opcode(instr) == OP_vgf2p8affineinvqb;
    opnd_t k = instr_get_src(instr, 0), dst = instr_get_dst(instr, 0);
    opnd_t src = instr_get_src(instr, 2), matrix = instr_get_src(instr, 3);
    uint imm = (byte)opnd_get_immed_int(instr_get_src(instr, 1));
    uint bytes = opnd_size_in_bytes(opnd_get_size(dst));
    instrlist_t seq;
    instrlist_init(&seq);
    opnd_t regs[5];
    mask_spill_vectors(dc, &seq, instr, regs, 5, bytes == 16);
    opnd_t m = regs[1], t = regs[3], u = regs[4];
    opnd_size_t size = opnd_get_size(m);
    for (uint offset = 0; offset < bytes; offset += 32) {
        opnd_t out = mask_vector_part(dst, offset, size), x = regs[0], acc = regs[2];
        mask_load_operand(dc, &seq, matrix, opnd_create_reg(DR_REG_K0), offset, 8, m, t, u);
        instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, x, mask_vector_part(src, offset, size)));
        if (inverse) {
            /* Subtracting 16h clears the high nibble of the bytes in row h.
             * Adding 0x70 with saturation sets the sign bit of every other
             * byte, for which VPSHUFB returns zero. */
            for (int h = 0; h < 16; ++h) {
                instrlist_append(&seq, INSTR_CREATE_vpaddusb(dc, u, x, const_part(consts->splat_70, u)));
                instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, t, const_part(consts->gf_inverse[h], t)));
                instrlist_append(&seq, INSTR_CREATE_vpshufb(dc, h == 0 ? acc : t, t, u));
                if (h > 0)
                    instrlist_append(&seq, INSTR_CREATE_vpor(dc, acc, acc, t));
                if (h < 15)
                    instrlist_append(&seq, INSTR_CREATE_vpsubb(dc, x, x, const_part(consts->splat_10, x)));
            }
            opnd_t inverted = acc;
            acc = x;
            x = inverted;
        }
        /* Fold each byte's parity into its low bit, from bit 7 down, and
         * double the accumulated bits in between. */
        for (int i = 7; i >= 0; --i) {
            instrlist_append(&seq, INSTR_CREATE_vpshufb(dc, t, m, const_part(consts->gf_row[i], t)));
            instrlist_append(&seq, INSTR_CREATE_vpand(dc, t, t, x));
            for (int shift = 4; shift > 0; shift >>= 1) {
                instrlist_append(&seq, INSTR_CREATE_vpsrlw(dc, u, OPND_CREATE_INT8(shift), t));
                instrlist_append(&seq, INSTR_CREATE_vpxor(dc, t, t, u));
            }
            if (i < 7)
                instrlist_append(&seq, INSTR_CREATE_vpaddb(dc, acc, acc, acc));
            instrlist_append(&seq, INSTR_CREATE_vpand(dc, i < 7 ? t : acc, t, const_part(consts->splat_01, t)));
            if (i < 7)
                instrlist_append(&seq, INSTR_CREATE_vpor(dc, acc, acc, t));
        }
        if (imm != 0) {
            fp_splat_dword(dc, &seq, t, imm * 0x01010101U);
            instrlist_append(&seq, INSTR_CREATE_vpxor(dc, acc, acc, t));
        }
        if (opnd_get_reg(k) != DR_REG_K0) {
            mask_expand(dc, &seq, k, offset, 1, t);
            mask_merge(dc, &seq, acc, out, is_avx512_zero_mask(instr), t, u);
        }
        instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, out, acc));
    }
    mask_zero_upper(dc, &seq, dst, bytes, t);
    mask_restore_vectors(dc, &seq, regs, 5);
    instrlist_remove(ilist, instr);
    instr_destroy(dc, instr);
    return seq.first;
}

/* Lane pos of vec as an XMM operand. Lane 1 of a register's low 256 bits
 * has no XMM name, so extract it to tmp, as for any source that must be a
 * register. */
static opnd_t
xmm_lane(dcontext_t *dc, instrlist_t *seq, opnd_t vec, uint pos, opnd_t tmp, bool reg)
{
    opnd_t half = mask_vector_part(vec, pos & ~31U, OPSZ_32);
    if (opnd_is_reg(half)) {
        if (pos % 32 == 0)
            return mask_xmm(half);
        instrlist_append(seq, INSTR_CREATE_vextracti128(dc, tmp, half, OPND_CREATE_INT8(1)));
        return tmp;
    }
    opnd_t lane = mask_vector_part(vec, pos, OPSZ_16);
    if (!reg)
        return lane;
    instrlist_append(seq, INSTR_CREATE_vmovdqu(dc, tmp, lane));
    return tmp;
}

/* VAES and VPCLMULQDQ treat each 128-bit lane independently. AVX2 targets
 * have only the VEX.128 forms, so run those one lane at a time. Neither
 * instruction takes a mask. */
instr_t *
rw_func_aes(dcontext_t *dc, instrlist_t *ilist, instr_t *instr, app_pc instr_start)
{
    int op = instr_get_opcode(instr);
    opnd_t dst = instr_get_dst(instr, 0), left = instr_get_src(instr, 0);
    opnd_t right = instr_get_src(instr, 1);
    uint bytes = opnd_size_in_bytes(opnd_get_size(dst));
    instrlist_t seq;
    instrlist_init(&seq);
    opnd_t regs[3];
    mask_spill_vectors(dc, &seq, instr, regs, 3, bytes == 16);
    opnd_t result = regs[0], lane = mask_xmm(regs[1]), other = mask_xmm(regs[2]);
    for (uint pos = 0; pos < bytes; pos += 16) {
        bool high = pos % 32 != 0;
        opnd_t a = xmm_lane(dc, &seq, left, pos, lane, true);
        opnd_t b = xmm_lane(dc, &seq, right, pos, other, false);
        opnd_t to = high ? lane : mask_xmm(result);
        if (op == OP_vpclmulqdq)
            instrlist_append(&seq, INSTR_CREATE_vpclmulqdq(dc, to, a, b, instr_get_src(instr, 2)));
        else
            instrlist_append(&seq, instr_create_1dst_2src(dc, op, to, a, b));
        if (high)
            instrlist_append(&seq, INSTR_CREATE_vinserti128(dc, result, result, lane, OPND_CREATE_INT8(1)));
        if (high || bytes == 16) {
            opnd_t out = mask_vector_part(dst, pos & ~31U, opnd_get_size(result));
            instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, out, result));
        }
    }
    mask_zero_upper(dc, &seq, dst, bytes, result);
    mask_restore_vectors(dc, &seq, regs, 3);
    instrlist_remove(ilist, instr);
    instr_destroy(dc, instr);
    return seq.first;
}

/* AVX2 has variable dword shifts. Extend the even and odd words separately
 * so bits never cross word boundaries, including for counts >= 16. */
static void
shift_words(dcontext_t *dc, instrlist_t *seq, int op, opnd_t x, opnd_t n, opnd_t hi, opnd_t count)
{
    int extend = op == OP_vpsravw ? OP_vpsrad : OP_vpsrld;
    int shift = op == OP_vpsravw ? OP_vpsravd : op == OP_vpsllvw ? OP_vpsllvd : OP_vpsrlvd;
    opnd_t half = OPND_CREATE_INT8(16);
    instrlist_append(seq, instr_create_1dst_2src(dc, extend, hi, half, x));
    instrlist_append(seq, INSTR_CREATE_vpsrld(dc, count, half, n));
    instrlist_append(seq, instr_create_1dst_2src(dc, shift, hi, hi, count));
    instrlist_append(seq, INSTR_CREATE_vpslld(dc, hi, half, hi));
    if (op != OP_vpsllvw) {
        instrlist_append(seq, INSTR_CREATE_vpslld(dc, x, half, x));
        instrlist_append(seq, instr_create_1dst_2src(dc, extend, x, half, x));
    }
    instrlist_append(seq, INSTR_CREATE_vpslld(dc, n, half, n));
    instrlist_append(seq, INSTR_CREATE_vpsrld(dc, n, half, n));
    instrlist_append(seq, instr_create_1dst_2src(dc, shift, x, x, n));
    instrlist_append(seq, INSTR_CREATE_vpblendw(dc, x, x, hi, OPND_CREATE_INT8((int8_t)0xaa)));
}

static void
rotate_part(dcontext_t *dc, instrlist_t *seq, int op, uint width, opnd_t x, opnd_t n,
            opnd_t other, opnd_t tmp)
{
    bool left = op == OP_vprold || op == OP_vprolq || op == OP_vprolvd || op == OP_vprolvq;
    bool wide = width == 8;
    if (opnd_is_immed_int(n)) {
        uint count = (byte)opnd_get_immed_int(n) % (8 * width);
        if (count == 0)
            return;
        int l = wide ? OP_vpsllq : OP_vpslld, r = wide ? OP_vpsrlq : OP_vpsrld;
        instrlist_append(seq, instr_create_1dst_2src(dc, left ? l : r, other, OPND_CREATE_INT8(count), x));
        instrlist_append(seq, instr_create_1dst_2src(dc, left ? r : l, x, OPND_CREATE_INT8(8 * width - count), x));
    } else {
        /* Shift by n and -n modulo the lane width. Both shifts are zero
         * for a whole-turn count, so OR returns the original lane. */
        int l = wide ? OP_vpsllvq : OP_vpsllvd, r = wide ? OP_vpsrlvq : OP_vpsrlvd;
        instrlist_append(seq, INSTR_CREATE_vpcmpeqd(dc, tmp, tmp, tmp));
        instrlist_append(seq, instr_create_1dst_2src(dc, wide ? OP_vpsrlq : OP_vpsrld, tmp,
                                                     OPND_CREATE_INT8(wide ? 58 : 27), tmp));
        instrlist_append(seq, INSTR_CREATE_vpand(dc, n, n, tmp));
        instrlist_append(seq, INSTR_CREATE_vpxor(dc, other, other, other));
        instrlist_append(seq, instr_create_1dst_2src(dc, wide ? OP_vpsubq : OP_vpsubd, other, other, n));
        instrlist_append(seq, INSTR_CREATE_vpand(dc, other, other, tmp));
        instrlist_append(seq, instr_create_1dst_2src(dc, left ? r : l, other, x, other));
        instrlist_append(seq, instr_create_1dst_2src(dc, left ? l : r, x, x, n));
    }
    instrlist_append(seq, INSTR_CREATE_vpor(dc, x, x, other));
}

instr_t *
rw_func_shift(dcontext_t *dc, instrlist_t *ilist, instr_t *instr, app_pc instr_start)
{
    int op = instr_get_opcode(instr);
    bool byte_shift = op == OP_vpslldq || op == OP_vpsrldq;
    bool rotate = op >= OP_vprold && op <= OP_vprorvq;
    bool signed_qword = op == OP_vpsraq || op == OP_vpsravq;
    bool word_counts = op == OP_vpsllvw || op == OP_vpsrlvw || op == OP_vpsravw;
    uint width;
    switch (op) {
    case OP_vpsllw: case OP_vpsrlw: case OP_vpsraw:
    case OP_vpsllvw: case OP_vpsrlvw: case OP_vpsravw: width = 2; break;
    case OP_vpsllq: case OP_vpsrlq: case OP_vpsraq:
    case OP_vpsllvq: case OP_vpsrlvq: case OP_vpsravq:
    case OP_vprolq: case OP_vprorq: case OP_vprolvq: case OP_vprorvq: width = 8; break;
    default: width = 4; break;
    }
    opnd_t dst = instr_get_dst(instr, 0);
    opnd_t k = byte_shift ? opnd_create_reg(DR_REG_K0) : instr_get_src(instr, 0);
    bool masked = opnd_get_reg(k) != DR_REG_K0;
    int start = byte_shift ? 0 : 1;
    opnd_t first = instr_get_src(instr, start);
    opnd_t second = instr_get_src(instr, start + 1);
    bool immediate = opnd_is_immed_int(first);
    bool uniform = !immediate && (op <= OP_vpsllq || op == OP_vpsraq);
    uint bytes = opnd_size_in_bytes(opnd_get_size(dst));
    instrlist_t seq;
    instrlist_init(&seq);
    opnd_t regs[4] = { 0 };
    int count = masked || rotate || signed_qword || word_counts ? 4 : immediate ? 1 : 2;
    /* An immediate rotate needs only the two shifted values. For an unmasked
     * low XMM/YMM the destination itself can hold one, even if it aliases the
     * input: mask_load_operand reads the source once before either shift. */
    bool rotate_imm = rotate && immediate && !masked;
    bool direct = rotate_imm && bytes <= 32 && opnd_is_reg(mask_vector_part(dst, 0, opnd_get_size(dst)));
    if (rotate_imm)
        count = direct ? 1 : 2;
    mask_spill_vectors(dc, &seq, instr, regs, count, bytes == 16);
    opnd_t x = direct ? dst : regs[0], n = immediate ? first : regs[1];
    opnd_t mask = rotate_imm ? regs[count - 1] : regs[2], tmp = regs[3];
    opnd_size_t size = opnd_get_size(x);
    /* Uniform shifts always read a full XMM/m128 count, even with no active
     * lanes. Capture it before a low destination overwrites an aliased count. */
    if (uniform)
        instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, mask_xmm(n), mask_vector_part(second, 0, OPSZ_16)));
    for (uint offset = 0; offset < bytes; offset += 32) {
        opnd_t out = mask_vector_part(dst, offset, size);
        if (immediate)
            mask_load_operand(dc, &seq, second, k, offset, width, x, mask, tmp);
        else {
            instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, x, mask_vector_part(first, offset, size)));
            if (!uniform)
                mask_load_operand(dc, &seq, second, k, offset, width, n, mask, tmp);
        }
        if (rotate)
            rotate_part(dc, &seq, op, width, x, n, mask, tmp);
        else if (word_counts)
            shift_words(dc, &seq, op, x, n, mask, tmp);
        else {
            int shift = op;
            if (signed_qword) {
                /* Complement negative lanes before and after the logical
                 * shift to fill with sign bits, including for counts >= 64. */
                instrlist_append(&seq, INSTR_CREATE_vpxor(dc, mask, mask, mask));
                instrlist_append(&seq, INSTR_CREATE_vpcmpgtq(dc, mask, mask, x));
                instrlist_append(&seq, INSTR_CREATE_vpxor(dc, x, x, mask));
                shift = op == OP_vpsraq ? OP_vpsrlq : OP_vpsrlvq;
            }
            instrlist_append(&seq, instr_create_1dst_2src(dc, shift, x, immediate ? n : x, immediate ? x : n));
            if (signed_qword)
                instrlist_append(&seq, INSTR_CREATE_vpxor(dc, x, x, mask));
        }
        if (masked) {
            mask_expand(dc, &seq, k, offset, width, mask);
            mask_merge(dc, &seq, x, out, is_avx512_zero_mask(instr), mask, tmp);
        }
        if (!direct)
            instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, out, x));
    }
    mask_zero_upper(dc, &seq, dst, bytes, regs[0]);
    mask_restore_vectors(dc, &seq, regs, count);
    instrlist_remove(ilist, instr);
    instr_destroy(dc, instr);
    return seq.first;
}

/* Fill every lane of m with its bit width minus one, the count mask of a shift. */
static void
lane_count_mask(dcontext_t *dc, instrlist_t *seq, uint width, opnd_t m)
{
    int shift = width == 2 ? OP_vpsrlw : width == 4 ? OP_vpsrld : OP_vpsrlq;
    uint bits = 8 * width, log = width == 2 ? 4 : width == 4 ? 5 : 6;
    instrlist_append(seq, INSTR_CREATE_vpcmpeqd(dc, m, m, m));
    instrlist_append(seq, instr_create_1dst_2src(dc, shift, m, OPND_CREATE_INT8(bits - log), m));
}

/* VPSHLD/VPSHRD shift x:y by an immediate. VPSHLDV/VPSHRDV shift the
 * destination and the first source by the counts in the second source.
 * Both shift x by c and y by bits - c the other way, where c is the count
 * modulo the lane width. Shifting y by one and then by c ^ (bits - 1)
 * makes its term zero for c = 0, so the result is x. */
instr_t *
rw_func_double_shift(dcontext_t *dc, instrlist_t *ilist, instr_t *instr, app_pc instr_start)
{
    int op = instr_get_opcode(instr);
    bool variable = op >= OP_vpshldvw;
    bool left = op <= OP_vpshldq || (op >= OP_vpshldvw && op <= OP_vpshldvq);
    int base = variable ? (left ? OP_vpshldvw : OP_vpshrdvw) : (left ? OP_vpshldw : OP_vpshrdw);
    uint width = 2U << (op - base);
    int up = width == 2 ? OP_vpsllw : width == 4 ? OP_vpslld : OP_vpsllq;
    int down = width == 2 ? OP_vpsrlw : width == 4 ? OP_vpsrld : OP_vpsrlq;
    int forward = left ? up : down, back = left ? down : up;
    opnd_t dst = instr_get_dst(instr, 0), k = instr_get_src(instr, 0);
    bool masked = opnd_get_reg(k) != DR_REG_K0;
    int sources = variable ? 1 : 2;
    opnd_t first = instr_get_src(instr, sources), second = instr_get_src(instr, sources + 1);
    uint count = variable ? 0 : (byte)opnd_get_immed_int(instr_get_src(instr, 1)) % (8 * width);
    uint bytes = opnd_size_in_bytes(opnd_get_size(dst));
    instrlist_t seq;
    instrlist_init(&seq);
    opnd_t r[6] = { 0 };
    int nregs = !variable ? 4 : width == 2 ? 6 : 4;
    mask_spill_vectors(dc, &seq, instr, r, nregs, bytes == 16);
    /* x and y are the halves shifted forward and back; n holds the counts. */
    opnd_t x = r[0], y = r[1], n = r[2], m = r[3];
    opnd_size_t size = opnd_get_size(x);
    for (uint offset = 0; offset < bytes; offset += 32) {
        opnd_t out = mask_vector_part(dst, offset, size);
        if (variable) {
            /* The counts may be masked memory: read them before anything
             * else, while the other registers are still free scratch. */
            mask_load_operand(dc, &seq, second, k, offset, width, n, m, y);
            instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, x, out));
            instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, y, mask_vector_part(first, offset, size)));
            lane_count_mask(dc, &seq, width, m);
            instrlist_append(&seq, INSTR_CREATE_vpand(dc, n, n, m));
            instrlist_append(&seq, INSTR_CREATE_vpxor(dc, m, m, n));
            instrlist_append(&seq, instr_create_1dst_2src(dc, back, y, OPND_CREATE_INT8(1), y));
            if (width == 2) {
                shift_words(dc, &seq, left ? OP_vpsllvw : OP_vpsrlvw, x, n, r[4], r[5]);
                shift_words(dc, &seq, left ? OP_vpsrlvw : OP_vpsllvw, y, m, r[4], r[5]);
            } else {
                int fv = width == 4 ? (left ? OP_vpsllvd : OP_vpsrlvd) : (left ? OP_vpsllvq : OP_vpsrlvq);
                int bv = width == 4 ? (left ? OP_vpsrlvd : OP_vpsllvd) : (left ? OP_vpsrlvq : OP_vpsllvq);
                instrlist_append(&seq, instr_create_1dst_2src(dc, fv, x, x, n));
                instrlist_append(&seq, instr_create_1dst_2src(dc, bv, y, y, m));
            }
            instrlist_append(&seq, INSTR_CREATE_vpor(dc, x, x, y));
        } else {
            mask_load_operand(dc, &seq, second, k, offset, width, y, n, m);
            instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, x, mask_vector_part(first, offset, size)));
            if (count != 0) {
                instrlist_append(&seq, instr_create_1dst_2src(dc, forward, x, OPND_CREATE_INT8(count), x));
                instrlist_append(&seq, instr_create_1dst_2src(dc, back, y, OPND_CREATE_INT8(8 * width - count), y));
                instrlist_append(&seq, INSTR_CREATE_vpor(dc, x, x, y));
            }
        }
        if (masked) {
            mask_expand(dc, &seq, k, offset, width, n);
            mask_merge(dc, &seq, x, out, is_avx512_zero_mask(instr), n, m);
        }
        instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, out, x));
    }
    mask_zero_upper(dc, &seq, dst, bytes, x);
    mask_restore_vectors(dc, &seq, r, nregs);
    instrlist_remove(ilist, instr);
    instr_destroy(dc, instr);
    return seq.first;
}

/* Byte j of each qword lane is the qword rotated right by control byte j,
 * modulo 64. Build the eight bytes from the top: each step shifts the
 * partial result down a byte and ORs the next rotated byte in at bit 56. */
instr_t *
rw_func_multishift(dcontext_t *dc, instrlist_t *ilist, instr_t *instr, app_pc instr_start)
{
    opnd_t dst = instr_get_dst(instr, 0), k = instr_get_src(instr, 0);
    opnd_t control = instr_get_src(instr, 1), data = instr_get_src(instr, 2);
    uint bytes = opnd_size_in_bytes(opnd_get_size(dst));
    instrlist_t seq;
    instrlist_init(&seq);
    opnd_t r[6] = { 0 };
    mask_spill_vectors(dc, &seq, instr, r, 6, bytes == 16);
    opnd_t x = r[0], c = r[1], res = r[2], n = r[3], t = r[4], m = r[5];
    opnd_size_t size = opnd_get_size(x);
    lane_count_mask(dc, &seq, 8, m);
    for (uint offset = 0; offset < bytes; offset += 32) {
        opnd_t out = mask_vector_part(dst, offset, size);
        /* No fault suppression: the whole source is read whatever the mask. */
        mask_load_operand(dc, &seq, data, opnd_create_reg(DR_REG_K0), offset, 8, x, n, t);
        instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, c, mask_vector_part(control, offset, size)));
        for (int j = 0; j < 8; ++j) {
            instrlist_append(&seq, INSTR_CREATE_vpand(dc, n, c, m));
            instrlist_append(&seq, INSTR_CREATE_vpsrlvq(dc, t, x, n));
            if (j == 0)
                instrlist_append(&seq, INSTR_CREATE_vpsllq(dc, res, OPND_CREATE_INT8(56), t));
            else {
                instrlist_append(&seq, INSTR_CREATE_vpsllq(dc, t, OPND_CREATE_INT8(56), t));
                instrlist_append(&seq, INSTR_CREATE_vpsrlq(dc, res, OPND_CREATE_INT8(8), res));
                instrlist_append(&seq, INSTR_CREATE_vpor(dc, res, res, t));
            }
            /* The wrapped bits: x << (64 - n), as (x << (63 - n)) << 1. */
            instrlist_append(&seq, INSTR_CREATE_vpxor(dc, n, n, m));
            instrlist_append(&seq, INSTR_CREATE_vpsllvq(dc, t, x, n));
            instrlist_append(&seq, INSTR_CREATE_vpsllq(dc, t, OPND_CREATE_INT8(57), t));
            instrlist_append(&seq, INSTR_CREATE_vpor(dc, res, res, t));
            if (j < 7)
                instrlist_append(&seq, INSTR_CREATE_vpsrlq(dc, c, OPND_CREATE_INT8(8), c));
        }
        if (opnd_get_reg(k) != DR_REG_K0) {
            mask_expand(dc, &seq, k, offset, 1, n);
            mask_merge(dc, &seq, res, out, is_avx512_zero_mask(instr), n, t);
        }
        instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, out, res));
    }
    mask_zero_upper(dc, &seq, dst, bytes, x);
    mask_restore_vectors(dc, &seq, r, 6);
    instrlist_remove(ilist, instr);
    instr_destroy(dc, instr);
    return seq.first;
}

/* VPMASKMOV ignores alignment, and two YMM moves cannot enforce ZMM
 * alignment. Check the whole tuple before either half can be written. */
static void
mask_check_alignment(dcontext_t *dc, instrlist_t *seq, opnd_t mem, uint bytes,
                     uint width, opnd_t k, opnd_t tmp)
{
    if ((opnd_is_rel_addr(mem) || opnd_is_abs_addr(mem)) &&
        ((ptr_uint_t)opnd_get_addr(mem) & (bytes - 1)) == 0)
        return;
    instr_t *ok = INSTR_CREATE_label(dc);
    opnd_t ptr = opnd_create_reg(DR_REG_RAX);
    mask_save_flags(dc, seq);
    mask_address(dc, seq, ptr, mem);
    instrlist_append(seq, INSTR_CREATE_test(dc, ptr, OPND_CREATE_INT32(bytes - 1)));
    instrlist_meta_append(seq, INSTR_CREATE_jcc(dc, OP_jz, opnd_create_instr(ok)));
    if (opnd_get_reg(k) != DR_REG_K0) {
        uint active = (1U << (bytes / width)) - 1;
        instrlist_append(seq, INSTR_CREATE_test(dc, mask_slot(k, OPSZ_4), OPND_CREATE_INT32(active)));
        instrlist_meta_append(seq, INSTR_CREATE_jcc(dc, OP_jz, opnd_create_instr(ok)));
    }
    /* Trigger #GP without reading or writing any application bytes. */
    mask_restore_flags(dc, seq);
    opnd_t unaligned = OPND_TLS_FIELD_SZ(TLS_ZMM_idx_SLOT(0) + 1, OPSZ_16);
    instrlist_append(seq, INSTR_CREATE_vmovdqa(dc, mask_xmm(tmp), unaligned));
    instrlist_append(seq, ok);
    mask_restore_flags(dc, seq);
}

instr_t *
rw_func_masked_move(dcontext_t *dc, instrlist_t *ilist, instr_t *instr, app_pc instr_start)
{
    int op = instr_get_opcode(instr);
    uint width;
    switch (op) {
    case OP_vmovdqu8: case OP_vpblendmb: width = 1; break;
    case OP_vmovdqu16: case OP_vpblendmw: width = 2; break;
    case OP_vmovaps: case OP_vmovups:
    case OP_vmovdqu32: case OP_vmovdqa32: case OP_vpblendmd: case OP_vblendmps: width = 4; break;
    default: width = 8; break;
    }
    opnd_t k = instr_get_src(instr, 0);
    bool masked = opnd_get_reg(k) != DR_REG_K0;
    bool zero = is_avx512_zero_mask(instr);
    opnd_t dst = instr_get_dst(instr, 0);
    opnd_t src = instr_get_src(instr, instr_num_srcs(instr) - 1);
    opnd_t inactive = instr_num_srcs(instr) == 3 ? instr_get_src(instr, 1) : dst;
    uint bytes = opnd_size_in_bytes(opnd_get_size(dst));
    instrlist_t seq;
    instrlist_init(&seq);
    opnd_t regs[3];
    int count = masked ? 3 : 1;
    mask_spill_vectors(dc, &seq, instr, regs, count, bytes == 16);
    opnd_t value = regs[0], mask = masked ? regs[1] : value, tmp = masked ? regs[2] : value;
    opnd_size_t size = opnd_get_size(value);
    bool aligned = op == OP_vmovdqa32 || op == OP_vmovdqa64 || op == OP_vmovaps || op == OP_vmovapd;
    opnd_t mem = opnd_is_reg(dst) ? src : dst;
    if (aligned && !opnd_is_reg(mem) && (masked || bytes == 64))
        mask_check_alignment(dc, &seq, mem, bytes, width, k, value);
    /* A store must not change memory before its last part has been checked.
     * Element-wise stores are guarded as a whole. For two parts, read and
     * write back the first one, then store the upper part first: either
     * faults where hardware does, and the lower store cannot fault. An
     * aligned 64-byte operand never crosses a page. */
    bool store = !opnd_is_reg(dst), elements = store && masked && width < 4;
    bool top_down = store && bytes == 64 && !aligned && !elements;
    if (elements)
        mask_store_guard(dc, &seq, dst, k, width, bytes, false, tmp);
    else if (top_down) {
        opnd_t first = mask_mem_part(dst, 0, size);
        if (masked) {
            mask_expand(dc, &seq, k, 0, width, mask);
            instrlist_append(&seq, width == 4 ? INSTR_CREATE_vpmaskmovd(dc, tmp, mask, first)
                                               : INSTR_CREATE_vpmaskmovq(dc, tmp, mask, first));
            instrlist_append(&seq, width == 4 ? INSTR_CREATE_vpmaskmovd(dc, first, tmp, mask)
                                               : INSTR_CREATE_vpmaskmovq(dc, first, tmp, mask));
        } else {
            instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, value, first));
            instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, first, value));
        }
    }
    for (uint n = 0; n < bytes; n += 32) {
        uint offset = top_down ? bytes - 32 - n : n;
        opnd_t out = mask_vector_part(dst, offset, size);
        bool broadcast = !opnd_is_reg(src) && opnd_size_in_bytes(opnd_get_size(src)) == width;
        if (!masked && !broadcast) {
            opnd_t in = mask_vector_part(src, offset, size);
            /* For unmasked XMM/YMM the VEX move checks alignment itself.
             * Only apply that constraint to application memory, never TLS. */
            int move = aligned && !opnd_is_reg(mem) ? OP_vmovdqa : OP_vmovdqu;
            if (!opnd_is_reg(out) && !opnd_is_reg(in)) {
                int load = opnd_is_reg(src) ? OP_vmovdqu : move;
                instrlist_append(&seq, instr_create_1dst_1src(dc, load, value, in));
                in = value;
                if (opnd_is_reg(dst))
                    move = OP_vmovdqu;
            }
            instrlist_append(&seq, instr_create_1dst_1src(dc, move, out, in));
            continue;
        }
        mask_load_operand(dc, &seq, src, k, offset, width, value, mask, tmp);
        if (!opnd_is_reg(dst)) {
            if (width < 4)
                mask_narrow_memory(dc, &seq, dst, value, tmp, k, offset, width, true);
            else {
                mask_expand(dc, &seq, k, offset, width, mask);
                instrlist_append(&seq, width == 4 ? INSTR_CREATE_vpmaskmovd(dc, out, value, mask)
                                                   : INSTR_CREATE_vpmaskmovq(dc, out, value, mask));
            }
            continue;
        }
        if (masked) {
            /* A full-width VPMASKMOV load already expanded k into mask. */
            if (opnd_is_reg(src) || broadcast || width < 4)
                mask_expand(dc, &seq, k, offset, width, mask);
            mask_merge(dc, &seq, value, mask_vector_part(inactive, offset, size), zero, mask, tmp);
        }
        instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, out, value));
    }
    mask_zero_upper(dc, &seq, dst, bytes, value);
    mask_restore_vectors(dc, &seq, regs, count);
    instrlist_remove(ilist, instr);
    instr_destroy(dc, instr);
    return seq.first;
}

instr_t *
rw_func_compress_expand(dcontext_t *dc, instrlist_t *ilist, instr_t *instr, app_pc instr_start)
{
    int op = instr_get_opcode(instr);
    bool expand = is_expand(op);
    uint width = op == OP_vpexpandb || op == OP_vpcompressb ? 1 :
        op == OP_vpexpandw || op == OP_vpcompressw ? 2 :
        op == OP_vpexpandd || op == OP_vpcompressd || op == OP_vexpandps || op == OP_vcompressps ? 4 : 8;
    bool zero = is_avx512_zero_mask(instr);
    opnd_t k = instr_get_src(instr, 0);
    /* DR's decode table puts ModRM.r/m in dst for both directions. It is
     * always the compact stream, even for an expand from memory. */
    opnd_t packed = instr_get_dst(instr, 0), sparse = instr_get_src(instr, 1);
    uint bytes = opnd_size_in_bytes(opnd_get_size(sparse));
    uint halves = bytes == 64 ? 2 : 1;
    instrlist_t seq;
    instrlist_init(&seq);
    opnd_t regs[3];
    mask_spill_vectors(dc, &seq, instr, regs, halves + 1, bytes == 16);
    opnd_t tmp = regs[halves];
    opnd_size_t size = opnd_get_size(tmp);
    /* Snapshot both halves before touching the compact stream. In-place
     * operations must not consume data written by an earlier lane. */
    for (uint i = 0; i < halves; ++i) {
        if (expand && zero)
            instrlist_append(&seq, INSTR_CREATE_vpxor(dc, regs[i], regs[i], regs[i]));
        else
            instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, regs[i], mask_vector_part(sparse, i * 32, size)));
    }
    if (!expand && !opnd_is_reg(packed))
        mask_store_guard(dc, &seq, packed, k, width, bytes, true, tmp);
    mask_save_flags(dc, &seq);
    opnd_t ptr = opnd_create_reg(DR_REG_RAX);
    opnd_t stream = packed;
    if (opnd_is_reg(packed)) {
        uint idx = TO_ZMM_REG_INDEX(reg_resize_to_opsz(opnd_get_reg(packed), OPSZ_64));
        stream = OPND_TLS_FIELD_SZ(TLS_ZMM_idx_SLOT(idx), size);
        if (!expand && zero) {
            instrlist_append(&seq, INSTR_CREATE_vpxor(dc, tmp, tmp, tmp));
            for (uint i = 0; i < halves; ++i)
                instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, mask_mem_part(stream, i * 32, size), tmp));
        } else if (idx < 16)
            instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, stream, mask_vector_part(packed, 0, size)));
    }
    mask_address(dc, &seq, ptr, stream);
    opnd_t lane = opnd_create_far_base_disp(opnd_get_segment(stream), DR_REG_RAX, DR_REG_NULL,
                                            0, 0, opnd_size_from_bytes(width));
    opnd_t part = mask_xmm(tmp);
    for (uint pos = 0; pos < bytes; pos += 16) {
        opnd_t vec = regs[pos / 32];
        opnd_t half = OPND_CREATE_INT8((pos / 16) % 2);
        if (bytes == 16)
            part = vec;
        else
            instrlist_append(&seq, INSTR_CREATE_vextracti128(dc, part, vec, half));
        for (uint j = 0; j < 16; j += width) {
            instr_t *skip = NULL;
            if (opnd_get_reg(k) != DR_REG_K0) {
                skip = INSTR_CREATE_label(dc);
                instrlist_append(&seq, INSTR_CREATE_bt(dc, mask_slot(k, OPSZ_8), OPND_CREATE_INT8((pos + j) / width)));
                instrlist_meta_append(&seq, INSTR_CREATE_jcc(dc, OP_jnb, opnd_create_instr(skip)));
            }
            /* The VEX dword opcodes encode qwords via the memory operand size. */
            opnd_t index = OPND_CREATE_INT8(j / width);
            int insert = width == 1 ? OP_vpinsrb : width == 2 ? OP_vpinsrw : OP_vpinsrd;
            int extract = width == 1 ? OP_vpextrb : width == 2 ? OP_vpextrw : OP_vpextrd;
            instrlist_append(&seq, expand ? instr_create_1dst_3src(dc, insert, part, part, lane, index)
                                          : instr_create_1dst_2src(dc, extract, lane, part, index));
            instrlist_append(&seq, INSTR_CREATE_add(dc, ptr, OPND_CREATE_INT8(width)));
            if (skip != NULL)
                instrlist_append(&seq, skip);
        }
        if (expand && bytes != 16)
            instrlist_append(&seq, INSTR_CREATE_vinserti128(dc, vec, vec, part, half));
    }
    mask_restore_flags(dc, &seq);
    if (expand) {
        for (uint i = 0; i < halves; ++i)
            instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, mask_vector_part(sparse, i * 32, size), regs[i]));
    } else if (opnd_is_reg(packed) && opnd_is_reg(mask_vector_part(packed, 0, size)))
        instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, mask_vector_part(packed, 0, size), stream));
    mask_zero_upper(dc, &seq, expand ? sparse : packed, bytes, tmp);
    mask_restore_vectors(dc, &seq, regs, halves + 1);
    instrlist_remove(ilist, instr);
    instr_destroy(dc, instr);
    return seq.first;
}

instr_t *
rw_func_vpternlog(dcontext_t *dc, instrlist_t *ilist, instr_t *instr, app_pc instr_start)
{
    opnd_t dst = instr_get_dst(instr, 0);
    opnd_t k = instr_get_src(instr, 0);
    opnd_t b = instr_get_src(instr, 2), c = instr_get_src(instr, 3);
    uint width = instr_get_opcode(instr) == OP_vpternlogd ? 4 : 8;
    uint bytes = opnd_size_in_bytes(opnd_get_size(dst));
    /* Convert the truth table to XORs of products at translation time.
     * Bit i selects the product whose factors are the set bits of i (A:B:C). */
    byte terms = opnd_get_immed_int(instr_get_src(instr, 1));
    terms ^= (terms & 0x55) << 1;
    terms ^= (terms & 0x33) << 2;
    terms ^= (terms & 0x0f) << 4;
    instrlist_t seq;
    instrlist_init(&seq);
    opnd_t regs[5];
    mask_spill_vectors(dc, &seq, instr, regs, 5, bytes == 16);
    opnd_t value = regs[3], tmp = regs[4];
    opnd_size_t size = opnd_get_size(value);
    for (uint offset = 0; offset < bytes; offset += 32) {
        opnd_t out = mask_vector_part(dst, offset, size);
        mask_load_operand(dc, &seq, c, k, offset, width, regs[0], regs[1], tmp);
        instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, regs[1], mask_vector_part(b, offset, size)));
        instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, regs[2], out));
        instrlist_append(&seq, instr_create_1dst_2src(dc, terms & 1 ? OP_vpcmpeqd : OP_vpxor, value, value, value));
        for (uint i = 1; i < 8; ++i) {
            if (!(terms & (1U << i)))
                continue;
            opnd_t product = opnd_create_null();
            for (uint bit = 0; bit < 3; ++bit) {
                if (!(i & (1U << bit)))
                    continue;
                if (opnd_is_null(product))
                    product = regs[bit];
                else {
                    instrlist_append(&seq, INSTR_CREATE_vpand(dc, tmp, product, regs[bit]));
                    product = tmp;
                }
            }
            instrlist_append(&seq, INSTR_CREATE_vpxor(dc, value, value, product));
        }
        if (opnd_get_reg(k) != DR_REG_K0) {
            mask_expand(dc, &seq, k, offset, width, regs[0]);
            mask_merge(dc, &seq, value, out, is_avx512_zero_mask(instr), regs[0], tmp);
        }
        instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, out, value));
    }
    mask_zero_upper(dc, &seq, dst, bytes, value);
    mask_restore_vectors(dc, &seq, regs, 5);
    instrlist_remove(ilist, instr);
    instr_destroy(dc, instr);
    return seq.first;
}

static uint
compare_width(int op)
{
    switch (op) {
    case OP_vpcmpb: case OP_vpcmpub: case OP_vpcmpeqb: case OP_vpcmpgtb:
    case OP_vptestmb: case OP_vptestnmb: return 1;
    case OP_vpcmpw: case OP_vpcmpuw: case OP_vpcmpeqw: case OP_vpcmpgtw:
    case OP_vptestmw: case OP_vptestnmw: return 2;
    case OP_vfpclassps: case OP_vfpclassss:
    case OP_vcmpps: case OP_vcmpss:
    case OP_vpcmpd: case OP_vpcmpud: case OP_vpcmpeqd: case OP_vpcmpgtd:
    case OP_vptestmd: case OP_vptestnmd: return 4;
    default: return 8;
    }
}

static void
compare_integer_part(dcontext_t *dc, instrlist_t *seq, int op, uint pred, uint width,
                     opnd_t a, opnd_t b, opnd_t tmp)
{
    int eq = width == 1 ? OP_vpcmpeqb : width == 2 ? OP_vpcmpeqw : width == 4 ? OP_vpcmpeqd : OP_vpcmpeqq;
    int gt = width == 1 ? OP_vpcmpgtb : width == 2 ? OP_vpcmpgtw : width == 4 ? OP_vpcmpgtd : OP_vpcmpgtq;
    if (op >= OP_vptestmb && op <= OP_vptestnmw) {
        instrlist_append(seq, INSTR_CREATE_vpand(dc, a, a, b));
        instrlist_append(seq, INSTR_CREATE_vpxor(dc, b, b, b));
        pred = op <= OP_vptestmw ? 4 : 0;
    }
    if (pred == 3 || pred == 7) {
        instrlist_append(seq, instr_create_1dst_2src(dc, pred == 3 ? OP_vpxor : OP_vpcmpeqd, a, a, a));
        return;
    }
    if (pred == 0 || pred == 4) {
        instrlist_append(seq, instr_create_1dst_2src(dc, eq, a, a, b));
    } else if (op == OP_vpcmpub || op == OP_vpcmpuw || op == OP_vpcmpud) {
        /* min(a,b) == a is a <= b; swapping a and b gives a >= b. */
        int min_op = width == 1 ? OP_vpminub : width == 2 ? OP_vpminuw : OP_vpminud;
        instrlist_append(seq, instr_create_1dst_2src(dc, min_op, tmp, a, b));
        instrlist_append(seq, instr_create_1dst_2src(dc, eq, a, tmp, pred == 1 || pred == 5 ? b : a));
        pred ^= 4;
    } else {
        /* AVX2 lacks VPMINUQ. Flip the sign bit to use signed order. */
        if (op == OP_vpcmpuq) {
            instrlist_append(seq, INSTR_CREATE_vpcmpeqd(dc, tmp, tmp, tmp));
            instrlist_append(seq, INSTR_CREATE_vpsllq(dc, tmp, OPND_CREATE_INT8(63), tmp));
            instrlist_append(seq, INSTR_CREATE_vpxor(dc, a, a, tmp));
            instrlist_append(seq, INSTR_CREATE_vpxor(dc, b, b, tmp));
        }
        bool reverse = pred == 1 || pred == 5;
        instrlist_append(seq, instr_create_1dst_2src(dc, gt, a, reverse ? b : a, reverse ? a : b));
    }
    if (pred == 2 || pred == 4 || pred == 5) {
        instrlist_append(seq, INSTR_CREATE_vpcmpeqd(dc, tmp, tmp, tmp));
        instrlist_append(seq, INSTR_CREATE_vpxor(dc, a, a, tmp));
    }
}

static void
compare_float_part(dcontext_t *dc, instrlist_t *seq, instr_t *instr, uint width, uint offset,
                   opnd_t a, opnd_t b, opnd_t tmp)
{
    int op = instr_get_opcode(instr);
    bool scalar = op == OP_vcmpss || op == OP_vcmpsd;
    opnd_t k = instr_get_src(instr, 0);
    bool masked = opnd_get_reg(k) != DR_REG_K0;
    opnd_t left = instr_get_src(instr, 2), right = instr_get_src(instr, 3);
    bool sae = opnd_is_reg(right) && TEST(PREFIX_EVEX_b, instr_get_prefixes(instr));
    instr_t *skip = NULL;
    if (scalar && masked) {
        /* Only bit zero can enable a scalar access, regardless of the VL. */
        skip = INSTR_CREATE_label(dc);
        mask_save_flags(dc, seq);
        instrlist_append(seq, INSTR_CREATE_vpxor(dc, a, a, a));
        instrlist_append(seq, INSTR_CREATE_test(dc, mask_slot(k, OPSZ_4), OPND_CREATE_INT32(1)));
        instrlist_meta_append(seq, INSTR_CREATE_jcc(dc, OP_jz, opnd_create_instr(skip)));
    }
    mask_load_operand(dc, seq, right, scalar ? opnd_create_reg(DR_REG_K0) : k, offset, width, b, a, tmp);
    if (masked && !scalar) {
        /* Zero both inputs before comparing. Even a disabled signaling NaN
         * must not raise invalid or set MXCSR's sticky exception flags. */
        if (opnd_is_reg(right) || opnd_size_in_bytes(opnd_get_size(right)) == width)
            mask_expand(dc, seq, k, offset, width, a);
        instrlist_append(seq, INSTR_CREATE_vpand(dc, b, b, a));
        instrlist_append(seq, INSTR_CREATE_vpand(dc, a, a, mask_vector_part(left, offset, opnd_get_size(a))));
    } else
        instrlist_append(seq, INSTR_CREATE_vmovdqu(dc, a, mask_vector_part(left, offset, opnd_get_size(a))));

    opnd_t saved = OPND_TLS_FIELD_SZ(TLS_REG1_SLOT, OPSZ_4);
    if (sae) {
        opnd_t quiet = OPND_TLS_FIELD_SZ(TLS_REG1_SLOT + 4, OPSZ_4);
        instrlist_append(seq, INSTR_CREATE_vstmxcsr(dc, saved));
        instrlist_append(seq, INSTR_CREATE_vstmxcsr(dc, quiet));
        if (skip == NULL)
            mask_save_flags(dc, seq);
        instrlist_append(seq, INSTR_CREATE_or(dc, quiet, OPND_CREATE_INT32(0x1f80)));
        if (skip == NULL)
            mask_restore_flags(dc, seq);
        instrlist_append(seq, INSTR_CREATE_vldmxcsr(dc, quiet));
    }
    instrlist_append(seq, instr_create_1dst_3src(dc, op, a, a, b, instr_get_src(instr, 1)));
    if (sae)
        instrlist_append(seq, INSTR_CREATE_vldmxcsr(dc, saved));
    if (scalar) {
        opnd_t shift = OPND_CREATE_INT8(16 - width);
        instrlist_append(seq, INSTR_CREATE_vpslldq(dc, a, shift, a));
        instrlist_append(seq, INSTR_CREATE_vpsrldq(dc, a, shift, a));
    }
    if (skip != NULL) {
        instrlist_append(seq, skip);
        mask_restore_flags(dc, seq);
    }
}

/* FPCLASS must not quiet signaling NaNs or change MXCSR. Compare magnitudes
 * as integers. Only the sign bit of each predicate reaches VMOVMSK. */
static void
classify_fp_part(dcontext_t *dc, instrlist_t *seq, instr_t *instr, uint width, uint offset, opnd_t *r)
{
    bool single = width == 4;
    bool scalar = instr_get_opcode(instr) == OP_vfpclassss || instr_get_opcode(instr) == OP_vfpclasssd;
    opnd_t k = instr_get_src(instr, 0), src = instr_get_src(instr, 2);
    byte imm = (byte)opnd_get_immed_int(instr_get_src(instr, 1));
    opnd_t result = r[0], x = r[1], test = r[2]; /* r[3] holds the low mask. */
    opnd_t mag = r[4], inf = r[5], zero = r[6], tmp = r[7];
    int left = single ? OP_vpslld : OP_vpsllq, right = single ? OP_vpsrld : OP_vpsrlq;
    int eq = single ? OP_vpcmpeqd : OP_vpcmpeqq, gt = single ? OP_vpcmpgtd : OP_vpcmpgtq;
    if (scalar && !opnd_is_reg(src) && opnd_get_reg(k) != DR_REG_K0) {
        scalar_mask(dc, seq, test, opnd_get_reg(k), single);
        opnd_set_size(&src, OPSZ_16);
        instrlist_append(seq, single ? INSTR_CREATE_vmaskmovps(dc, x, test, src)
                                     : INSTR_CREATE_vmaskmovpd(dc, x, test, src));
    } else
        mask_load_operand(dc, seq, src, k, offset, width, x, test, tmp);
    instrlist_append(seq, INSTR_CREATE_vpxor(dc, result, result, result));
    instrlist_append(seq, INSTR_CREATE_vpxor(dc, zero, zero, zero));
    instrlist_append(seq, instr_create_1dst_2src(dc, left, mag, OPND_CREATE_INT8(1), x));
    instrlist_append(seq, instr_create_1dst_2src(dc, right, mag, OPND_CREATE_INT8(1), mag));
    fp_splat_dword(dc, seq, inf, single ? 255 : 2047);
    instrlist_append(seq, instr_create_1dst_2src(dc, left, inf, OPND_CREATE_INT8(single ? 23 : 52), inf));
    if (imm & 0x66) {
        /* DAZ maps subnormals to signed zero. Otherwise a negative subnormal
         * belongs to both the denormal and finite-negative classes. */
        opnd_t csr = OPND_TLS_FIELD_SZ(TLS_REG1_SLOT, OPSZ_4);
        instrlist_append(seq, INSTR_CREATE_vstmxcsr(dc, csr));
        instrlist_append(seq, INSTR_CREATE_vpbroadcastd(dc, tmp, csr));
        instrlist_append(seq, INSTR_CREATE_vpslld(dc, tmp, OPND_CREATE_INT8(25), tmp));
        instrlist_append(seq, INSTR_CREATE_vpsrad(dc, tmp, OPND_CREATE_INT8(31), tmp));
        instrlist_append(seq, INSTR_CREATE_vpand(dc, test, mag, inf));
        instrlist_append(seq, instr_create_1dst_2src(dc, eq, test, test, zero));
        instrlist_append(seq, INSTR_CREATE_vpand(dc, tmp, test, tmp));
        instrlist_append(seq, INSTR_CREATE_vpandn(dc, mag, tmp, mag));
        if (imm & 0x20) {
            instrlist_append(seq, instr_create_1dst_2src(dc, gt, tmp, mag, zero));
            instrlist_append(seq, INSTR_CREATE_vpand(dc, result, test, tmp));
        }
        if (imm & 0x40) {
            instrlist_append(seq, instr_create_1dst_2src(dc, gt, test, inf, mag));
            instrlist_append(seq, instr_create_1dst_2src(dc, gt, tmp, mag, zero));
            instrlist_append(seq, INSTR_CREATE_vpand(dc, test, test, tmp));
            instrlist_append(seq, INSTR_CREATE_vpand(dc, test, test, x));
            instrlist_append(seq, INSTR_CREATE_vpor(dc, result, result, test));
        }
    }
    for (int i = 0; i < 2; ++i) {
        uint signs = (imm >> (1 + 2 * i)) & 3;
        if (!signs)
            continue;
        instrlist_append(seq, instr_create_1dst_2src(dc, eq, test, mag, i ? inf : zero));
        if (signs != 3)
            instrlist_append(seq, instr_create_1dst_2src(dc, signs == 1 ? OP_vpandn : OP_vpand, test, x, test));
        instrlist_append(seq, INSTR_CREATE_vpor(dc, result, result, test));
    }
    if (imm & 0x81) {
        instrlist_append(seq, instr_create_1dst_2src(dc, gt, test, mag, inf));
        if ((imm & 0x81) != 0x81) {
            /* Move the quiet bit to the lane's sign bit. */
            instrlist_append(seq, instr_create_1dst_2src(dc, left, tmp, OPND_CREATE_INT8(single ? 9 : 12), mag));
            instrlist_append(seq, instr_create_1dst_2src(dc, imm & 1 ? OP_vpand : OP_vpandn, test, tmp, test));
        }
        instrlist_append(seq, INSTR_CREATE_vpor(dc, result, result, test));
    }
    if (scalar) {
        opnd_t shift = OPND_CREATE_INT8(16 - width);
        instrlist_append(seq, INSTR_CREATE_vpslldq(dc, result, shift, result));
        instrlist_append(seq, INSTR_CREATE_vpsrldq(dc, result, shift, result));
    }
}

/* Collect one bit per element. Signed saturation preserves the sign of
 * arbitrary words, not just the all-ones/zero results of comparisons. */
static void
mask_collect_signs(dcontext_t *dc, instrlist_t *seq, opnd_t vec, opnd_t tmp,
                   opnd_t result, uint width, uint offset)
{
    if (width == 2) {
        if (opnd_get_size(vec) == OPSZ_16)
            instrlist_append(seq, INSTR_CREATE_vpxor(dc, tmp, tmp, tmp));
        else
            instrlist_append(seq, INSTR_CREATE_vextracti128(dc, tmp, vec, OPND_CREATE_INT8(1)));
        instrlist_append(seq, INSTR_CREATE_vpacksswb(dc, tmp, mask_xmm(vec), tmp));
        vec = tmp;
    }
    int mov = width == 8 ? OP_vmovmskpd : width == 4 ? OP_vmovmskps : OP_vpmovmskb;
    opnd_t eax = opnd_create_reg(DR_REG_EAX);
    opnd_t gpr = width >= 4 ? opnd_create_reg(DR_REG_RAX) : eax;
    instrlist_append(seq, SAVE_TO_TLS(dc, DR_REG_RAX, TLS_REG1_SLOT));
    instrlist_append(seq, instr_create_1dst_1src(dc, mov, gpr, vec));
    instrlist_append(seq, INSTR_CREATE_vmovd(dc, offset == 0 ? result : tmp, eax));
    instrlist_append(seq, RESTORE_FROM_TLS(dc, DR_REG_RAX, TLS_REG1_SLOT));
    if (offset != 0) {
        instrlist_append(seq, INSTR_CREATE_vpsllq(dc, tmp, OPND_CREATE_INT8(offset / width), tmp));
        instrlist_append(seq, INSTR_CREATE_vpor(dc, result, result, tmp));
    }
}

instr_t *
rw_func_vpmovmask(dcontext_t *dc, instrlist_t *ilist, instr_t *instr, app_pc instr_start)
{
    int op = instr_get_opcode(instr);
    uint width = op == OP_vpmovb2m || op == OP_vpmovm2b ? 1 :
                 op == OP_vpmovw2m || op == OP_vpmovm2w ? 2 :
                 op == OP_vpmovd2m || op == OP_vpmovm2d ? 4 : 8;
    opnd_t src = instr_get_src(instr, 0), dst = instr_get_dst(instr, 0);
    bool extract = reg_is_opmask(opnd_get_reg(dst));
    uint bytes = opnd_size_in_bytes(opnd_get_size(extract ? src : dst));
    instrlist_t seq;
    instrlist_init(&seq);
    opnd_t regs[3];
    int count = extract && bytes == 64 ? 3 : 2;
    mask_spill_vectors(dc, &seq, instr, regs, count, bytes == 16);
    opnd_size_t size = opnd_get_size(regs[0]);
    if (extract) {
        opnd_t result = mask_xmm(bytes == 64 ? regs[2] : regs[0]);
        for (uint offset = 0; offset < bytes; offset += 32) {
            opnd_t part = mask_vector_part(src, offset, size);
            if (!opnd_is_reg(part)) {
                instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, regs[0], part));
                part = regs[0];
            }
            mask_collect_signs(dc, &seq, part, mask_xmm(regs[1]), result, width, offset);
        }
        instrlist_append(&seq, INSTR_CREATE_vmovq(dc, mask_slot(dst, OPSZ_8), result));
    } else {
        /* Here k0 is a source register, not an absent writemask. */
        for (uint offset = 0; offset < bytes; offset += 32) {
            mask_expand(dc, &seq, src, offset, width, regs[0]);
            instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, mask_vector_part(dst, offset, size), regs[0]));
        }
        mask_zero_upper(dc, &seq, dst, bytes, regs[0]);
    }
    mask_restore_vectors(dc, &seq, regs, count);
    instrlist_remove(ilist, instr);
    instr_destroy(dc, instr);
    return seq.first;
}

instr_t *
rw_func_vpcmp(dcontext_t *dc, instrlist_t *ilist, instr_t *instr, app_pc instr_start)
{
    int op = instr_get_opcode(instr);
    uint width = compare_width(op);
    bool classify = op >= OP_vfpclasspd && op <= OP_vfpclassss;
    opnd_t k = instr_get_src(instr, 0);
    bool immediate = instr_num_srcs(instr) == 4;
    int first = immediate ? 2 : 1;
    opnd_t left = instr_get_src(instr, first);
    opnd_t right = instr_get_src(instr, first + 1);
    uint pred = op == OP_vpcmpgtq || (op >= OP_vpcmpgtb && op <= OP_vpcmpgtd) ? 6 : 0;
    if (immediate)
        pred = opnd_get_immed_int(instr_get_src(instr, 1)) & 7;
    uint bytes = opnd_size_in_bytes(opnd_get_size(left));
    /* FPCLASS has no left vector and its only input can be a broadcast. */
    if (classify)
        bytes = instr_get_prefix_flag(instr, PREFIX_EVEX_LL) ? 64 :
                instr_get_prefix_flag(instr, PREFIX_VEX_L) ? 32 : 16;
    instrlist_t seq;
    instrlist_init(&seq);
    opnd_t regs[8];
    int count = classify ? 8 : bytes == 64 ? 4 : 3;
    mask_spill_vectors(dc, &seq, instr, regs, count, bytes == 16);
    opnd_t a = regs[0], b = regs[1], tmp = regs[2];
    opnd_t result = mask_xmm(bytes == 64 ? regs[3] : a), bx = mask_xmm(b);
    for (uint offset = 0; offset < bytes; offset += 32) {
        if (classify)
            classify_fp_part(dc, &seq, instr, width, offset, regs);
        else if (op >= OP_vcmpps && op <= OP_vcmpsd)
            compare_float_part(dc, &seq, instr, width, offset, a, b, tmp);
        else {
            mask_load_operand(dc, &seq, right, k, offset, width, b, a, tmp);
            instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, a, mask_vector_part(left, offset, opnd_get_size(a))));
            compare_integer_part(dc, &seq, op, pred, width, a, b, tmp);
        }
        mask_collect_signs(dc, &seq, a, bx, result, width, offset);
    }
    /* Mask destinations always zero disabled lanes, including k1{k1}. */
    if (opnd_get_reg(k) != DR_REG_K0) {
        instrlist_append(&seq, INSTR_CREATE_vmovq(dc, bx, mask_slot(k, OPSZ_8)));
        instrlist_append(&seq, INSTR_CREATE_vpand(dc, result, result, bx));
    }
    instrlist_append(&seq, INSTR_CREATE_vmovq(dc, mask_slot(instr_get_dst(instr, 0), OPSZ_8), result));
    mask_restore_vectors(dc, &seq, regs, count);
    instrlist_remove(ilist, instr);
    instr_destroy(dc, instr);
    return seq.first;
}

/* Each index byte selects one bit of its own qword of data: shuffle in the
 * byte holding that bit, then test it against a one-bit mask. */
instr_t *
rw_func_shufbit(dcontext_t *dc, instrlist_t *ilist, instr_t *instr, app_pc instr_start)
{
    opnd_t k = instr_get_src(instr, 0), data = instr_get_src(instr, 1);
    opnd_t index = instr_get_src(instr, 2);
    uint bytes = opnd_size_in_bytes(opnd_get_size(data));
    instrlist_t seq;
    instrlist_init(&seq);
    opnd_t regs[5];
    int count = bytes == 64 ? 5 : 4;
    mask_spill_vectors(dc, &seq, instr, regs, count, bytes == 16);
    opnd_t a = regs[0], b = regs[1], tmp = regs[2], low = regs[3];
    opnd_t result = mask_xmm(bytes == 64 ? regs[4] : a), bx = mask_xmm(b);
    for (uint offset = 0; offset < bytes; offset += 32) {
        mask_load_operand(dc, &seq, index, k, offset, 1, b, a, tmp);
        instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, a, mask_vector_part(data, offset, opnd_get_size(a))));
        fp_splat_dword(dc, &seq, low, 0x07070707);
        instrlist_append(&seq, INSTR_CREATE_vpsrlw(dc, tmp, OPND_CREATE_INT8(3), b));
        instrlist_append(&seq, INSTR_CREATE_vpand(dc, tmp, tmp, low));
        instrlist_append(&seq, INSTR_CREATE_vpaddb(dc, tmp, tmp, const_part(consts->qword_base, tmp)));
        instrlist_append(&seq, INSTR_CREATE_vpshufb(dc, a, a, tmp));
        instrlist_append(&seq, INSTR_CREATE_vpand(dc, b, b, low));
        instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, low, const_part(consts->sel_bytes, low)));
        instrlist_append(&seq, INSTR_CREATE_vpshufb(dc, tmp, low, b));
        instrlist_append(&seq, INSTR_CREATE_vpand(dc, a, a, tmp));
        instrlist_append(&seq, INSTR_CREATE_vpcmpeqb(dc, a, a, tmp));
        mask_collect_signs(dc, &seq, a, bx, result, 1, offset);
    }
    if (opnd_get_reg(k) != DR_REG_K0) {
        instrlist_append(&seq, INSTR_CREATE_vmovq(dc, bx, mask_slot(k, OPSZ_8)));
        instrlist_append(&seq, INSTR_CREATE_vpand(dc, result, result, bx));
    }
    instrlist_append(&seq, INSTR_CREATE_vmovq(dc, mask_slot(instr_get_dst(instr, 0), OPSZ_8), result));
    mask_restore_vectors(dc, &seq, regs, count);
    instrlist_remove(ilist, instr);
    instr_destroy(dc, instr);
    return seq.first;
}

instr_t *
rw_func_perm_dq(dcontext_t *dc, instrlist_t *ilist, instr_t *instr, app_pc instr_start)
{
    int op = instr_get_opcode(instr);
    bool one_table = op == OP_vpermd || op == OP_vpermps || op == OP_vpermq || op == OP_vpermpd;
    bool i2 = op == OP_vpermi2d || op == OP_vpermi2ps || op == OP_vpermi2q || op == OP_vpermi2pd;
    bool qword = op == OP_vpermq || op == OP_vpermpd || op == OP_vpermi2q ||
                 op == OP_vpermi2pd || op == OP_vpermt2q || op == OP_vpermt2pd;
    opnd_t k = instr_get_src(instr, 0), dst = instr_get_dst(instr, 0);
    opnd_t indices = i2 ? dst : instr_get_src(instr, 1);
    opnd_t a = i2 ? instr_get_src(instr, 1) : dst, b = instr_get_src(instr, 2);
    bool immediate = opnd_is_immed_int(b);
    if (immediate) {
        indices = b;
        b = instr_get_src(instr, 1);
    }
    uint bytes = opnd_size_in_bytes(opnd_get_size(dst));
    uint halves = bytes == 64 ? 2 : 1;
    opnd_size_t size = bytes == 16 ? OPSZ_16 : OPSZ_32;
    bool broadcast = instr_get_prefix_flag(instr, PREFIX_EVEX_b);
    instrlist_t seq;
    instrlist_init(&seq);
    opnd_t regs[8], table[2];
    /* For an unmasked YMM result, reuse the last table's staging register
     * for its permutation and the destination for the first table's. */
    bool direct = bytes == 32 && !one_table && opnd_get_reg(k) == DR_REG_K0 &&
        opnd_is_reg(mask_vector_part(dst, 0, size));
    int count = direct ? 3 : 3 + halves + (halves == 2 && !one_table) +
        (broadcast ? 1 : !opnd_is_reg(b) ? halves : 0);
    mask_spill_vectors(dc, &seq, instr, regs, count, false);
    opnd_t idx = regs[0], select = regs[1], other = regs[2], *result = &regs[3];
    /* A permute reads the memory table even with an empty output
     * mask. Load it once, before either destination half can alias an input. */
    if (broadcast) {
        table[0] = table[1] = regs[count - 1];
        instrlist_append(&seq, instr_create_1dst_1src(dc, qword ? OP_vpbroadcastq : OP_vpbroadcastd, table[0], b));
        if (bytes == 16)
            table[0] = mask_xmm(table[0]);
    } else {
        for (uint h = 0; h < halves; ++h) {
            table[h] = mask_vector_part(b, h * 32, size);
            if (!opnd_is_reg(b)) {
                opnd_t tmp = regs[count - halves + h];
                if (bytes == 16)
                    tmp = mask_xmm(tmp);
                instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, tmp, table[h]));
                table[h] = tmp;
            }
        }
    }
    for (uint h = 0; h < halves; ++h) {
        opnd_t out = direct ? dst : result[h];
        opnd_t index = immediate ? indices : mask_vector_part(indices, h * 32, size);
        if (!immediate && (!qword || bytes == 16)) {
            instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, bytes == 16 ? mask_xmm(idx) : idx, index));
            index = idx;
        }
        if (qword && !immediate) {
            /* Subtract (0, -1) from each doubled pair to get (2n, 2n+1). */
            instrlist_append(&seq, INSTR_CREATE_vpshufd(dc, idx, index, OPND_CREATE_INT8((int8_t)0xa0)));
            instrlist_append(&seq, INSTR_CREATE_vpaddd(dc, idx, idx, idx));
            instrlist_append(&seq, INSTR_CREATE_vpcmpeqd(dc, select, select, select));
            instrlist_append(&seq, INSTR_CREATE_vpsllq(dc, select, OPND_CREATE_INT8(32), select));
            instrlist_append(&seq, INSTR_CREATE_vpsubd(dc, idx, idx, select));
        }
        if (immediate) {
            /* The same four selectors apply separately to each 256-bit half. */
            instrlist_append(&seq, INSTR_CREATE_vpermq(dc, out, table[h],
                                OPND_CREATE_INT8((int8_t)opnd_get_immed_int(indices))));
        } else if (one_table) {
            instrlist_append(&seq, INSTR_CREATE_vpermd(dc, out, idx, table[0]));
            if (halves == 2 && !broadcast) {
                instrlist_append(&seq, INSTR_CREATE_vpermd(dc, other, idx, table[1]));
                instrlist_append(&seq, INSTR_CREATE_vpslld(dc, select, OPND_CREATE_INT8(28), idx));
                instrlist_append(&seq, INSTR_CREATE_vblendvps(dc, out, out, other, select));
            }
        } else if (bytes == 16) {
            instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, mask_xmm(out), mask_vector_part(a, 0, size)));
            instrlist_append(&seq, INSTR_CREATE_vinserti128(dc, out, out, table[0], OPND_CREATE_INT8(1)));
            instrlist_append(&seq, INSTR_CREATE_vpermd(dc, out, idx, out));
            result[h] = mask_xmm(out);
        } else {
            /* VPERMD uses bits 0..2. Bit 3 selects a 256-bit half and,
             * for ZMM tables, bit 4 selects the second table. Read the
             * second table first because it can alias the destination. */
            instrlist_append(&seq, INSTR_CREATE_vpermd(dc, other, idx, table[0]));
            instrlist_append(&seq, INSTR_CREATE_vpermd(dc, out, idx, mask_vector_part(a, 0, size)));
            instrlist_append(&seq, INSTR_CREATE_vpslld(dc, select, OPND_CREATE_INT8(28), idx));
            if (bytes == 64) {
                opnd_t high = regs[5];
                instrlist_append(&seq, INSTR_CREATE_vpermd(dc, high, idx, mask_vector_part(a, 32, size)));
                instrlist_append(&seq, INSTR_CREATE_vblendvps(dc, out, out, high, select));
                if (!broadcast) {
                    instrlist_append(&seq, INSTR_CREATE_vpermd(dc, high, idx, table[1]));
                    instrlist_append(&seq, INSTR_CREATE_vblendvps(dc, other, other, high, select));
                }
                instrlist_append(&seq, INSTR_CREATE_vpslld(dc, select, OPND_CREATE_INT8(27), idx));
            }
            instrlist_append(&seq, INSTR_CREATE_vblendvps(dc, out, out, other, select));
        }
        if (opnd_get_reg(k) != DR_REG_K0) {
            opnd_t mask = bytes == 16 ? mask_xmm(select) : select;
            opnd_t tmp = bytes == 16 ? mask_xmm(other) : other;
            mask_expand(dc, &seq, k, h * 32, qword ? 8 : 4, mask);
            mask_merge(dc, &seq, result[h], mask_vector_part(dst, h * 32, size), is_avx512_zero_mask(instr), mask, tmp);
        }
    }
    for (uint h = 0; !direct && h < halves; ++h)
        instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, mask_vector_part(dst, h * 32, size), result[h]));
    mask_zero_upper(dc, &seq, dst, bytes, idx);
    mask_restore_vectors(dc, &seq, regs, count);
    instrlist_remove(ilist, instr);
    instr_destroy(dc, instr);
    return seq.first;
}

instr_t *
rw_func_perm_bw(dcontext_t *dc, instrlist_t *ilist, instr_t *instr, app_pc instr_start)
{
    int op = instr_get_opcode(instr);
    bool index_is_dst = op == OP_vpermi2b || op == OP_vpermi2w;
    bool single = op == OP_vpermb || op == OP_vpermw;
    bool bytes = op == OP_vpermb || op == OP_vpermi2b || op == OP_vpermt2b;
    opnd_t dst = instr_get_dst(instr, 0);
    opnd_t src = instr_get_src(instr, 1);
    opnd_t idx = index_is_dst ? dst : src;
    opnd_t table[] = { index_is_dst ? src : dst, instr_get_src(instr, 2) };
    opnd_t k = instr_get_src(instr, 0);
    int width = opnd_size_in_bytes(opnd_get_size(dst));
    int halves = width == SIZE_OF_ZMM ? 2 : 1;
    int lanes = width / SIZE_OF_XMM;
    opnd_size_t size = lanes == 1 ? OPSZ_16 : OPSZ_32;
    instrlist_t seq;
    instrlist_init(&seq);

    /* One control, one blend mask, and a stack of 2/3/4 partial results.
     * A ZMM needs one extra register to defer the low write until both halves
     * have read the old destination. Save full YMM even for XMM operations.
     */
    int temps = (lanes == 1 ? 4 : lanes == 2 ? 5 : 7) - single;
    bool from_mem = !opnd_is_reg(table[1]);
    /* The deepest partial is only live while reading the last table lane.
     * At that point even an aliased destination can be overwritten: VPSHUFB
     * or VPERMQ reads its input before writing the result. */
    bool direct = !single && !from_mem && halves == 1 && opnd_get_reg(k) == DR_REG_K0 &&
        opnd_is_reg(mask_vector_part(dst, 0, size));
    int count = temps + (from_mem ? halves : 0) - direct;
    opnd_t tmp[9];
    mask_spill_vectors(dc, &seq, instr, tmp, count, lanes == 1);
    if (direct)
        tmp[temps - 1] = dst;
    /* This instruction reads the whole memory table even with a zero mask.
     * Read it just once, before computing either half of the result.
     */
    if (from_mem) {
        for (int h = 0; h < halves; h++)
            instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, tmp[temps + h], mask_vector_part(table[1], h * 32, size)));
    }
    opnd_t ctl = tmp[0], mask = tmp[1];
    opnd_t *partial = &tmp[2];
    for (int h = 0; h < halves; h++) {
        opnd_t index = mask_vector_part(idx, h * 32, size);
        if (bytes) {
            /* Bit 7 is ignored by VPERMB but would zero a VPSHUFB result. */
            instrlist_append(&seq, INSTR_CREATE_vpcmpeqb(dc, mask, mask, mask));
            instrlist_append(&seq, INSTR_CREATE_vpabsb(dc, mask, mask));
            instrlist_append(&seq, INSTR_CREATE_vpsllw(dc, mask, OPND_CREATE_INT8(7), mask));
            instrlist_append(&seq, INSTR_CREATE_vpandn(dc, ctl, mask, index));
        } else {
            /* Convert the low six bits of each word index i to (2*i, 2*i+1). */
            if (!opnd_is_reg(index)) {
                instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, ctl, index));
                index = ctl;
            }
            instrlist_append(&seq, INSTR_CREATE_vpsllw(dc, ctl, OPND_CREATE_INT8(10), index));
            instrlist_append(&seq, INSTR_CREATE_vpsrlw(dc, ctl, OPND_CREATE_INT8(9), ctl));
            instrlist_append(&seq, INSTR_CREATE_vpcmpeqw(dc, mask, mask, mask));
            instrlist_append(&seq, INSTR_CREATE_vpsubw(dc, mask, ctl, mask));
            instrlist_append(&seq, INSTR_CREATE_vpsllw(dc, mask, OPND_CREATE_INT8(8), mask));
            instrlist_append(&seq, INSTR_CREATE_vpor(dc, ctl, ctl, mask));
        }

        /* VPSHUFB selects within a 16-byte lane. Combine pairs of lanes
         * with control bit 4, pairs of pairs with bit 5, then bit 6.
         */
        int depth = 0, mask_bit = -1;
        for (int lane = 0; lane < (single ? lanes : 2 * lanes); lane++) {
            int t = single ? 1 : lane / lanes, part = (lane % lanes) / 2;
            opnd_t data = t == 1 && from_mem ? tmp[temps + part] : mask_vector_part(table[t], part * 32, size);
            opnd_t value = partial[depth++];
            if (lanes > 1) {
                instrlist_append(&seq, INSTR_CREATE_vpermq(dc, value, data,
                                                           OPND_CREATE_INT8((lane & 1) ? (sbyte)0xee : 0x44)));
                data = value;
            } else if (!opnd_is_reg(data)) {
                instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, value, data));
                data = value;
            }
            instrlist_append(&seq, INSTR_CREATE_vpshufb(dc, value, data, ctl));
            for (int bit = 0; (lane & (1 << bit)) != 0; bit++) {
                depth--;
                opnd_t left = partial[depth - 1];
                if (mask_bit != bit) {
                    instrlist_append(&seq, INSTR_CREATE_vpsllw(dc, mask, OPND_CREATE_INT8(3 - bit), ctl));
                    mask_bit = bit;
                }
                opnd_t out = direct && (1 << bit) == lanes ? dst : left;
                instrlist_append(&seq, INSTR_CREATE_vpblendvb(dc, out, left, partial[depth], mask));
            }
        }
        ASSERT(depth == 1);
        if (opnd_get_reg(k) != DR_REG_K0) {
            mask_expand(dc, &seq, k, h * 32, bytes ? 1 : 2, mask);
            mask_merge(dc, &seq, partial[0], mask_vector_part(dst, h * 32, size), is_avx512_zero_mask(instr), mask, ctl);
        }
        if (halves == 2 && h == 0)
            instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, tmp[temps - 1], partial[0]));
    }
    /* A VEX.128 write already cleared bits 255:128 in the result register.
     * Commit all 256 bits and clear the virtual ZMM upper half for VL < 512.
     */
    opnd_t result = opnd_create_reg(reg_resize_to_opsz(opnd_get_reg(partial[0]), OPSZ_32));
    if (!direct)
        instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, mask_vector_part(dst, 0, OPSZ_32),
                                                  halves == 2 ? tmp[temps - 1] : result));
    if (halves == 1)
        instrlist_append(&seq, INSTR_CREATE_vpxor(dc, result, result, result));
    instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, mask_vector_part(dst, 32, OPSZ_32), result));
    mask_restore_vectors(dc, &seq, tmp, count);
    instrlist_remove(ilist, instr);
    instr_destroy(dc, instr);
    return seq.first;
}

instr_t *
rw_func_scalar_insert(dcontext_t *dc, instrlist_t *ilist, instr_t *instr, app_pc instr_start)
{
    scalar_seq_t s = { 0 };
    instrlist_init(&s.seq);
    int op = instr_get_opcode(instr);
    opnd_t dst = instr_get_dst(instr, 0);
    opnd_t a = scalar_src(dc, &s, instr, instr_get_src(instr, 0));
    opnd_t b = scalar_src(dc, &s, instr, instr_get_src(instr, 1));
    opnd_t c = scalar_src(dc, &s, instr, instr_get_src(instr, 2));
    if (IS_HIGH_XMM_REG(opnd_get_reg(dst)))
        dst = scalar_tmp(dc, &s, instr);
    instrlist_append(&s.seq, instr_create_1dst_3src(dc, op == OP_vpinsrq ? OP_vpinsrd : op, dst, a, b, c));
    return scalar_finish(dc, &s, ilist, instr, dst);
}

instr_t *
rw_func_vpextr_(dcontext_t *dc, instrlist_t *ilist, instr_t *instr, app_pc instr_start)
{
    scalar_seq_t s = { 0 };
    instrlist_init(&s.seq);
    int op = instr_get_opcode(instr);
    opnd_t a = scalar_src(dc, &s, instr, instr_get_src(instr, 0));
    opnd_t b = scalar_src(dc, &s, instr, instr_get_src(instr, 1));
    /* In DR's VEX table VPEXTRD with a qword destination selects W=1. */
    instrlist_append(&s.seq, instr_create_1dst_2src(dc, op == OP_vpextrq ? OP_vpextrd : op,
                                                   instr_get_dst(instr, 0), a, b));
    return restore_spills(dc, &s, ilist, instr);
}

/* Snapshot the physical low half next to its TLS-backed high half. */
static ushort
scatter_source(dcontext_t *dc, instrlist_t *seq, reg_id_t reg)
{
    reg_id_t ymm = reg_resize_to_opsz(reg, OPSZ_32);
    ushort slot = TLS_ZMM_idx_SLOT(TO_YMM_REG_INDEX(ymm));
    if (!IS_HIGH_YMM_REG(ymm))
        instrlist_append(seq, SAVE_SIMD_TO_SIZED_TLS(dc, ymm, slot, OPSZ_32));
    return slot;
}

instr_t *
rw_func_scatter(dcontext_t *dc, instrlist_t *ilist, instr_t *instr, app_pc instr_start)
{
    int op = instr_get_opcode(instr);
    bool index64 = op == OP_vpscatterqd || op == OP_vpscatterqq || op == OP_vscatterqps || op == OP_vscatterqpd;
    opnd_t dst = instr_get_dst(instr, 0), src = instr_get_src(instr, 1);
    opnd_t mask = mask_slot(instr_get_src(instr, 0), OPSZ_8);
    reg_id_t index = opnd_get_index(dst);
    uint width = opnd_size_in_bytes(opnd_get_size(dst));
    /* The decoded Ve operand has the larger of the two vector widths. */
    uint lanes = opnd_size_in_bytes(opnd_get_size(src)) / (index64 ? 8 : width);
    instrlist_t seq;
    instrlist_init(&seq);
    ushort indices = scatter_source(dc, &seq, index);
    ushort data = scatter_source(dc, &seq, opnd_get_reg(src));
    opnd_t value;
    mask_spill_vectors(dc, &seq, instr, &value, 1, true);
    reg_id_t scratch = instr_uses_reg(instr, DR_REG_R10) ? DR_REG_R11 : DR_REG_R10;
    instrlist_append(&seq, SAVE_TO_TLS(dc, scratch, TLS_REG1_SLOT));
    mask_save_flags(dc, &seq);
    bool addr32 = reg_is_32bit(opnd_get_base(dst)) || opnd_is_disp_short_addr(dst);
    opnd_replace_reg(&dst, index, addr32 ? reg_64_to_32(scratch) : scratch);
    int mov = width == 8 ? OP_vmovq : OP_vmovd;
    for (uint i = 0; i < lanes; ++i) {
        instr_t *skip = INSTR_CREATE_label(dc);
        opnd_t bit = OPND_CREATE_INT8(i);
        instrlist_append(&seq, INSTR_CREATE_bt(dc, mask, bit));
        instrlist_meta_append(&seq, INSTR_CREATE_jcc(dc, OP_jnb, opnd_create_instr(skip)));
        opnd_t idx = OPND_TLS_FIELD_SZ(indices + i * (index64 ? 8 : 4), index64 ? OPSZ_8 : OPSZ_4);
        instrlist_append(&seq, instr_create_1dst_1src(dc, index64 ? OP_mov_ld : OP_movsxd,
                                                       opnd_create_reg(scratch), idx));
        opnd_t lane = OPND_TLS_FIELD_SZ(data + i * width, opnd_get_size(dst));
        instrlist_append(&seq, instr_create_1dst_1src(dc, mov, value, lane));
        instrlist_append(&seq, instr_create_1dst_1src(dc, mov, dst, value));
        instrlist_append(&seq, INSTR_CREATE_btr(dc, mask, bit));
        instrlist_append(&seq, skip);
    }
    instrlist_append(&seq, INSTR_CREATE_vpxor(dc, value, value, value));
    instrlist_append(&seq, INSTR_CREATE_vmovq(dc, mask, value));
    mask_restore_flags(dc, &seq);
    instrlist_append(&seq, RESTORE_FROM_TLS(dc, scratch, TLS_REG1_SLOT));
    mask_restore_vectors(dc, &seq, &value, 1);
    instrlist_remove(ilist, instr);
    instr_destroy(dc, instr);
    return seq.first;
}

/* Scale the exponent as an integer, so large values never overflow and no
 * intermediate multiply raises FP exceptions. Exponents >= 240/2032 are
 * already integral or non-finite. VROUND handles their NaNs, and also handles
 * DAZ for subnormals, which stay below half even at the largest scale. */
static void
round_scaled(dcontext_t *dc, instrlist_t *seq, opnd_t *r, bool single, uint imm)
{
    opnd_t x = r[0], exp = r[1], tmp = r[2], delta = r[3];
    int left = single ? OP_vpslld : OP_vpsllq;
    int right = single ? OP_vpsrld : OP_vpsrlq;
    int eq = single ? OP_vpcmpeqd : OP_vpcmpeqq;
    int gt = single ? OP_vpcmpgtd : OP_vpcmpgtq;
    uint mantissa = single ? 23 : 52;
    opnd_t scale = OPND_TLS_FIELD_SZ(TLS_REG2_SLOT, OPSZ_4);
    instrlist_append(seq, INSTR_CREATE_mov_st(dc, scale, OPND_CREATE_INT32(imm >> 4)));
    instrlist_append(seq, INSTR_CREATE_vpbroadcastd(dc, delta, scale));
    instrlist_append(seq, instr_create_1dst_2src(dc, left, delta, OPND_CREATE_INT8(mantissa), delta));
    instrlist_append(seq, instr_create_1dst_2src(dc, left, exp, OPND_CREATE_INT8(1), x));
    instrlist_append(seq, instr_create_1dst_2src(dc, right, exp, OPND_CREATE_INT8(mantissa + 1), exp));
    instrlist_append(seq, INSTR_CREATE_vpcmpeqd(dc, tmp, tmp, tmp));
    instrlist_append(seq, instr_create_1dst_2src(dc, right, tmp, OPND_CREATE_INT8(mantissa + 5), tmp));
    instrlist_append(seq, instr_create_1dst_2src(dc, left, tmp, OPND_CREATE_INT8(4), tmp));
    instrlist_append(seq, instr_create_1dst_2src(dc, gt, tmp, tmp, exp));
    instrlist_append(seq, INSTR_CREATE_vpand(dc, delta, delta, tmp));
    instrlist_append(seq, INSTR_CREATE_vpxor(dc, tmp, tmp, tmp));
    instrlist_append(seq, instr_create_1dst_2src(dc, eq, exp, exp, tmp));
    instrlist_append(seq, INSTR_CREATE_vpandn(dc, exp, exp, delta));
    instrlist_append(seq, instr_create_1dst_2src(dc, single ? OP_vpaddd : OP_vpaddq, x, x, exp));
    instrlist_append(seq, instr_create_1dst_2src(dc, single ? OP_vroundps : OP_vroundpd, x, x, OPND_CREATE_INT8(imm & 15)));
    /* A rounded zero retains its sign and must not have its exponent reduced. */
    instrlist_append(seq, instr_create_1dst_2src(dc, left, exp, OPND_CREATE_INT8(1), x));
    instrlist_append(seq, instr_create_1dst_2src(dc, eq, exp, exp, tmp));
    instrlist_append(seq, INSTR_CREATE_vpandn(dc, delta, exp, delta));
    instrlist_append(seq, instr_create_1dst_2src(dc, single ? OP_vpsubd : OP_vpsubq, x, x, delta));
}

/* In the normalized value, only the exponent's low bit varies between
 * the intervals [1,2) and [0.5,1). Zero and infinity always return +/-1. */
static void
get_mantissa(dcontext_t *dc, instrlist_t *seq, opnd_t *r, bool single, uint imm)
{
    opnd_t x = r[0], exp = r[1], bias = r[2], tmp = r[3], inf = r[4], result = r[5];
    int left = single ? OP_vpslld : OP_vpsllq;
    int right = single ? OP_vpsrld : OP_vpsrlq;
    int eq = single ? OP_vpcmpeqd : OP_vpcmpeqq;
    int cmp = single ? OP_vcmpps : OP_vcmppd;
    opnd_t one = OPND_CREATE_INT8(1);
    instrlist_append(seq, INSTR_CREATE_vpandn(dc, result, inf, x));
    if (imm & 4) {
        instrlist_append(seq, instr_create_1dst_2src(dc, left, result, one, result));
        instrlist_append(seq, instr_create_1dst_2src(dc, right, result, one, result));
    }
    instrlist_append(seq, instr_create_1dst_2src(dc, right, tmp, one, inf));
    instrlist_append(seq, INSTR_CREATE_vpand(dc, tmp, inf, tmp));
    instrlist_append(seq, INSTR_CREATE_vpor(dc, result, result, tmp));
    if (imm & 3) {
        /* Interval 1 tests the parity of the unbiased exponent; interval 3
         * tests whether the significand is >= 1.5. */
        if ((imm & 3) == 1) {
            instrlist_append(seq, instr_create_1dst_2src(dc, left, bias, OPND_CREATE_INT8(single ? 23 : 52), bias));
            instrlist_append(seq, INSTR_CREATE_vpxor(dc, bias, bias, exp));
        } else if ((imm & 3) == 2)
            instrlist_append(seq, INSTR_CREATE_vpcmpeqd(dc, bias, bias, bias));
        else
            instrlist_append(seq, instr_create_1dst_2src(dc, left, bias, one, x));
        instrlist_append(seq, instr_create_1dst_2src(dc, left, tmp, one, tmp));
        instrlist_append(seq, INSTR_CREATE_vpandn(dc, tmp, tmp, inf));
        instrlist_append(seq, INSTR_CREATE_vpand(dc, bias, bias, tmp));
        instrlist_append(seq, INSTR_CREATE_vpxor(dc, tmp, tmp, tmp));
        instrlist_append(seq, instr_create_1dst_2src(dc, eq, tmp, exp, tmp));
        instrlist_append(seq, instr_create_1dst_2src(dc, eq, exp, exp, inf));
        instrlist_append(seq, INSTR_CREATE_vpor(dc, tmp, tmp, exp));
        instrlist_append(seq, INSTR_CREATE_vpandn(dc, bias, tmp, bias));
        instrlist_append(seq, INSTR_CREATE_vpxor(dc, result, result, bias));
    }
    if (imm & 8) {
        /* SQRT(-Inf) raises invalid and returns indefinite. Never evaluate
         * a positive finite input, which could spuriously raise inexact. */
        instrlist_append(seq, INSTR_CREATE_vpxor(dc, tmp, tmp, tmp));
        instrlist_append(seq, instr_create_1dst_3src(dc, cmp, exp, x, tmp, OPND_CREATE_INT8(17)));
        instrlist_append(seq, INSTR_CREATE_vpcmpeqd(dc, tmp, tmp, tmp));
        instrlist_append(seq, instr_create_1dst_2src(dc, left, tmp, OPND_CREATE_INT8(single ? 23 : 52), tmp));
        instrlist_append(seq, INSTR_CREATE_vpand(dc, tmp, tmp, exp));
        instrlist_append(seq, instr_create_1dst_1src(dc, single ? OP_vsqrtps : OP_vsqrtpd, tmp, tmp));
        instrlist_append(seq, INSTR_CREATE_vpblendvb(dc, result, result, tmp, exp));
    }
    instrlist_append(seq, instr_create_1dst_3src(dc, cmp, tmp, x, x, OPND_CREATE_INT8(3)));
    instrlist_append(seq, INSTR_CREATE_vpblendvb(dc, x, result, x, tmp));
}

/* Multiply subnormals by 2^mantissa and everything else by one. The exact
 * multiply handles DAZ and quiets signaling NaNs. Its exponent field is
 * also the bias to subtract after scaling. */
static void
get_fp_parts(dcontext_t *dc, instrlist_t *seq, opnd_t *r, bool single, bool mantissa, uint imm)
{
    opnd_t x = r[0], exp = r[1], bias = r[2], tmp = r[3], inf = r[4];
    int left = single ? OP_vpslld : OP_vpsllq;
    int right = single ? OP_vpsrld : OP_vpsrlq;
    int eq = single ? OP_vpcmpeqd : OP_vpcmpeqq;
    uint fraction = single ? 23 : 52, normal = single ? 127 : 1023;
    opnd_t shift = OPND_CREATE_INT8(fraction);
    opnd_t constant = OPND_TLS_FIELD_SZ(TLS_REG2_SLOT, OPSZ_4);
    instrlist_append(seq, INSTR_CREATE_vpcmpeqd(dc, inf, inf, inf));
    instrlist_append(seq, instr_create_1dst_2src(dc, right, inf, OPND_CREATE_INT8(fraction + 1), inf));
    instrlist_append(seq, instr_create_1dst_2src(dc, left, inf, shift, inf));
    instrlist_append(seq, INSTR_CREATE_vpand(dc, exp, x, inf));
    instrlist_append(seq, INSTR_CREATE_vpxor(dc, tmp, tmp, tmp));
    instrlist_append(seq, instr_create_1dst_2src(dc, eq, exp, exp, tmp));
    if (mantissa && (imm & 8)) {
        /* A rejected negative subnormal raises invalid *instead* of denormal.
         * Substitute -Inf before multiplying, except when DAZ makes it -0. */
        opnd_t reject = r[5];
        instrlist_append(seq, instr_create_1dst_2src(dc, left, reject, OPND_CREATE_INT8(1), x));
        instrlist_append(seq, instr_create_1dst_2src(dc, eq, reject, reject, tmp));
        instrlist_append(seq, INSTR_CREATE_vpandn(dc, reject, reject, exp));
        instrlist_append(seq, INSTR_CREATE_vpand(dc, reject, reject, x));
        instrlist_append(seq, INSTR_CREATE_vstmxcsr(dc, constant));
        instrlist_append(seq, INSTR_CREATE_vpbroadcastd(dc, tmp, constant));
        instrlist_append(seq, INSTR_CREATE_vpslld(dc, tmp, OPND_CREATE_INT8(25), tmp));
        instrlist_append(seq, INSTR_CREATE_vpandn(dc, reject, tmp, reject));
        instrlist_append(seq, INSTR_CREATE_vpcmpeqd(dc, tmp, tmp, tmp));
        instrlist_append(seq, instr_create_1dst_2src(dc, left, tmp, shift, tmp));
        instrlist_append(seq, instr_create_1dst_3src(dc, single ? OP_vblendvps : OP_vblendvpd, x, x, tmp, reject));
    }
    instrlist_append(seq, INSTR_CREATE_mov_st(dc, constant, OPND_CREATE_INT32(normal)));
    instrlist_append(seq, INSTR_CREATE_vpbroadcastd(dc, bias, constant));
    instrlist_append(seq, INSTR_CREATE_mov_st(dc, constant, OPND_CREATE_INT32(normal + fraction)));
    instrlist_append(seq, INSTR_CREATE_vpbroadcastd(dc, tmp, constant));
    instrlist_append(seq, INSTR_CREATE_vpblendvb(dc, bias, bias, tmp, exp));
    instrlist_append(seq, instr_create_1dst_2src(dc, left, tmp, shift, bias));
    instrlist_append(seq, instr_create_1dst_2src(dc, single ? OP_vmulps : OP_vmulpd, x, x, tmp));
    instrlist_append(seq, INSTR_CREATE_vpand(dc, exp, x, inf));
    if (mantissa) {
        get_mantissa(dc, seq, r, single, imm);
        return;
    }
    instrlist_append(seq, instr_create_1dst_2src(dc, right, tmp, shift, exp));
    instrlist_append(seq, INSTR_CREATE_vpsubd(dc, bias, tmp, bias));
    if (!single) {
        /* Gather the low dwords of the qword exponents for VCVTDQ2PD. */
        opnd_t order = OPND_CREATE_INT8((int8_t)0xd8);
        instrlist_append(seq, INSTR_CREATE_vpshufd(dc, bias, bias, order));
        if (opnd_get_size(x) == OPSZ_32)
            instrlist_append(seq, INSTR_CREATE_vpermq(dc, bias, bias, order));
    }
    instrlist_append(seq, instr_create_1dst_1src(dc, single ? OP_vcvtdq2ps : OP_vcvtdq2pd, bias, bias));
    /* Both infinities map to +Inf, both zeros to -Inf. Keep NaN payloads. */
    instrlist_append(seq, INSTR_CREATE_vpcmpeqd(dc, tmp, tmp, tmp));
    instrlist_append(seq, instr_create_1dst_2src(dc, left, tmp, shift, tmp));
    instrlist_append(seq, instr_create_1dst_2src(dc, eq, r[5], x, tmp));
    instrlist_append(seq, INSTR_CREATE_vpblendvb(dc, x, x, inf, r[5]));
    instrlist_append(seq, instr_create_1dst_2src(dc, eq, r[5], exp, inf));
    instrlist_append(seq, INSTR_CREATE_vpblendvb(dc, x, bias, x, r[5]));
    instrlist_append(seq, INSTR_CREATE_vpxor(dc, bias, bias, bias));
    instrlist_append(seq, instr_create_1dst_2src(dc, eq, exp, exp, bias));
    instrlist_append(seq, INSTR_CREATE_vpblendvb(dc, x, x, tmp, exp));
}

/* REDUCE rounds to a multiple of 2^-M, but only the final subtraction
 * can raise precision. Both infinities return +0 even under round-down. */
static void
reduce_fp(dcontext_t *dc, instrlist_t *seq, opnd_t *r, bool single, uint imm)
{
    opnd_t x = r[0], tmp = r[1], original = r[4], inf = r[5];
    int left = single ? OP_vpslld : OP_vpsllq;
    instrlist_append(seq, instr_create_1dst_2src(dc, left, tmp, OPND_CREATE_INT8(1), x));
    fp_splat_dword(dc, seq, inf, single ? 255 : 2047);
    instrlist_append(seq, instr_create_1dst_2src(dc, left, inf, OPND_CREATE_INT8(single ? 24 : 53), inf));
    instrlist_append(seq, instr_create_1dst_2src(dc, single ? OP_vpcmpeqd : OP_vpcmpeqq, inf, tmp, inf));
    instrlist_append(seq, INSTR_CREATE_vpandn(dc, original, inf, x));
    instrlist_append(seq, INSTR_CREATE_vmovdqu(dc, x, original));
    if (imm >= 16)
        round_scaled(dc, seq, r, single, imm | 8);
    else
        instrlist_append(seq, instr_create_1dst_2src(dc, single ? OP_vroundps : OP_vroundpd, x, x, OPND_CREATE_INT8(12)));
    instrlist_append(seq, instr_create_1dst_2src(dc, single ? OP_vsubps : OP_vsubpd, x, original, x));
    instrlist_append(seq, INSTR_CREATE_vpandn(dc, x, inf, x));
}

/* VRCP14 and VRSQRT14 of r[0] into r[0], bit-exact with Intel's reference
 * (the SDM's definition), using r[1..5]. csr holds the application's MXCSR,
 * which supplies DAZ and FTZ. The sequence is integer apart from exact
 * conversions, so it raises no FP flags and ignores RC. Doubles index and
 * interpolate on the top 23 fraction bits, as the reference does. */
static void
approx_reciprocal(dcontext_t *dc, instrlist_t *seq, opnd_t *r, opnd_t csr, bool single, bool root)
{
    opnd_size_t size = opnd_get_size(r[0]);
    opnd_t x = r[0], r1 = r[1], r2 = r[2], r3 = r[3], r4 = r[4], r5 = r[5];
    int shr = single ? OP_vpsrld : OP_vpsrlq, shl = single ? OP_vpslld : OP_vpsllq;
    int eq = single ? OP_vpcmpeqd : OP_vpcmpeqq, gt = single ? OP_vpcmpgtd : OP_vpcmpgtq;
    int add = single ? OP_vpaddd : OP_vpaddq, sub = single ? OP_vpsubd : OP_vpsubq;
    int blend = single ? OP_vblendvps : OP_vblendvpd;
    uint exp_shift = single ? 23 : 52;
#define RCP_K(c) opnd_create_rel_addr(single ? (void *)consts->approx_dwords[c] : (void *)consts->approx_qwords[c], size)
#define RCP_OP(op, d, a, b) instrlist_append(seq, instr_create_1dst_2src(dc, op, d, a, b))
#define RCP_SHIFT(op, d, n, s) RCP_OP(op, d, OPND_CREATE_INT8(n), s)
#define RCP_BLEND(op, d, a, b, m) instrlist_append(seq, instr_create_1dst_3src(dc, op, d, a, b, m))
    /* d = all-ones in lanes where MXCSR bit 'bit' is set. */
#define RCP_CSR_MASK(d, bit)                                                \
    do {                                                                    \
        instrlist_append(seq, INSTR_CREATE_vpbroadcastd(dc, d, csr));       \
        RCP_SHIFT(OP_vpslld, d, 31 - (bit), d);                             \
        RCP_SHIFT(OP_vpsrad, d, 31, d);                                     \
    } while (0)
    /* v (r1): |x| with denormals normalized as integers converted exactly
     * (zero under DAZ); r3: the exponent this adds, in those lanes. */
    RCP_OP(OP_vpand, r1, x, RCP_K(RCP14_ABS));
    RCP_SHIFT(shr, r2, exp_shift, r1);
    RCP_OP(eq, r3, r2, RCP_K(RCP14_ZERO));
    if (single) {
        RCP_SHIFT(OP_vpslld, r4, 1, r1);
        RCP_OP(OP_vpand, r4, r4, r3);
        instrlist_append(seq, INSTR_CREATE_vcvtdq2ps(dc, r4, r4));
    } else {
        RCP_OP(OP_vpand, r4, r1, r3);
        RCP_OP(OP_vpor, r4, r4, RCP_K(RCP14_MAGIC));
        RCP_OP(OP_vsubpd, r4, r4, RCP_K(RCP14_MAGIC));
        RCP_OP(OP_vpand, r4, r4, RCP_K(RCP14_ABS)); /* RC down gives -0 */
    }
    RCP_CSR_MASK(r5, 6);
    RCP_OP(OP_vpandn, r4, r5, r4);
    RCP_BLEND(OP_vpblendvb, r1, r1, r4, r3);
    RCP_OP(OP_vpand, r3, r3, RCP_K(RCP14_BIAS));
    RCP_SHIFT(shr, r2, exp_shift, r1);
    /* Rows and exponents. Exact powers (of 2, or of 4 for RSQRT14) use the
     * exact row; RSQRT14 sends zeros and negative numbers to rows with the
     * right fraction and forces the maximum exponent. */
    opnd_t row, d, e;
    if (single)
        RCP_OP(OP_vpand, r4, r1, RCP_K(RCP14_M23));
    if (root) {
        RCP_OP(eq, r5, r1, RCP_K(RCP14_ZERO));
        if (single) {
            RCP_OP(OP_vpandn, r1, r2, RCP_K(RCP14_ONE));
            RCP_OP(OP_vpsubd, r2, r3, r2);
            RCP_OP(OP_vpaddd, r2, r2, RCP_K(RCP14_HALF_BIAS));
            RCP_SHIFT(OP_vpsrad, r2, 1, r2);
            RCP_OP(OP_vpor, r3, r4, r1);
            RCP_OP(eq, r3, r3, RCP_K(RCP14_ZERO));
            RCP_OP(OP_vpsubd, r2, r2, r3);
            row = r1, e = r2, d = r4;
        } else {
            /* 64-bit lanes have no arithmetic shift: keep the sum positive. */
            RCP_SHIFT(shl, r4, 12, r1);
            RCP_SHIFT(shr, r1, 29, r1);
            RCP_OP(OP_vpand, r1, r1, RCP_K(RCP14_M23));
            RCP_OP(OP_vpsubq, r3, r3, r2);
            RCP_OP(OP_vpandn, r2, r2, RCP_K(RCP14_ONE));
            RCP_OP(OP_vpaddq, r3, r3, RCP_K(RCP14_HALF_BIAS));
            RCP_SHIFT(OP_vpsrlq, r3, 1, r3);
            RCP_OP(OP_vpor, r4, r4, r2);
            RCP_OP(eq, r4, r4, RCP_K(RCP14_ZERO));
            RCP_OP(OP_vpsubq, r3, r3, r4);
            row = r2, e = r3, d = r1;
        }
        /* The exact flag is in the register d still holds for doubles. */
        opnd_t flag = single ? r3 : r4, m23 = single ? r4 : r1;
        RCP_OP(OP_vpand, flag, flag, RCP_K(RCP14_EXACT_ROW));
        RCP_OP(OP_vpor, row, row, flag);
        RCP_SHIFT(shr, flag, 18, m23);
        RCP_SHIFT(shl, flag, 1, flag);
        RCP_OP(OP_vpor, row, row, flag);
        RCP_SHIFT(shr, d, 8, m23);
    } else {
        if (single)
            RCP_OP(eq, r5, r4, RCP_K(RCP14_ZERO));
        else {
            RCP_SHIFT(shl, r4, 12, r1);
            RCP_OP(eq, r5, r4, RCP_K(RCP14_ZERO));
            RCP_SHIFT(shr, r4, 29, r1);
            RCP_OP(OP_vpand, r4, r4, RCP_K(RCP14_M23));
        }
        RCP_OP(sub, r2, r3, r2);
        RCP_OP(sub, r2, r2, r5);
        RCP_SHIFT(shr, r1, 17, r4);
        RCP_OP(OP_vpand, r5, r5, RCP_K(RCP14_EXACT_ROW));
        RCP_OP(OP_vpor, r1, r1, r5);
        RCP_SHIFT(shr, r4, 7, r4);
        row = r1, e = r2, d = r4;
    }
    /* D = (fraction bits below the row) - 512, signed. */
    RCP_OP(OP_vpand, d, d, RCP_K(RCP14_D_MASK));
    RCP_OP(sub, d, d, RCP_K(RCP14_D_MID));
    opnd_t spare = single || !root ? r3 : r4;
    if (root) {
        RCP_OP(OP_vpandn, spare, r5, x);
        RCP_BLEND(blend, row, row, RCP_K(RCP14_NAN_ROW), spare);
        RCP_BLEND(blend, row, row, RCP_K(RCP14_EXACT_ROW), r5);
        RCP_OP(add, e, e, RCP_K(RCP14_EXP_OFFSET));
        RCP_BLEND(blend, e, e, RCP_K(RCP14_EXP_MAX), spare);
        RCP_BLEND(blend, e, e, RCP_K(RCP14_EXP_MAX), r5);
    }
    /* r5 = rows[row]: VPERMD each group of eight, keeping the group whose
     * base the running index has reached (its low 3 bits stay the offset).
     * A double's row is its low dword; its high dword reads junk that the
     * masks below drop. */
    {
        opnd_t k = opnd_create_reg(reg_resize_to_opsz(opnd_get_reg(row), OPSZ_32));
        opnd_t acc = opnd_create_reg(reg_resize_to_opsz(opnd_get_reg(r5), OPSZ_32));
        opnd_t part = opnd_create_reg(reg_resize_to_opsz(opnd_get_reg(spare), OPSZ_32));
        uint(*groups)[8] = consts->approx_rows[root ? 1 : 0];
        instrlist_append(seq, INSTR_CREATE_vpermd(dc, acc, k, opnd_create_rel_addr(groups[0], OPSZ_32)));
        for (int g = 1; g < RCP14_GROUPS; ++g) {
            RCP_OP(OP_vpsubd, k, k, opnd_create_rel_addr(consts->approx_dwords[RCP14_EIGHT], OPSZ_32));
            instrlist_append(seq, INSTR_CREATE_vpermd(dc, part, k, opnd_create_rel_addr(groups[g], OPSZ_32)));
            RCP_BLEND(OP_vblendvps, acc, part, acc, k);
        }
    }
    /* T = 128 * v - d * D; the result fraction is bits 24..9 of T. */
    RCP_OP(OP_vpand, spare, r5, RCP_K(RCP14_COEF));
    RCP_SHIFT(shr, r5, 6, r5);
    RCP_OP(OP_vpand, r5, r5, RCP_K(RCP14_VALUE));
    RCP_OP(single ? OP_vpmaddwd : OP_vpmuldq, d, spare, d);
    RCP_OP(sub, r5, r5, d);
    if (single)
        RCP_SHIFT(OP_vpsrld, r5, 2, r5);
    else
        RCP_SHIFT(OP_vpsllq, r5, 27, r5);
    RCP_OP(OP_vpand, r5, r5, RCP_K(RCP14_FRACTION));
    if (root) {
        /* Results are always normal: insert the exponent and sign, then
         * turn +Inf's result into +0. */
        RCP_SHIFT(shl, e, exp_shift, e);
        RCP_OP(OP_vpor, r5, r5, e);
        RCP_OP(OP_vpand, e, x, RCP_K(RCP14_SIGN));
        RCP_OP(OP_vpor, r5, r5, e);
        RCP_OP(eq, e, x, RCP_K(RCP14_INF));
        RCP_OP(OP_vpandn, r5, e, r5);
    } else {
        /* Biased exponent E. E > 254 overflows to infinity; E <= 0 gives a
         * denormal 1.f >> (1 - E), which FTZ flushes. */
        RCP_OP(add, r2, r2, RCP_K(RCP14_EXP_BASE));
        RCP_OP(add, r1, r2, RCP_K(RCP14_MINUS_TWO));
        RCP_OP(OP_vpxor, r1, r1, RCP_K(RCP14_ALL_ONES));
        RCP_OP(gt, r3, r1, RCP_K(RCP14_ZERO));
        RCP_OP(OP_vpand, r1, r1, r3);
        RCP_BLEND(blend, r2, r2, RCP_K(RCP14_ONE), r3);
        RCP_OP(gt, r4, r2, RCP_K(RCP14_EXP_LIMIT));
        RCP_BLEND(blend, r2, r2, RCP_K(RCP14_EXP_MAX), r4);
        RCP_OP(OP_vpandn, r5, r4, r5);
        RCP_SHIFT(shl, r2, exp_shift, r2);
        RCP_OP(OP_vpor, r5, r5, r2);
        RCP_OP(single ? OP_vpsrlvd : OP_vpsrlvq, r5, r5, r1);
        RCP_CSR_MASK(r2, 15);
        RCP_OP(OP_vpand, r2, r2, r3);
        RCP_OP(OP_vpandn, r5, r2, r5);
        RCP_OP(OP_vpand, r1, x, RCP_K(RCP14_ABS));
        RCP_OP(eq, r3, r1, RCP_K(RCP14_INF));
        RCP_OP(OP_vpandn, r5, r3, r5);
        RCP_OP(OP_vpand, r3, x, RCP_K(RCP14_SIGN));
        RCP_OP(OP_vpor, r5, r5, r3);
    }
    /* NaN inputs return themselves, quieted. */
    RCP_OP(OP_vpand, r1, x, RCP_K(RCP14_ABS));
    RCP_OP(gt, r1, r1, RCP_K(RCP14_INF));
    RCP_OP(OP_vpor, r2, x, RCP_K(RCP14_QUIET));
    RCP_BLEND(OP_vpblendvb, x, r5, r2, r1);
#undef RCP_K
#undef RCP_OP
#undef RCP_SHIFT
#undef RCP_BLEND
#undef RCP_CSR_MASK
}

instr_t *
rw_func_unary_fp(dcontext_t *dc, instrlist_t *ilist, instr_t *instr, app_pc instr_start)
{
    int op = instr_get_opcode(instr);
    bool getexp = op >= OP_vgetexppd && op <= OP_vgetexpss;
    bool getmant = op >= OP_vgetmantpd && op <= OP_vgetmantss;
    bool root = op >= OP_vrsqrt14pd && op <= OP_vrsqrt14ss;
    bool reciprocal = root || (op >= OP_vrcp14pd && op <= OP_vrcp14ss);
    bool round = op >= OP_vrndscalepd && op <= OP_vrndscaless;
    bool reduce = op >= OP_vreducepd && op <= OP_vreducess;
    bool single = op == OP_vrndscaless || op == OP_vrndscaleps || op == OP_vgetexpss || op == OP_vgetexpps ||
                  op == OP_vgetmantss || op == OP_vgetmantps || op == OP_vrcp14ss || op == OP_vrcp14ps ||
                  op == OP_vrsqrt14ss || op == OP_vrsqrt14ps || op == OP_vreducess || op == OP_vreduceps;
    bool scalar = op == OP_vrndscaless || op == OP_vrndscalesd || op == OP_vgetexpss || op == OP_vgetexpsd ||
                  op == OP_vgetmantss || op == OP_vgetmantsd || op == OP_vrcp14ss || op == OP_vrcp14sd ||
                  op == OP_vrsqrt14ss || op == OP_vrsqrt14sd || op == OP_vreducess || op == OP_vreducesd;
    opnd_t dst = instr_get_dst(instr, 0), k = instr_get_src(instr, 0);
    opnd_t src = instr_get_src(instr, instr_num_srcs(instr) - 1);
    bool masked = opnd_get_reg(k) != DR_REG_K0;
    bool sae = !reciprocal && opnd_is_reg(src) && instr_get_prefix_flag(instr, PREFIX_EVEX_b);
    uint imm = round || getmant || reduce ? (byte)opnd_get_immed_int(instr_get_src(instr, 1)) : 0;
    if (round && scalar && !masked && !sae && imm < 16) {
        scalar_seq_t s = { 0 };
        instrlist_init(&s.seq);
        opnd_t merge = scalar_src(dc, &s, instr, instr_get_src(instr, 2));
        opnd_t input = scalar_src(dc, &s, instr, src);
        opnd_t result = IS_HIGH_XMM_REG(opnd_get_reg(dst)) ? scalar_tmp(dc, &s, instr) : dst;
        instrlist_append(&s.seq, instr_create_1dst_3src(dc, single ? OP_vroundss : OP_vroundsd,
                                                       result, merge, input, OPND_CREATE_INT8(imm)));
        return scalar_finish(dc, &s, ilist, instr, result);
    }
    uint width = single ? 4 : 8, bytes = opnd_size_in_bytes(opnd_get_size(dst));
    instrlist_t seq;
    instrlist_init(&seq);
    opnd_t regs[6];
    int count = getexp || getmant || reduce || reciprocal ? 6 : imm >= 16 ? 4 : 3;
    mask_spill_vectors(dc, &seq, instr, regs, count, bytes == 16);
    opnd_t x = regs[0], mask = regs[1], tmp = regs[2];
    opnd_size_t size = opnd_get_size(x);
    opnd_t saved = OPND_TLS_FIELD_SZ(TLS_REG1_SLOT, OPSZ_4);
    opnd_t quiet = OPND_TLS_FIELD_SZ(TLS_REG1_SLOT + 4, OPSZ_4);
    if (sae || reduce) {
        instrlist_append(&seq, INSTR_CREATE_vstmxcsr(dc, saved));
        instrlist_append(&seq, INSTR_CREATE_vstmxcsr(dc, quiet));
        mask_save_flags(dc, &seq);
        /* REDUCE uses the same RC for rounding and subtraction. Only IE and
         * (unless suppressed) PE may propagate back to the caller. */
        uint control = sae ? 0x1f80 : 0x0900 | ((imm & 8) ? 0x1000 : 0);
        if (reduce && !(imm & 4)) {
            instrlist_append(&seq, INSTR_CREATE_and(dc, quiet, OPND_CREATE_INT32(0x9fff)));
            control |= (imm & 3) << 13;
        }
        instrlist_append(&seq, INSTR_CREATE_or(dc, quiet, OPND_CREATE_INT32(control)));
        mask_restore_flags(dc, &seq);
        instrlist_append(&seq, INSTR_CREATE_vldmxcsr(dc, quiet));
    }
    /* RCP14 and RSQRT14 read DAZ and FTZ from this copy. */
    if (reciprocal)
        instrlist_append(&seq, INSTR_CREATE_vstmxcsr(dc, quiet));
    for (uint offset = 0; offset < bytes; offset += 32) {
        opnd_t out = mask_vector_part(dst, offset, size);
        if (scalar && !opnd_is_reg(src)) {
            if (masked) {
                scalar_mask(dc, &seq, mask, opnd_get_reg(k), single);
                opnd_set_size(&src, OPSZ_16);
                instrlist_append(&seq, single ? INSTR_CREATE_vmaskmovps(dc, x, mask, src)
                                              : INSTR_CREATE_vmaskmovpd(dc, x, mask, src));
            } else
                instrlist_append(&seq, instr_create_1dst_1src(dc, single ? OP_vmovd : OP_vmovq, x, src));
        } else {
            mask_load_operand(dc, &seq, src, k, offset, width, x, mask, tmp);
            if (masked) {
                mask_expand(dc, &seq, k, offset, width, mask);
                instrlist_append(&seq, INSTR_CREATE_vpand(dc, x, x, mask));
            }
            if (scalar) {
                opnd_t shift = OPND_CREATE_INT8(16 - width);
                instrlist_append(&seq, INSTR_CREATE_vpslldq(dc, x, shift, x));
                instrlist_append(&seq, INSTR_CREATE_vpsrldq(dc, x, shift, x));
            }
        }
        if (reciprocal)
            approx_reciprocal(dc, &seq, regs, quiet, single, root);
        else if (reduce) {
            reduce_fp(dc, &seq, regs, single, imm);
        } else if (!round)
            get_fp_parts(dc, &seq, regs, single, getmant, imm);
        else if (imm >= 16)
            round_scaled(dc, &seq, regs, single, imm);
        else
            instrlist_append(&seq, instr_create_1dst_2src(dc, single ? OP_vroundps : OP_vroundpd, x, x, OPND_CREATE_INT8(imm)));
        if (masked && (!round || !is_avx512_zero_mask(instr))) {
            mask_expand(dc, &seq, k, offset, width, mask);
            mask_merge(dc, &seq, x, out, is_avx512_zero_mask(instr), mask, tmp);
        }
        if (scalar) {
            opnd_t merge = instr_get_src(instr, (round || getmant || reduce ? 2 : 1));
            instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, tmp, mask_vector_part(merge, 0, size)));
            instrlist_append(&seq, instr_create_1dst_2src(dc, single ? OP_vmovss : OP_vmovsd, x, tmp, x));
        }
        instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, out, x));
    }
    if (reduce && !sae) {
        instrlist_append(&seq, INSTR_CREATE_vstmxcsr(dc, quiet));
        instrlist_append(&seq, INSTR_CREATE_vmovd(dc, mask_xmm(x), quiet));
        fp_splat_dword(dc, &seq, mask_xmm(tmp), (imm & 8) ? 1 : 0x21);
        instrlist_append(&seq, INSTR_CREATE_vpand(dc, x, x, tmp));
        instrlist_append(&seq, INSTR_CREATE_vmovd(dc, mask_xmm(tmp), saved));
        instrlist_append(&seq, INSTR_CREATE_vpor(dc, x, x, tmp));
        instrlist_append(&seq, INSTR_CREATE_vmovd(dc, saved, mask_xmm(x)));
    }
    if (sae || reduce)
        instrlist_append(&seq, INSTR_CREATE_vldmxcsr(dc, saved));
    mask_zero_upper(dc, &seq, dst, bytes, x);
    mask_restore_vectors(dc, &seq, regs, count);
    instrlist_remove(ilist, instr);
    instr_destroy(dc, instr);
    return seq.first;
}

/* SHUF*X* selects whole 128-bit lanes before applying the element mask.
 * Compute both halves first, since either input can alias the destination. */
instr_t *
rw_func_shuffle_lanes(dcontext_t *dc, instrlist_t *ilist, instr_t *instr, app_pc instr_start)
{
    int op = instr_get_opcode(instr);
    uint width = op == OP_vshuff64x2 || op == OP_vshufi64x2 ? 8 : 4;
    opnd_t k = instr_get_src(instr, 0), dst = instr_get_dst(instr, 0);
    uint imm = (byte)opnd_get_immed_int(instr_get_src(instr, 1));
    opnd_t left = instr_get_src(instr, 2), right = instr_get_src(instr, 3);
    uint bytes = opnd_size_in_bytes(opnd_get_size(dst));
    bool broadcast = instr_get_prefix_flag(instr, PREFIX_EVEX_b);
    instrlist_t seq;
    instrlist_init(&seq);
    opnd_t regs[4];
    int count = bytes == 64 ? 4 : 3;
    mask_spill_vectors(dc, &seq, instr, regs, count, false);
    opnd_t a = regs[0], b = regs[1];
    for (uint offset = 0; offset < bytes; offset += 32) {
        opnd_t result = regs[2 + offset / 32];
        opnd_t src = offset == 0 ? left : right;
        uint control = bytes == 64 ? (imm & 3) | ((imm & 12) << 2)
                                   : 0x20 | (imm & 1) | ((imm & 2) << 3);
        if (offset && broadcast) {
            instrlist_append(&seq, instr_create_1dst_1src(dc, width == 4 ? OP_vpbroadcastd : OP_vpbroadcastq,
                                                            result, right));
        } else {
            instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, a, mask_vector_part(src, 0, OPSZ_32)));
            if (bytes == 64)
                instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, b, mask_vector_part(src, 32, OPSZ_32)));
            else
                mask_load_operand(dc, &seq, right, opnd_create_reg(DR_REG_K0), 0, width, b, a, result);
            instrlist_append(&seq, INSTR_CREATE_vperm2i128(dc, result, a, b, OPND_CREATE_INT8(control)));
        }
        if (opnd_get_reg(k) != DR_REG_K0) {
            mask_expand(dc, &seq, k, offset, width, a);
            mask_merge(dc, &seq, result, mask_vector_part(dst, offset, OPSZ_32), is_avx512_zero_mask(instr), a, b);
        }
        imm >>= 4;
    }
    for (uint offset = 0; offset < bytes; offset += 32)
        instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, mask_vector_part(dst, offset, OPSZ_32), regs[2 + offset / 32]));
    mask_zero_upper(dc, &seq, dst, bytes, a);
    mask_restore_vectors(dc, &seq, regs, count);
    instrlist_remove(ilist, instr);
    instr_destroy(dc, instr);
    return seq.first;
}

/* VALIGN concatenates full vectors, unlike lane-local VPALIGNR. For each
 * pair [A B], [C D] construct [B C] to bridge the AVX2 lane boundary. */
instr_t *
rw_func_align(dcontext_t *dc, instrlist_t *ilist, instr_t *instr, app_pc instr_start)
{
    uint width = instr_get_opcode(instr) == OP_valignd ? 4 : 8;
    opnd_t dst = instr_get_dst(instr, 0), k = instr_get_src(instr, 0);
    opnd_t high = instr_get_src(instr, 2), low = instr_get_src(instr, 3);
    uint bytes = opnd_size_in_bytes(opnd_get_size(dst));
    uint shift = (byte)opnd_get_immed_int(instr_get_src(instr, 1)) * width % bytes;
    uint parts = bytes == 64 ? 2 : 1;
    instrlist_t seq;
    instrlist_init(&seq);
    opnd_t r[5];
    mask_spill_vectors(dc, &seq, instr, r, 2 * parts + 1, bytes == 16);
    opnd_t bridge = r[2 * parts];
    opnd_size_t size = opnd_get_size(bridge);
    for (uint i = 0; i < parts; ++i) {
        mask_load_operand(dc, &seq, low, opnd_create_reg(DR_REG_K0), i * 32, width, r[i], bridge, bridge);
        instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, r[i + parts], mask_vector_part(high, i * 32, size)));
    }
    for (uint i = 0; i < parts; ++i) {
        opnd_t a = r[i + shift / 32], b = r[i + shift / 32 + 1];
        if (bytes > 16) {
            instrlist_append(&seq, INSTR_CREATE_vperm2i128(dc, bridge, a, b, OPND_CREATE_INT8(0x21)));
            if (shift & 16)
                a = bridge;
            else
                b = bridge;
        }
        instrlist_append(&seq, INSTR_CREATE_vpalignr(dc, r[i], b, a, OPND_CREATE_INT8(shift % 16)));
    }
    for (uint i = 0; i < parts; ++i) {
        opnd_t out = mask_vector_part(dst, i * 32, size);
        if (opnd_get_reg(k) != DR_REG_K0) {
            mask_expand(dc, &seq, k, i * 32, width, bridge);
            mask_merge(dc, &seq, r[i], out, is_avx512_zero_mask(instr), bridge, r[parts]);
        }
        instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, out, r[i]));
    }
    mask_zero_upper(dc, &seq, dst, bytes, bridge);
    mask_restore_vectors(dc, &seq, r, 2 * parts + 1);
    instrlist_remove(ilist, instr);
    instr_destroy(dc, instr);
    return seq.first;
}

/* VMPSADBW slides eight windows over B against one fixed dword of A.
 * For the high qword, start four bytes later and keep windows 4..7.
 * Repeat each three-bit control in both 128-bit lanes. */
static void
double_block_sad(dcontext_t *dc, instrlist_t *seq, opnd_t a, opnd_t b, opnd_t lo,
                 opnd_t hi, opnd_t control)
{
    instrlist_append(seq, INSTR_CREATE_vpshufd(dc, b, b, control));
    instrlist_append(seq, INSTR_CREATE_vmpsadbw(dc, lo, b, a, OPND_CREATE_INT8(0)));
    instrlist_append(seq, INSTR_CREATE_vmpsadbw(dc, hi, b, a, OPND_CREATE_INT8(9)));
    instrlist_append(seq, INSTR_CREATE_vpblendw(dc, lo, lo, hi, OPND_CREATE_INT8(0x0c)));
    instrlist_append(seq, INSTR_CREATE_vmpsadbw(dc, hi, b, a, OPND_CREATE_INT8(54)));
    instrlist_append(seq, INSTR_CREATE_vmpsadbw(dc, a, b, a, OPND_CREATE_INT8(63)));
    instrlist_append(seq, INSTR_CREATE_vpblendw(dc, hi, hi, a, OPND_CREATE_INT8((int8_t)0xc0)));
    instrlist_append(seq, INSTR_CREATE_vpblendw(dc, a, lo, hi, OPND_CREATE_INT8((int8_t)0xf0)));
}

/* These operations work independently in each 128-bit lane. Their memory
 * operands are full tuples even with an empty output mask. */
instr_t *
rw_func_shuffle(dcontext_t *dc, instrlist_t *ilist, instr_t *instr, app_pc instr_start)
{
    int op = instr_get_opcode(instr);
    uint width;
    switch (op) {
    case OP_vpacksswb: case OP_vpackuswb:
    case OP_vpalignr: case OP_vpshufb: case OP_vpunpcklbw: case OP_vpunpckhbw: width = 1; break;
    case OP_vpackssdw: case OP_vpackusdw: case OP_vdbpsadbw:
    case OP_vpshufhw: case OP_vpshuflw: case OP_vpunpcklwd: case OP_vpunpckhwd: width = 2; break;
    case OP_vpermilpd: case OP_vshufpd: case OP_vmovddup: case OP_vpunpcklqdq:
    case OP_vpunpckhqdq: case OP_vunpcklpd: case OP_vunpckhpd: width = 8; break;
    default: width = 4; break;
    }
    opnd_t dst = instr_get_dst(instr, 0);
    opnd_t k = op == OP_vpsadbw ? opnd_create_reg(DR_REG_K0) : instr_get_src(instr, 0);
    uint bytes = opnd_size_in_bytes(opnd_get_size(dst));
    int last = instr_num_srcs(instr) - 1;
    int first = op == OP_vpsadbw ? 0 : 1;
    int imm = -1;
    if (opnd_is_immed_int(instr_get_src(instr, first))) {
        imm = (byte)opnd_get_immed_int(instr_get_src(instr, first));
        ++first;
    } else if (opnd_is_immed_int(instr_get_src(instr, last))) {
        imm = (byte)opnd_get_immed_int(instr_get_src(instr, last));
        --last;
    }
    opnd_t right = instr_get_src(instr, last);
    instrlist_t seq;
    instrlist_init(&seq);
    opnd_t regs[4];
    int count = op == OP_vdbpsadbw ? 4 : opnd_get_reg(k) == DR_REG_K0 ? 2 : 3;
    mask_spill_vectors(dc, &seq, instr, regs, count, bytes == 16);
    opnd_t a = regs[0], b = regs[1];
    opnd_size_t size = opnd_get_size(a);
    uint input_width = op == OP_vpackssdw || op == OP_vpackusdw ? 4 : width;
    for (uint offset = 0; offset < bytes; offset += 32) {
        opnd_t out = mask_vector_part(dst, offset, size);
        if (op == OP_vmovddup && bytes == 16 && !opnd_is_reg(right)) {
            opnd_set_size(&right, OPSZ_8);
            instrlist_append(&seq, INSTR_CREATE_vmovq(dc, b, right));
        } else
            mask_load_operand(dc, &seq, right, opnd_create_reg(DR_REG_K0), offset, input_width, b, a, a);
        if (first != last) {
            opnd_t left = mask_vector_part(instr_get_src(instr, first), offset, size);
            instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, a, left));
        }
        if (imm >= 0) {
            opnd_t control = OPND_CREATE_INT8((int8_t)imm);
            if (op == OP_vdbpsadbw)
                double_block_sad(dc, &seq, a, b, regs[2], regs[3], control);
            else if (first == last)
                instrlist_append(&seq, instr_create_1dst_2src(dc, op, a, b, control));
            else
                instrlist_append(&seq, instr_create_1dst_3src(dc, op, a, a, b, control));
            if (op == OP_vshufpd || op == OP_vpermilpd)
                imm >>= 4;
        } else if (first == last)
            instrlist_append(&seq, instr_create_1dst_1src(dc, op, a, b));
        else
            instrlist_append(&seq, instr_create_1dst_2src(dc, op, a, a, b));
        if (opnd_get_reg(k) != DR_REG_K0) {
            mask_expand(dc, &seq, k, offset, width, b);
            mask_merge(dc, &seq, a, out, is_avx512_zero_mask(instr), b, regs[2]);
        }
        instrlist_append(&seq, INSTR_CREATE_vmovdqu(dc, out, a));
    }
    mask_zero_upper(dc, &seq, dst, bytes, a);
    mask_restore_vectors(dc, &seq, regs, count);
    instrlist_remove(ilist, instr);
    instr_destroy(dc, instr);
    return seq.first;
}

/* =======================================================
 *      mask register related instr rewrite functions
 * ======================================================= */

instr_t *
rw_func_kmov(dcontext_t *dc, instrlist_t *ilist, instr_t *instr, app_pc instr_start)
{
    opnd_t src = instr_get_src(instr, 0);
    opnd_t dst = instr_get_dst(instr, 0);
    opnd_size_t size = op_instr[instr_get_opcode(instr)]->dst1_size;
    bool to_mask = opnd_is_reg(dst) && IS_MASK_REG(opnd_get_reg(dst));
    bool to_gpr = opnd_is_reg(dst) && !to_mask;
    if (opnd_is_reg(src)) {
        if (IS_MASK_REG(opnd_get_reg(src)))
            src = mask_slot(src, size);
        else
            src = opnd_create_reg(reg_resize_to_opsz(opnd_get_reg(src), size));
    }
    if (to_mask)
        dst = mask_slot(dst, OPSZ_8);

    instrlist_t seq;
    instrlist_init(&seq);
    if (opnd_is_reg(src) && size == OPSZ_8) {
        instrlist_append(&seq, INSTR_CREATE_mov_st(dc, dst, src));
    } else {
        /* Read before writing even for kmovb k1,k1. A dword GPR write
         * zero extends without disturbing the application's flags. */
        reg_id_t tmp = DR_REG_RAX;
        while (opnd_uses_reg(dst, tmp))
            ++tmp;
        if (!to_gpr)
            instrlist_append(&seq, SAVE_TO_TLS(dc, tmp, TLS_REG1_SLOT));
        opnd_t out = to_gpr ? dst : opnd_create_reg(size == OPSZ_8 ? tmp : GPR64_TO_GPR32(tmp));
        if (size == OPSZ_1 || size == OPSZ_2)
            instrlist_append(&seq, INSTR_CREATE_movzx(dc, out, src));
        else
            instrlist_append(&seq, INSTR_CREATE_mov_ld(dc, out, src));
        if (!to_gpr) {
            opnd_t value = opnd_create_reg(to_mask ? tmp : reg_resize_to_opsz(tmp, size));
            instrlist_append(&seq, INSTR_CREATE_mov_st(dc, dst, value));
            instrlist_append(&seq, RESTORE_FROM_TLS(dc, tmp, TLS_REG1_SLOT));
        }
    }
    instrlist_remove(ilist, instr);
    instr_destroy(dc, instr);
    return seq.first;
}

static void
mask_truncate(dcontext_t *dc, instrlist_t *seq, opnd_t x, uint bytes)
{
    opnd_t shift = OPND_CREATE_INT8(16 - bytes);
    instrlist_append(seq, INSTR_CREATE_vpslldq(dc, x, shift, x));
    instrlist_append(seq, INSTR_CREATE_vpsrldq(dc, x, shift, x));
}

instr_t *
rw_func_kmask(dcontext_t *dc, instrlist_t *ilist, instr_t *instr, app_pc instr_start)
{
    int op = instr_get_opcode(instr);
    uint bytes = opnd_size_in_bytes(op_instr[op]->dst1_size);
    opnd_t dst = instr_get_dst(instr, 0);
    opnd_t src = instr_get_src(instr, 0);
    bool test = (op >= OP_kortestw && op <= OP_kortestd) || (op >= OP_ktestw && op <= OP_ktestd);
    bool shift = op >= OP_kshiftlw && op <= OP_kshiftrd;
    instrlist_t seq;
    instrlist_init(&seq);
    opnd_t regs[2];
    mask_spill_vectors(dc, &seq, instr, regs, 2, true);
    opnd_t a = regs[0], b = regs[1];

    /* DR represents the first operand of KTEST/KORTEST as a destination.
     * VPTEST computes both ZF and CF and clears OF/SF/AF/PF. */
    instrlist_append(&seq, INSTR_CREATE_vmovq(dc, a, mask_slot(test ? dst : src, OPSZ_8)));
    if (test) {
        instrlist_append(&seq, INSTR_CREATE_vmovq(dc, b, mask_slot(src, OPSZ_8)));
        if (op <= OP_kortestd) {
            instrlist_append(&seq, INSTR_CREATE_vpor(dc, a, a, b));
            instrlist_append(&seq, INSTR_CREATE_vpcmpeqd(dc, b, b, b));
            instrlist_append(&seq, INSTR_CREATE_vpsrldq(dc, b, OPND_CREATE_INT8(16 - bytes), b));
        } else if (bytes < 8)
            mask_truncate(dc, &seq, b, bytes);
        instrlist_append(&seq, INSTR_CREATE_vptest(dc, a, b));
    } else {
        /* Stay in SIMD for all operations that must leave EFLAGS alone. */
        if (shift) {
            opnd_t amount = instr_get_src(instr, 1);
            if (op <= OP_kshiftld)
                instrlist_append(&seq, INSTR_CREATE_vpsllq(dc, a, amount, a));
            else {
                if (bytes < 8)
                    mask_truncate(dc, &seq, a, bytes);
                instrlist_append(&seq, INSTR_CREATE_vpsrlq(dc, a, amount, a));
            }
        } else if (op >= OP_knotw && op <= OP_knotd) {
            instrlist_append(&seq, INSTR_CREATE_vpcmpeqd(dc, b, b, b));
            instrlist_append(&seq, INSTR_CREATE_vpxor(dc, a, a, b));
        } else {
            instrlist_append(&seq, INSTR_CREATE_vmovq(dc, b, mask_slot(instr_get_src(instr, 1), OPSZ_8)));
            if (op <= OP_kandd)
                instrlist_append(&seq, INSTR_CREATE_vpand(dc, a, a, b));
            else if (op <= OP_kandnd)
                instrlist_append(&seq, INSTR_CREATE_vpandn(dc, a, a, b));
            else if (op == OP_kunpckbw)
                instrlist_append(&seq, INSTR_CREATE_vpunpcklbw(dc, a, b, a));
            else if (op == OP_kunpckwd)
                instrlist_append(&seq, INSTR_CREATE_vpunpcklwd(dc, a, b, a));
            else if (op == OP_kunpckdq)
                instrlist_append(&seq, INSTR_CREATE_vpunpckldq(dc, a, b, a));
            else if (op <= OP_kord)
                instrlist_append(&seq, INSTR_CREATE_vpor(dc, a, a, b));
            else if (op <= OP_kxord) {
                instrlist_append(&seq, INSTR_CREATE_vpxor(dc, a, a, b));
                if (op <= OP_kxnord) {
                    instrlist_append(&seq, INSTR_CREATE_vpcmpeqd(dc, b, b, b));
                    instrlist_append(&seq, INSTR_CREATE_vpxor(dc, a, a, b));
                }
            } else
                instrlist_append(&seq, INSTR_CREATE_vpaddq(dc, a, a, b));
        }
        if (bytes < 8 && !(op >= OP_kshiftrw && op <= OP_kshiftrd))
            mask_truncate(dc, &seq, a, bytes);
        instrlist_append(&seq, INSTR_CREATE_vmovq(dc, mask_slot(dst, OPSZ_8), a));
    }
    mask_restore_vectors(dc, &seq, regs, 2);
    instrlist_remove(ilist, instr);
    instr_destroy(dc, instr);
    return seq.first;
}
