#include <stdint.h>

void ref_init(void);
uint32_t ref_rcp_s(uint32_t u, int ftz, int daz);
uint32_t ref_rsqrt_s(uint32_t u, int daz);
uint64_t ref_rcp_d(uint64_t u, int ftz, int daz);
uint64_t ref_rsqrt_d(uint64_t u, int daz);
