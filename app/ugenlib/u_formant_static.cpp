
#include "tzpl_plugin_abi.h"
#include "tzpl_matrix_transform.hpp"
#include "tzpl_random.hpp"
#include "tzpl_delay_interp.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <array>
#include "tzpl_dsp/vec_types.hpp"

// ---- variant 0: u_formant(1)
namespace tzplv_u_formant_0 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_formant_v0_funs;

typedef struct u_formant_v0 {
	tzpl_SynthFuns funs;
	struct tzpl_Engine* engine;
	struct tzpl_Node* node;
	int32_t num_ins;
	int32_t num_outs;
	int32_t maxBlock;
	tzpl_InPort* ins;
	tzpl_OutPort* outs;
	double fs, sd; // sample rate, sample dur

	// constants
	f32 c13[4];
	f32 c14[4];
	f32 c15[4];
	f32 c16[4];
	f32 c17[4];
	f32 c33[4];
	f32 c34[4];
	f32 c35[4];
	f32 c36[4];
	f32 c37[4];
	f32 c23[4];
	f32 c24[4];
	f32 c25[4];
	f32 c26[4];
	f32 c27[4];

	// instance variables
	f32 v47;

	// block buffers (maxBlock rows)
	f32* bk6;
	f32* bk7;
	f32* bk12;
	f32* bk11;
	f32* bk18;
	f32* bk48;
	f32* bk49;
	f32* bk38;
	f32* bk56;
	f32* bk65;
	f32* bk71;
	f32* bk66;
	f32* bk70;
	f32* bk72;
	f32* bk28;
	f32* bk32;
	f32* bt88;

	// delays
	f32 d0[4];
	f32 d1[4];

	u64 d0_mask;
	u64 d1_mask;
	// parameter groups: cached source versions
	u32 pgv1[1];
	u32 pgv2[1];
	u8 pg_first;

} u_formant_v0;

u_formant_v0* u_formant_v0_alloc(int32_t maxBlock) {
	u_formant_v0* p = (u_formant_v0*)calloc(1, sizeof(u_formant_v0));
	p->funs = u_formant_v0_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bk6 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk7 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk12 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk11 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk18 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk48 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk49 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk38 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk56 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk65 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk71 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk66 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk70 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk72 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk28 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk32 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bt88 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	return p;
}

tzpl_SErr u_formant_v0_free(u_formant_v0* p) {
	tzpl_SErr u_formant_v0_uninit(u_formant_v0* p);
	u_formant_v0_uninit(p);
	free(p->bk6);
	free(p->bk7);
	free(p->bk12);
	free(p->bk11);
	free(p->bk18);
	free(p->bk48);
	free(p->bk49);
	free(p->bk38);
	free(p->bk56);
	free(p->bk65);
	free(p->bk71);
	free(p->bk66);
	free(p->bk70);
	free(p->bk72);
	free(p->bk28);
	free(p->bk32);
	free(p->bt88);
	free(p);
	return tzpl_errNone;
}

static inline void u_formant_v0_gather(u_formant_v0* p, i32 from, i32 count) {
}

static inline void u_formant_v0_scatter(u_formant_v0* p, i32 from, i32 count) {
}

tzpl_SErr u_formant_v0_init(u_formant_v0* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z0[1] = {}; f32* in0 = z0; (void)in0;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;
	static f32 z2[1] = {}; f32* in2 = z2; (void)in2;
	static f32 k13[4] = {650.0f, 1080.0f, 2650.0f, 2900.0f};
	memcpy(p->c13, k13, 4 * sizeof(f32));
	static f32 k14[4] = {400.0f, 1700.0f, 2600.0f, 3200.0f};
	memcpy(p->c14, k14, 4 * sizeof(f32));
	static f32 k15[4] = {290.0f, 1870.0f, 2800.0f, 3250.0f};
	memcpy(p->c15, k15, 4 * sizeof(f32));
	static f32 k16[4] = {400.0f, 800.0f, 2600.0f, 2800.0f};
	memcpy(p->c16, k16, 4 * sizeof(f32));
	static f32 k17[4] = {350.0f, 600.0f, 2700.0f, 2900.0f};
	memcpy(p->c17, k17, 4 * sizeof(f32));
	static f32 k33[4] = {0.123f, 0.083f, 0.045f, 0.045f};
	memcpy(p->c33, k33, 4 * sizeof(f32));
	static f32 k34[4] = {0.175f, 0.047f, 0.038f, 0.038f};
	memcpy(p->c34, k34, 4 * sizeof(f32));
	static f32 k35[4] = {0.138f, 0.048f, 0.036f, 0.037f};
	memcpy(p->c35, k35, 4 * sizeof(f32));
	static f32 k36[4] = {0.1f, 0.1f, 0.038f, 0.043f};
	memcpy(p->c36, k36, 4 * sizeof(f32));
	static f32 k37[4] = {0.114f, 0.1f, 0.037f, 0.041f};
	memcpy(p->c37, k37, 4 * sizeof(f32));
	static f32 k23[4] = {1.0f, 0.501f, 0.447f, 0.398f};
	memcpy(p->c23, k23, 4 * sizeof(f32));
	static f32 k24[4] = {1.0f, 0.2f, 0.251f, 0.2f};
	memcpy(p->c24, k24, 4 * sizeof(f32));
	static f32 k25[4] = {1.0f, 0.178f, 0.126f, 0.1f};
	memcpy(p->c25, k25, 4 * sizeof(f32));
	static f32 k26[4] = {1.0f, 0.316f, 0.251f, 0.251f};
	memcpy(p->c26, k26, 4 * sizeof(f32));
	static f32 k27[4] = {1.0f, 0.1f, 0.141f, 0.2f};
	memcpy(p->c27, k27, 4 * sizeof(f32));

	// LOOP  0 [] Init 1
	p->v47 = (6.2831855f * (f32)(p->sd)); // 1 Rate

	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_formant_v0_uninit(u_formant_v0* p) {
	return tzpl_errNone;
}

tzpl_SErr u_formant_v0_reset(u_formant_v0* p) {
	u_formant_v0_uninit(p);
	u_formant_v0_init(p);
	return tzpl_errNone;
}

void u_formant_v0_process(u_formant_v0* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	// parameter groups: 0 cached, 1 compute once, 2 every sample
	u8 pgd1 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[1].isConst[c];
		u32 v = p->ins[1].version[c];
		u8 d = !k ? 2 : (v != p->pgv1[c] ? 1 : 0);
		if (d > pgd1) pgd1 = d;
		p->pgv1[c] = k ? v : 0xffffffffu;
	}
	u8 pgd2 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[2].isConst[c];
		u32 v = p->ins[2].version[c];
		u8 d = !k ? 2 : (v != p->pgv2[c] ? 1 : 0);
		if (d > pgd2) pgd2 = d;
		p->pgv2[c] = k ? v : 0xffffffffu;
	}
	u8 pg0 = std::max<u8>({p->pg_first, pgd1});
	u8 pg1 = std::max<u8>({p->pg_first, pgd2});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	if (pg0 == 2) {
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv6 = p->bk6;
	f32* __restrict r_bv7 = p->bk7;
	f32* __restrict r_bv12 = p->bk12;
	f32* __restrict r_bv11 = p->bk11;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv6 = r_bv6[(bi) * pgS0];
		f32& bv7 = r_bv7[(bi) * pgS0];
		f32& bv12 = r_bv12[(bi) * pgS0];
		f32& bv11 = r_bv11[(bi) * pgS0];

		// LOOP  1 [] Block 1
		bv6 = std::min(std::max(in1[0], 0.0f), 4.0f); // 3 Rate
		bv7 = std::floor(bv6); // 4 Rate
		bv12 = (bv6 - bv7); // 6 Rate
		bv11 = std::min((bv7 + 1.0f), 4.0f); // 7 Rate

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv6 = p->bk6;
	f32* __restrict r_bv7 = p->bk7;
	f32* __restrict r_bv12 = p->bk12;
	f32* __restrict r_bv11 = p->bk11;
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv6 = r_bv6[(bi) * pgS0];
		f32& bv7 = r_bv7[(bi) * pgS0];
		f32& bv12 = r_bv12[(bi) * pgS0];
		f32& bv11 = r_bv11[(bi) * pgS0];

		// LOOP  1 [] Block 1
		bv6 = std::min(std::max(in1[0], 0.0f), 4.0f); // 3 Rate
		bv7 = std::floor(bv6); // 4 Rate
		bv12 = (bv6 - bv7); // 6 Rate
		bv11 = std::min((bv7 + 1.0f), 4.0f); // 7 Rate

	}
	if (pg0 == 2) {
	f32* __restrict r_bv7 = p->bk7;
	f32* __restrict r_bv12 = p->bk12;
	f32* __restrict r_bv11 = p->bk11;
	f32* __restrict r_bv18 = p->bk18;
	f32* __restrict r_bv48 = p->bk48;
	f32* __restrict r_bv49 = p->bk49;
	f32* __restrict r_bv38 = p->bk38;
	f32* __restrict r_bv56 = p->bk56;
	f32* __restrict r_bv65 = p->bk65;
	f32* __restrict r_bv71 = p->bk71;
	f32* __restrict r_bv66 = p->bk66;
	f32* __restrict r_bv70 = p->bk70;
	f32* __restrict r_bv72 = p->bk72;
	f32* __restrict r_bv28 = p->bk28;
	f32* __restrict r_bv32 = p->bk32;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32& bv7 = r_bv7[(bi) * pgS0];
		f32& bv12 = r_bv12[(bi) * pgS0];
		f32& bv11 = r_bv11[(bi) * pgS0];
		f32* bv18 = r_bv18 + (bi) * pgS0 * 4;
		f32* bv48 = r_bv48 + (bi) * pgS0 * 4;
		f32* bv49 = r_bv49 + (bi) * pgS0 * 4;
		f32* bv38 = r_bv38 + (bi) * pgS0 * 4;
		f32* bv56 = r_bv56 + (bi) * pgS0 * 4;
		f32* bv65 = r_bv65 + (bi) * pgS0 * 4;
		f32* bv71 = r_bv71 + (bi) * pgS0 * 4;
		f32* bv66 = r_bv66 + (bi) * pgS0 * 4;
		f32* bv70 = r_bv70 + (bi) * pgS0 * 4;
		f32* bv72 = r_bv72 + (bi) * pgS0 * 4;
		f32* bv28 = r_bv28 + (bi) * pgS0 * 4;
		f32* bv32 = r_bv32 + (bi) * pgS0 * 4;

		// LOOP  2 [0 1] Block 4
		// SIMD 4x
		*(f32x4*)(&bv18[0]) = vseln((f32x4)(bv7), std::array<f32x4, 5>{*(f32x4*)(&p->c13[0]), *(f32x4*)(&p->c14[0]), *(f32x4*)(&p->c15[0]), *(f32x4*)(&p->c16[0]), *(f32x4*)(&p->c17[0])}); // 5 Rate
		*(f32x4*)(&bv48[0]) = ((f32x4)(p->v47) * (*(f32x4*)(&bv18[0]) + ((f32x4)(bv12) * (vseln((f32x4)(bv11), std::array<f32x4, 5>{*(f32x4*)(&p->c13[0]), *(f32x4*)(&p->c14[0]), *(f32x4*)(&p->c15[0]), *(f32x4*)(&p->c16[0]), *(f32x4*)(&p->c17[0])}) - *(f32x4*)(&bv18[0]))))); // 8 Rate
		*(f32x4*)(&bv49[0]) = sin(*(f32x4*)(&bv48[0])); // 9 Rate
		*(f32x4*)(&bv38[0]) = vseln((f32x4)(bv7), std::array<f32x4, 5>{*(f32x4*)(&p->c33[0]), *(f32x4*)(&p->c34[0]), *(f32x4*)(&p->c35[0]), *(f32x4*)(&p->c36[0]), *(f32x4*)(&p->c37[0])}); // 10 Rate
		*(f32x4*)(&bv56[0]) = (*(f32x4*)(&bv49[0]) * sinh(((((f32x4)(0.3465736f) * (*(f32x4*)(&bv38[0]) + ((f32x4)(bv12) * (vseln((f32x4)(bv11), std::array<f32x4, 5>{*(f32x4*)(&p->c33[0]), *(f32x4*)(&p->c34[0]), *(f32x4*)(&p->c35[0]), *(f32x4*)(&p->c36[0]), *(f32x4*)(&p->c37[0])}) - *(f32x4*)(&bv38[0]))))) * *(f32x4*)(&bv48[0])) / *(f32x4*)(&bv49[0])))); // 11 Rate
		*(f32x4*)(&bv65[0]) = ((f32x4)(1.0f) / ((f32x4)(1.0f) + *(f32x4*)(&bv56[0]))); // 12 Rate
		*(f32x4*)(&bv71[0]) = (((f32x4)(-2.0f) * cos(*(f32x4*)(&bv48[0]))) * *(f32x4*)(&bv65[0])); // 13 Rate
		*(f32x4*)(&bv66[0]) = (*(f32x4*)(&bv56[0]) * *(f32x4*)(&bv65[0])); // 14 Rate
		*(f32x4*)(&bv70[0]) = (-*(f32x4*)(&bv56[0]) * *(f32x4*)(&bv65[0])); // 18 Rate
		*(f32x4*)(&bv72[0]) = (((f32x4)(1.0f) - *(f32x4*)(&bv56[0])) * *(f32x4*)(&bv65[0])); // 19 Rate
		*(f32x4*)(&bv28[0]) = vseln((f32x4)(bv7), std::array<f32x4, 5>{*(f32x4*)(&p->c23[0]), *(f32x4*)(&p->c24[0]), *(f32x4*)(&p->c25[0]), *(f32x4*)(&p->c26[0]), *(f32x4*)(&p->c27[0])}); // 22 Rate
		*(f32x4*)(&bv32[0]) = (*(f32x4*)(&bv28[0]) + ((f32x4)(bv12) * (vseln((f32x4)(bv11), std::array<f32x4, 5>{*(f32x4*)(&p->c23[0]), *(f32x4*)(&p->c24[0]), *(f32x4*)(&p->c25[0]), *(f32x4*)(&p->c26[0]), *(f32x4*)(&p->c27[0])}) - *(f32x4*)(&bv28[0])))); // 23 Rate

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_bv7 = p->bk7;
	f32* __restrict r_bv12 = p->bk12;
	f32* __restrict r_bv11 = p->bk11;
	f32* __restrict r_bv18 = p->bk18;
	f32* __restrict r_bv48 = p->bk48;
	f32* __restrict r_bv49 = p->bk49;
	f32* __restrict r_bv38 = p->bk38;
	f32* __restrict r_bv56 = p->bk56;
	f32* __restrict r_bv65 = p->bk65;
	f32* __restrict r_bv71 = p->bk71;
	f32* __restrict r_bv66 = p->bk66;
	f32* __restrict r_bv70 = p->bk70;
	f32* __restrict r_bv72 = p->bk72;
	f32* __restrict r_bv28 = p->bk28;
	f32* __restrict r_bv32 = p->bk32;
		f32& bv7 = r_bv7[(bi) * pgS0];
		f32& bv12 = r_bv12[(bi) * pgS0];
		f32& bv11 = r_bv11[(bi) * pgS0];
		f32* bv18 = r_bv18 + (bi) * pgS0 * 4;
		f32* bv48 = r_bv48 + (bi) * pgS0 * 4;
		f32* bv49 = r_bv49 + (bi) * pgS0 * 4;
		f32* bv38 = r_bv38 + (bi) * pgS0 * 4;
		f32* bv56 = r_bv56 + (bi) * pgS0 * 4;
		f32* bv65 = r_bv65 + (bi) * pgS0 * 4;
		f32* bv71 = r_bv71 + (bi) * pgS0 * 4;
		f32* bv66 = r_bv66 + (bi) * pgS0 * 4;
		f32* bv70 = r_bv70 + (bi) * pgS0 * 4;
		f32* bv72 = r_bv72 + (bi) * pgS0 * 4;
		f32* bv28 = r_bv28 + (bi) * pgS0 * 4;
		f32* bv32 = r_bv32 + (bi) * pgS0 * 4;

		// LOOP  2 [0 1] Block 4
		// SIMD 4x
		*(f32x4*)(&bv18[0]) = vseln((f32x4)(bv7), std::array<f32x4, 5>{*(f32x4*)(&p->c13[0]), *(f32x4*)(&p->c14[0]), *(f32x4*)(&p->c15[0]), *(f32x4*)(&p->c16[0]), *(f32x4*)(&p->c17[0])}); // 5 Rate
		*(f32x4*)(&bv48[0]) = ((f32x4)(p->v47) * (*(f32x4*)(&bv18[0]) + ((f32x4)(bv12) * (vseln((f32x4)(bv11), std::array<f32x4, 5>{*(f32x4*)(&p->c13[0]), *(f32x4*)(&p->c14[0]), *(f32x4*)(&p->c15[0]), *(f32x4*)(&p->c16[0]), *(f32x4*)(&p->c17[0])}) - *(f32x4*)(&bv18[0]))))); // 8 Rate
		*(f32x4*)(&bv49[0]) = sin(*(f32x4*)(&bv48[0])); // 9 Rate
		*(f32x4*)(&bv38[0]) = vseln((f32x4)(bv7), std::array<f32x4, 5>{*(f32x4*)(&p->c33[0]), *(f32x4*)(&p->c34[0]), *(f32x4*)(&p->c35[0]), *(f32x4*)(&p->c36[0]), *(f32x4*)(&p->c37[0])}); // 10 Rate
		*(f32x4*)(&bv56[0]) = (*(f32x4*)(&bv49[0]) * sinh(((((f32x4)(0.3465736f) * (*(f32x4*)(&bv38[0]) + ((f32x4)(bv12) * (vseln((f32x4)(bv11), std::array<f32x4, 5>{*(f32x4*)(&p->c33[0]), *(f32x4*)(&p->c34[0]), *(f32x4*)(&p->c35[0]), *(f32x4*)(&p->c36[0]), *(f32x4*)(&p->c37[0])}) - *(f32x4*)(&bv38[0]))))) * *(f32x4*)(&bv48[0])) / *(f32x4*)(&bv49[0])))); // 11 Rate
		*(f32x4*)(&bv65[0]) = ((f32x4)(1.0f) / ((f32x4)(1.0f) + *(f32x4*)(&bv56[0]))); // 12 Rate
		*(f32x4*)(&bv71[0]) = (((f32x4)(-2.0f) * cos(*(f32x4*)(&bv48[0]))) * *(f32x4*)(&bv65[0])); // 13 Rate
		*(f32x4*)(&bv66[0]) = (*(f32x4*)(&bv56[0]) * *(f32x4*)(&bv65[0])); // 14 Rate
		*(f32x4*)(&bv70[0]) = (-*(f32x4*)(&bv56[0]) * *(f32x4*)(&bv65[0])); // 18 Rate
		*(f32x4*)(&bv72[0]) = (((f32x4)(1.0f) - *(f32x4*)(&bv56[0])) * *(f32x4*)(&bv65[0])); // 19 Rate
		*(f32x4*)(&bv28[0]) = vseln((f32x4)(bv7), std::array<f32x4, 5>{*(f32x4*)(&p->c23[0]), *(f32x4*)(&p->c24[0]), *(f32x4*)(&p->c25[0]), *(f32x4*)(&p->c26[0]), *(f32x4*)(&p->c27[0])}); // 22 Rate
		*(f32x4*)(&bv32[0]) = (*(f32x4*)(&bv28[0]) + ((f32x4)(bv12) * (vseln((f32x4)(bv11), std::array<f32x4, 5>{*(f32x4*)(&p->c23[0]), *(f32x4*)(&p->c24[0]), *(f32x4*)(&p->c25[0]), *(f32x4*)(&p->c26[0]), *(f32x4*)(&p->c27[0])}) - *(f32x4*)(&bv28[0])))); // 23 Rate

	}
	{
	for (i32 bi = off; bi < off + n; ++bi) {

		// LOOP  3 [] Audio 1
	}
	}
	{
	alignas(32) f32 l_d0[4]; std::memcpy(l_d0, p->d0, sizeof l_d0);
	alignas(32) f32 l_d1[4]; std::memcpy(l_d1, p->d1, sizeof l_d1);
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_bv71 = p->bk71;
	f32* __restrict r_bv66 = p->bk66;
	f32* __restrict r_bv70 = p->bk70;
	f32* __restrict r_bv72 = p->bk72;
	f32* __restrict r_bv32 = p->bk32;
	f32* __restrict r_v88 = p->bt88;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32* bv71 = r_bv71 + (bi) * pgS0 * 4;
		f32* bv66 = r_bv66 + (bi) * pgS0 * 4;
		f32* bv70 = r_bv70 + (bi) * pgS0 * 4;
		f32* bv72 = r_bv72 + (bi) * pgS0 * 4;
		f32* bv32 = r_bv32 + (bi) * pgS0 * 4;
		f32* v88 = r_v88 + (bi) * 4;

		// LOOP  4 [2 3] Audio 4
		// SIMD 4x
		f32x4 v75 = ((*(f32x4*)(&bv66[0]) * (f32x4)(in0[0])) + *(f32x4*)(&l_d0[0])); // 16 FanOut
		*(f32x4*)(&l_d0[0]) = (-(*(f32x4*)(&bv71[0]) * v75) + *(f32x4*)(&l_d1[0])); // 17 DelayWrite
		*(f32x4*)(&l_d1[0]) = ((*(f32x4*)(&bv70[0]) * (f32x4)(in0[0])) - (*(f32x4*)(&bv72[0]) * v75)); // 20 DelayWrite
		*(f32x4*)(&v88[0]) = (v75 * *(f32x4*)(&bv32[0])); // 24 Temp

	}
	std::memcpy(p->d0, l_d0, sizeof l_d0);
	std::memcpy(p->d1, l_d1, sizeof l_d1);
	}
	{
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_out0 = (f32*)p->outs[0].chans[0];
	f32* __restrict r_v88 = p->bt88;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32* in2 = r_in2 + (bi) * 1;
		f32* out0 = r_out0 + (bi) * 1;
		f32* v88 = r_v88 + (bi) * 4;

		// LOOP  6 [3 4 5] Audio 1
		f32 v89 = reduce_rows<4, 1>(0, v88, [](f32 z, f32 x){ return (z + x); }); // 25 SeparateLoop
		out0[0] = (in0[0] + (in2[0] * ((v89 * 2.0f) - in0[0]))); // 26 Sink outlet

	}
	}
	u_formant_v0_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_formant_v0_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_formant_v0_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_formant_v0_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_formant_v0_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_formant_v0_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_formant_v0_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_formant_v0_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_formant_v0";
	def.funs = u_formant_v0_funs;
	def.num_ins = 3;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"vowel", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"m", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 1.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_formant_0

// ---- variant 1: u_formant(2)
namespace tzplv_u_formant_1 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_formant_v1_funs;

typedef struct u_formant_v1 {
	tzpl_SynthFuns funs;
	struct tzpl_Engine* engine;
	struct tzpl_Node* node;
	int32_t num_ins;
	int32_t num_outs;
	int32_t maxBlock;
	tzpl_InPort* ins;
	tzpl_OutPort* outs;
	double fs, sd; // sample rate, sample dur

	// constants
	f32 c13[4];
	f32 c14[4];
	f32 c15[4];
	f32 c16[4];
	f32 c17[4];
	f32 c33[4];
	f32 c34[4];
	f32 c35[4];
	f32 c36[4];
	f32 c37[4];
	f32 c23[4];
	f32 c24[4];
	f32 c25[4];
	f32 c26[4];
	f32 c27[4];

	// ports: block buffers (maxBlock rows, interleaved)
	f32* bin1;

	// instance variables
	f32 v47;

	// block buffers (maxBlock rows)
	f32* bk6;
	f32* bk7;
	f32* bk12;
	f32* bk11;
	f32* bk18;
	f32* bk48;
	f32* bk49;
	f32* bk38;
	f32* bk56;
	f32* bk65;
	f32* bk71;
	f32* bk66;
	f32* bk70;
	f32* bk72;
	f32* bk28;
	f32* bk32;
	f32* bt88;

	// delays
	f32 d0[4];
	f32 d1[4];

	u64 d0_mask;
	u64 d1_mask;
	// parameter groups: cached source versions
	u32 pgv1[2];
	u32 pgv2[2];
	u8 pg_first;

} u_formant_v1;

u_formant_v1* u_formant_v1_alloc(int32_t maxBlock) {
	u_formant_v1* p = (u_formant_v1*)calloc(1, sizeof(u_formant_v1));
	p->funs = u_formant_v1_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bin1 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk6 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk7 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk12 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk11 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk18 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk48 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk49 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk38 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk56 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk65 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk71 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk66 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk70 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk72 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk28 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk32 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bt88 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	return p;
}

tzpl_SErr u_formant_v1_free(u_formant_v1* p) {
	tzpl_SErr u_formant_v1_uninit(u_formant_v1* p);
	u_formant_v1_uninit(p);
	free(p->bin1);
	free(p->bk6);
	free(p->bk7);
	free(p->bk12);
	free(p->bk11);
	free(p->bk18);
	free(p->bk48);
	free(p->bk49);
	free(p->bk38);
	free(p->bk56);
	free(p->bk65);
	free(p->bk71);
	free(p->bk66);
	free(p->bk70);
	free(p->bk72);
	free(p->bk28);
	free(p->bk32);
	free(p->bt88);
	free(p);
	return tzpl_errNone;
}

static inline void u_formant_v1_gather(u_formant_v1* p, i32 from, i32 count) {
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[1].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin1[i * 4 + c] = src[i];
	}
}

static inline void u_formant_v1_scatter(u_formant_v1* p, i32 from, i32 count) {
}

tzpl_SErr u_formant_v1_init(u_formant_v1* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in1 = p->bin1; (void)in1;
	static f32 k13[4] = {650.0f, 1080.0f, 2650.0f, 2900.0f};
	memcpy(p->c13, k13, 4 * sizeof(f32));
	static f32 k14[4] = {400.0f, 1700.0f, 2600.0f, 3200.0f};
	memcpy(p->c14, k14, 4 * sizeof(f32));
	static f32 k15[4] = {290.0f, 1870.0f, 2800.0f, 3250.0f};
	memcpy(p->c15, k15, 4 * sizeof(f32));
	static f32 k16[4] = {400.0f, 800.0f, 2600.0f, 2800.0f};
	memcpy(p->c16, k16, 4 * sizeof(f32));
	static f32 k17[4] = {350.0f, 600.0f, 2700.0f, 2900.0f};
	memcpy(p->c17, k17, 4 * sizeof(f32));
	static f32 k33[4] = {0.123f, 0.083f, 0.045f, 0.045f};
	memcpy(p->c33, k33, 4 * sizeof(f32));
	static f32 k34[4] = {0.175f, 0.047f, 0.038f, 0.038f};
	memcpy(p->c34, k34, 4 * sizeof(f32));
	static f32 k35[4] = {0.138f, 0.048f, 0.036f, 0.037f};
	memcpy(p->c35, k35, 4 * sizeof(f32));
	static f32 k36[4] = {0.1f, 0.1f, 0.038f, 0.043f};
	memcpy(p->c36, k36, 4 * sizeof(f32));
	static f32 k37[4] = {0.114f, 0.1f, 0.037f, 0.041f};
	memcpy(p->c37, k37, 4 * sizeof(f32));
	static f32 k23[4] = {1.0f, 0.501f, 0.447f, 0.398f};
	memcpy(p->c23, k23, 4 * sizeof(f32));
	static f32 k24[4] = {1.0f, 0.2f, 0.251f, 0.2f};
	memcpy(p->c24, k24, 4 * sizeof(f32));
	static f32 k25[4] = {1.0f, 0.178f, 0.126f, 0.1f};
	memcpy(p->c25, k25, 4 * sizeof(f32));
	static f32 k26[4] = {1.0f, 0.316f, 0.251f, 0.251f};
	memcpy(p->c26, k26, 4 * sizeof(f32));
	static f32 k27[4] = {1.0f, 0.1f, 0.141f, 0.2f};
	memcpy(p->c27, k27, 4 * sizeof(f32));

	// LOOP  0 [] Init 1
	p->v47 = (6.2831855f * (f32)(p->sd)); // 1 Rate

	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_formant_v1_uninit(u_formant_v1* p) {
	return tzpl_errNone;
}

tzpl_SErr u_formant_v1_reset(u_formant_v1* p) {
	u_formant_v1_uninit(p);
	u_formant_v1_init(p);
	return tzpl_errNone;
}

void u_formant_v1_process(u_formant_v1* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	// parameter groups: 0 cached, 1 compute once, 2 every sample
	u8 pgd1 = 0;
	for (int c = 0; c < 2; ++c) {
		bool k = p->ins[1].isConst[c];
		u32 v = p->ins[1].version[c];
		u8 d = !k ? 2 : (v != p->pgv1[c] ? 1 : 0);
		if (d > pgd1) pgd1 = d;
		p->pgv1[c] = k ? v : 0xffffffffu;
	}
	u8 pgd2 = 0;
	for (int c = 0; c < 2; ++c) {
		bool k = p->ins[2].isConst[c];
		u32 v = p->ins[2].version[c];
		u8 d = !k ? 2 : (v != p->pgv2[c] ? 1 : 0);
		if (d > pgd2) pgd2 = d;
		p->pgv2[c] = k ? v : 0xffffffffu;
	}
	u8 pg0 = std::max<u8>({p->pg_first, pgd1});
	u8 pg1 = std::max<u8>({p->pg_first, pgd2});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	if (p->pg_first || pgd1) for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[1].chans[c];
		for (i32 i = off; i < off + n; ++i) p->bin1[i * 4 + c] = src[i];
	}
	if (pg0 == 2) {
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv6 = p->bk6;
	f32* __restrict r_bv7 = p->bk7;
	f32* __restrict r_bv12 = p->bk12;
	f32* __restrict r_bv11 = p->bk11;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 4;
		f32* bv6 = r_bv6 + (bi) * pgS0 * 4;
		f32* bv7 = r_bv7 + (bi) * pgS0 * 4;
		f32* bv12 = r_bv12 + (bi) * pgS0 * 4;
		f32* bv11 = r_bv11 + (bi) * pgS0 * 4;

		// LOOP  1 [] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv6[i] = std::min(std::max(in1[i], 0.0f), 4.0f); // 3 Rate
			bv7[i] = std::floor(bv6[i]); // 4 Rate
			bv12[i] = (bv6[i] - bv7[i]); // 6 Rate
			bv11[i] = std::min((bv7[i] + 1.0f), 4.0f); // 7 Rate
		}

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv6 = p->bk6;
	f32* __restrict r_bv7 = p->bk7;
	f32* __restrict r_bv12 = p->bk12;
	f32* __restrict r_bv11 = p->bk11;
		f32* in1 = r_in1 + (bi) * 4;
		f32* bv6 = r_bv6 + (bi) * pgS0 * 4;
		f32* bv7 = r_bv7 + (bi) * pgS0 * 4;
		f32* bv12 = r_bv12 + (bi) * pgS0 * 4;
		f32* bv11 = r_bv11 + (bi) * pgS0 * 4;

		// LOOP  1 [] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv6[i] = std::min(std::max(in1[i], 0.0f), 4.0f); // 3 Rate
			bv7[i] = std::floor(bv6[i]); // 4 Rate
			bv12[i] = (bv6[i] - bv7[i]); // 6 Rate
			bv11[i] = std::min((bv7[i] + 1.0f), 4.0f); // 7 Rate
		}

	}
	if (pg0 == 2) {
	f32* __restrict r_bv7 = p->bk7;
	f32* __restrict r_bv12 = p->bk12;
	f32* __restrict r_bv11 = p->bk11;
	f32* __restrict r_bv18 = p->bk18;
	f32* __restrict r_bv48 = p->bk48;
	f32* __restrict r_bv49 = p->bk49;
	f32* __restrict r_bv38 = p->bk38;
	f32* __restrict r_bv56 = p->bk56;
	f32* __restrict r_bv65 = p->bk65;
	f32* __restrict r_bv71 = p->bk71;
	f32* __restrict r_bv66 = p->bk66;
	f32* __restrict r_bv70 = p->bk70;
	f32* __restrict r_bv72 = p->bk72;
	f32* __restrict r_bv28 = p->bk28;
	f32* __restrict r_bv32 = p->bk32;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* bv7 = r_bv7 + (bi) * pgS0 * 4;
		f32* bv12 = r_bv12 + (bi) * pgS0 * 4;
		f32* bv11 = r_bv11 + (bi) * pgS0 * 4;
		f32* bv18 = r_bv18 + (bi) * pgS0 * 4;
		f32* bv48 = r_bv48 + (bi) * pgS0 * 4;
		f32* bv49 = r_bv49 + (bi) * pgS0 * 4;
		f32* bv38 = r_bv38 + (bi) * pgS0 * 4;
		f32* bv56 = r_bv56 + (bi) * pgS0 * 4;
		f32* bv65 = r_bv65 + (bi) * pgS0 * 4;
		f32* bv71 = r_bv71 + (bi) * pgS0 * 4;
		f32* bv66 = r_bv66 + (bi) * pgS0 * 4;
		f32* bv70 = r_bv70 + (bi) * pgS0 * 4;
		f32* bv72 = r_bv72 + (bi) * pgS0 * 4;
		f32* bv28 = r_bv28 + (bi) * pgS0 * 4;
		f32* bv32 = r_bv32 + (bi) * pgS0 * 4;

		// LOOP  2 [0 1] Block 4
		// SIMD 4x
		*(f32x4*)(&bv18[0]) = vseln(f32x4{bv7[0], bv7[1], bv7[0], bv7[1]}, std::array<f32x4, 5>{*(f32x4*)(&p->c13[0]), *(f32x4*)(&p->c14[0]), *(f32x4*)(&p->c15[0]), *(f32x4*)(&p->c16[0]), *(f32x4*)(&p->c17[0])}); // 5 Rate
		*(f32x4*)(&bv48[0]) = ((f32x4)(p->v47) * (*(f32x4*)(&bv18[0]) + (f32x4{bv12[0], bv12[1], bv12[0], bv12[1]} * (vseln(f32x4{bv11[0], bv11[1], bv11[0], bv11[1]}, std::array<f32x4, 5>{*(f32x4*)(&p->c13[0]), *(f32x4*)(&p->c14[0]), *(f32x4*)(&p->c15[0]), *(f32x4*)(&p->c16[0]), *(f32x4*)(&p->c17[0])}) - *(f32x4*)(&bv18[0]))))); // 8 Rate
		*(f32x4*)(&bv49[0]) = sin(*(f32x4*)(&bv48[0])); // 9 Rate
		*(f32x4*)(&bv38[0]) = vseln(f32x4{bv7[0], bv7[1], bv7[0], bv7[1]}, std::array<f32x4, 5>{*(f32x4*)(&p->c33[0]), *(f32x4*)(&p->c34[0]), *(f32x4*)(&p->c35[0]), *(f32x4*)(&p->c36[0]), *(f32x4*)(&p->c37[0])}); // 10 Rate
		*(f32x4*)(&bv56[0]) = (*(f32x4*)(&bv49[0]) * sinh(((((f32x4)(0.3465736f) * (*(f32x4*)(&bv38[0]) + (f32x4{bv12[0], bv12[1], bv12[0], bv12[1]} * (vseln(f32x4{bv11[0], bv11[1], bv11[0], bv11[1]}, std::array<f32x4, 5>{*(f32x4*)(&p->c33[0]), *(f32x4*)(&p->c34[0]), *(f32x4*)(&p->c35[0]), *(f32x4*)(&p->c36[0]), *(f32x4*)(&p->c37[0])}) - *(f32x4*)(&bv38[0]))))) * *(f32x4*)(&bv48[0])) / *(f32x4*)(&bv49[0])))); // 11 Rate
		*(f32x4*)(&bv65[0]) = ((f32x4)(1.0f) / ((f32x4)(1.0f) + *(f32x4*)(&bv56[0]))); // 12 Rate
		*(f32x4*)(&bv71[0]) = (((f32x4)(-2.0f) * cos(*(f32x4*)(&bv48[0]))) * *(f32x4*)(&bv65[0])); // 13 Rate
		*(f32x4*)(&bv66[0]) = (*(f32x4*)(&bv56[0]) * *(f32x4*)(&bv65[0])); // 14 Rate
		*(f32x4*)(&bv70[0]) = (-*(f32x4*)(&bv56[0]) * *(f32x4*)(&bv65[0])); // 18 Rate
		*(f32x4*)(&bv72[0]) = (((f32x4)(1.0f) - *(f32x4*)(&bv56[0])) * *(f32x4*)(&bv65[0])); // 19 Rate
		*(f32x4*)(&bv28[0]) = vseln(f32x4{bv7[0], bv7[1], bv7[0], bv7[1]}, std::array<f32x4, 5>{*(f32x4*)(&p->c23[0]), *(f32x4*)(&p->c24[0]), *(f32x4*)(&p->c25[0]), *(f32x4*)(&p->c26[0]), *(f32x4*)(&p->c27[0])}); // 22 Rate
		*(f32x4*)(&bv32[0]) = (*(f32x4*)(&bv28[0]) + (f32x4{bv12[0], bv12[1], bv12[0], bv12[1]} * (vseln(f32x4{bv11[0], bv11[1], bv11[0], bv11[1]}, std::array<f32x4, 5>{*(f32x4*)(&p->c23[0]), *(f32x4*)(&p->c24[0]), *(f32x4*)(&p->c25[0]), *(f32x4*)(&p->c26[0]), *(f32x4*)(&p->c27[0])}) - *(f32x4*)(&bv28[0])))); // 23 Rate

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_bv7 = p->bk7;
	f32* __restrict r_bv12 = p->bk12;
	f32* __restrict r_bv11 = p->bk11;
	f32* __restrict r_bv18 = p->bk18;
	f32* __restrict r_bv48 = p->bk48;
	f32* __restrict r_bv49 = p->bk49;
	f32* __restrict r_bv38 = p->bk38;
	f32* __restrict r_bv56 = p->bk56;
	f32* __restrict r_bv65 = p->bk65;
	f32* __restrict r_bv71 = p->bk71;
	f32* __restrict r_bv66 = p->bk66;
	f32* __restrict r_bv70 = p->bk70;
	f32* __restrict r_bv72 = p->bk72;
	f32* __restrict r_bv28 = p->bk28;
	f32* __restrict r_bv32 = p->bk32;
		f32* bv7 = r_bv7 + (bi) * pgS0 * 4;
		f32* bv12 = r_bv12 + (bi) * pgS0 * 4;
		f32* bv11 = r_bv11 + (bi) * pgS0 * 4;
		f32* bv18 = r_bv18 + (bi) * pgS0 * 4;
		f32* bv48 = r_bv48 + (bi) * pgS0 * 4;
		f32* bv49 = r_bv49 + (bi) * pgS0 * 4;
		f32* bv38 = r_bv38 + (bi) * pgS0 * 4;
		f32* bv56 = r_bv56 + (bi) * pgS0 * 4;
		f32* bv65 = r_bv65 + (bi) * pgS0 * 4;
		f32* bv71 = r_bv71 + (bi) * pgS0 * 4;
		f32* bv66 = r_bv66 + (bi) * pgS0 * 4;
		f32* bv70 = r_bv70 + (bi) * pgS0 * 4;
		f32* bv72 = r_bv72 + (bi) * pgS0 * 4;
		f32* bv28 = r_bv28 + (bi) * pgS0 * 4;
		f32* bv32 = r_bv32 + (bi) * pgS0 * 4;

		// LOOP  2 [0 1] Block 4
		// SIMD 4x
		*(f32x4*)(&bv18[0]) = vseln(f32x4{bv7[0], bv7[1], bv7[0], bv7[1]}, std::array<f32x4, 5>{*(f32x4*)(&p->c13[0]), *(f32x4*)(&p->c14[0]), *(f32x4*)(&p->c15[0]), *(f32x4*)(&p->c16[0]), *(f32x4*)(&p->c17[0])}); // 5 Rate
		*(f32x4*)(&bv48[0]) = ((f32x4)(p->v47) * (*(f32x4*)(&bv18[0]) + (f32x4{bv12[0], bv12[1], bv12[0], bv12[1]} * (vseln(f32x4{bv11[0], bv11[1], bv11[0], bv11[1]}, std::array<f32x4, 5>{*(f32x4*)(&p->c13[0]), *(f32x4*)(&p->c14[0]), *(f32x4*)(&p->c15[0]), *(f32x4*)(&p->c16[0]), *(f32x4*)(&p->c17[0])}) - *(f32x4*)(&bv18[0]))))); // 8 Rate
		*(f32x4*)(&bv49[0]) = sin(*(f32x4*)(&bv48[0])); // 9 Rate
		*(f32x4*)(&bv38[0]) = vseln(f32x4{bv7[0], bv7[1], bv7[0], bv7[1]}, std::array<f32x4, 5>{*(f32x4*)(&p->c33[0]), *(f32x4*)(&p->c34[0]), *(f32x4*)(&p->c35[0]), *(f32x4*)(&p->c36[0]), *(f32x4*)(&p->c37[0])}); // 10 Rate
		*(f32x4*)(&bv56[0]) = (*(f32x4*)(&bv49[0]) * sinh(((((f32x4)(0.3465736f) * (*(f32x4*)(&bv38[0]) + (f32x4{bv12[0], bv12[1], bv12[0], bv12[1]} * (vseln(f32x4{bv11[0], bv11[1], bv11[0], bv11[1]}, std::array<f32x4, 5>{*(f32x4*)(&p->c33[0]), *(f32x4*)(&p->c34[0]), *(f32x4*)(&p->c35[0]), *(f32x4*)(&p->c36[0]), *(f32x4*)(&p->c37[0])}) - *(f32x4*)(&bv38[0]))))) * *(f32x4*)(&bv48[0])) / *(f32x4*)(&bv49[0])))); // 11 Rate
		*(f32x4*)(&bv65[0]) = ((f32x4)(1.0f) / ((f32x4)(1.0f) + *(f32x4*)(&bv56[0]))); // 12 Rate
		*(f32x4*)(&bv71[0]) = (((f32x4)(-2.0f) * cos(*(f32x4*)(&bv48[0]))) * *(f32x4*)(&bv65[0])); // 13 Rate
		*(f32x4*)(&bv66[0]) = (*(f32x4*)(&bv56[0]) * *(f32x4*)(&bv65[0])); // 14 Rate
		*(f32x4*)(&bv70[0]) = (-*(f32x4*)(&bv56[0]) * *(f32x4*)(&bv65[0])); // 18 Rate
		*(f32x4*)(&bv72[0]) = (((f32x4)(1.0f) - *(f32x4*)(&bv56[0])) * *(f32x4*)(&bv65[0])); // 19 Rate
		*(f32x4*)(&bv28[0]) = vseln(f32x4{bv7[0], bv7[1], bv7[0], bv7[1]}, std::array<f32x4, 5>{*(f32x4*)(&p->c23[0]), *(f32x4*)(&p->c24[0]), *(f32x4*)(&p->c25[0]), *(f32x4*)(&p->c26[0]), *(f32x4*)(&p->c27[0])}); // 22 Rate
		*(f32x4*)(&bv32[0]) = (*(f32x4*)(&bv28[0]) + (f32x4{bv12[0], bv12[1], bv12[0], bv12[1]} * (vseln(f32x4{bv11[0], bv11[1], bv11[0], bv11[1]}, std::array<f32x4, 5>{*(f32x4*)(&p->c23[0]), *(f32x4*)(&p->c24[0]), *(f32x4*)(&p->c25[0]), *(f32x4*)(&p->c26[0]), *(f32x4*)(&p->c27[0])}) - *(f32x4*)(&bv28[0])))); // 23 Rate

	}
	{
	for (i32 bi = off; bi < off + n; ++bi) {

		// LOOP  3 [] Audio 2
		for (usize i = 0; i < 2; ++i) {
		}

	}
	}
	{
	alignas(32) f32 l_d0[4]; std::memcpy(l_d0, p->d0, sizeof l_d0);
	alignas(32) f32 l_d1[4]; std::memcpy(l_d1, p->d1, sizeof l_d1);
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* __restrict r_bv71 = p->bk71;
	f32* __restrict r_bv66 = p->bk66;
	f32* __restrict r_bv70 = p->bk70;
	f32* __restrict r_bv72 = p->bk72;
	f32* __restrict r_bv32 = p->bk32;
	f32* __restrict r_v88 = p->bt88;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* bv71 = r_bv71 + (bi) * pgS0 * 4;
		f32* bv66 = r_bv66 + (bi) * pgS0 * 4;
		f32* bv70 = r_bv70 + (bi) * pgS0 * 4;
		f32* bv72 = r_bv72 + (bi) * pgS0 * 4;
		f32* bv32 = r_bv32 + (bi) * pgS0 * 4;
		f32* v88 = r_v88 + (bi) * 4;

		// LOOP  4 [2 3] Audio 4
		// SIMD 4x
		f32x4 v75 = ((*(f32x4*)(&bv66[0]) * f32x4{r_in0[0][bi], r_in0[1][bi], r_in0[0][bi], r_in0[1][bi]}) + *(f32x4*)(&l_d0[0])); // 16 FanOut
		*(f32x4*)(&l_d0[0]) = (-(*(f32x4*)(&bv71[0]) * v75) + *(f32x4*)(&l_d1[0])); // 17 DelayWrite
		*(f32x4*)(&l_d1[0]) = ((*(f32x4*)(&bv70[0]) * f32x4{r_in0[0][bi], r_in0[1][bi], r_in0[0][bi], r_in0[1][bi]}) - (*(f32x4*)(&bv72[0]) * v75)); // 20 DelayWrite
		*(f32x4*)(&v88[0]) = (v75 * *(f32x4*)(&bv32[0])); // 24 Temp

	}
	std::memcpy(p->d0, l_d0, sizeof l_d0);
	std::memcpy(p->d1, l_d1, sizeof l_d1);
	}
	{
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* const* __restrict r_in2 = (f32* const*)p->ins[2].chans;
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f32* __restrict r_v88 = p->bt88;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* v88 = r_v88 + (bi) * 4;

		// LOOP  6 [4] Audio 1
		f32 v89 = reduce_rows<4, 1>(0, v88, [](f32 z, f32 x){ return (z + x); }); // 25 SeparateLoop
		f32 v91 = (v89 * 2.0f); // 26 Broadcast


		// LOOP  7 [3 5 6] Audio 2
		for (usize i = 0; i < 2; ++i) {
			r_out0[i][bi] = (r_in0[i][bi] + (r_in2[i][bi] * (v91 - r_in0[i][bi]))); // 27 Sink outlet
		}

	}
	}
	u_formant_v1_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_formant_v1_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_formant_v1_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_formant_v1_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_formant_v1_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_formant_v1_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_formant_v1_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_formant_v1_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_formant_v1";
	def.funs = u_formant_v1_funs;
	def.num_ins = 3;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"vowel", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"m", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 1.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_formant_1

// ---- the general body: any other arguments
namespace tzplv_u_formant_g {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_formant_g_funs;

typedef struct u_formant_g {
	tzpl_SynthFuns funs;
	struct tzpl_Engine* engine;
	struct tzpl_Node* node;
	int32_t num_ins;
	int32_t num_outs;
	int32_t maxBlock;
	tzpl_InPort* ins;
	tzpl_OutPort* outs;
	double fs, sd; // sample rate, sample dur

	// constants
	f32 c13[4];
	f32 c14[4];
	f32 c15[4];
	f32 c16[4];
	f32 c17[4];
	f32 c33[4];
	f32 c34[4];
	f32 c35[4];
	f32 c36[4];
	f32 c37[4];
	f32 c23[4];
	f32 c24[4];
	f32 c25[4];
	f32 c26[4];
	f32 c27[4];

	// ports: block buffers (maxBlock rows, interleaved)
	f32* bin0;
	f32* bin1;
	f32* bin2;
	f32* bout0;

	// instance variables
	f32 v47;

	// block buffers (maxBlock rows)
	f32* bk6;
	f32* bk7;
	f32* bk12;
	f32* bk11;
	f32* bk18;
	f32* bk48;
	f32* bk49;
	f32* bk38;
	f32* bk56;
	f32* bk65;
	f32* bk71;
	f32* bk66;
	f32* bk70;
	f32* bk72;
	f32* bk28;
	f32* bk32;
	f32* bt88;

	// delays
	f32* d0;
	f32* d1;

	u64 d0_mask;
	u64 d1_mask;
	// parameter groups: cached source versions
	u32* pgv1;
	u32* pgv2;
	u8 pg_first;

	// sizes that depend on the arguments, and each rounded up to 4
	i32 nd0, nd0p; // lcm(4, chans)
	i32 nd1, nd1p; // chans
	int* bm0; // chans -> lcm(4, chans)

} u_formant_g;

static void u_formant_g_release(u_formant_g* p) {
	free(p->bin0);
	free(p->bin1);
	free(p->bin2);
	free(p->bout0);
	free(p->bk6);
	free(p->bk7);
	free(p->bk12);
	free(p->bk11);
	free(p->bk18);
	free(p->bk48);
	free(p->bk49);
	free(p->bk38);
	free(p->bk56);
	free(p->bk65);
	free(p->bk71);
	free(p->bk66);
	free(p->bk70);
	free(p->bk72);
	free(p->bk28);
	free(p->bk32);
	free(p->bt88);
	free(p->d0);
	free(p->d1);
	free(p->pgv1);
	free(p->pgv2);
	free(p->bm0);
	free(p);
}

u_formant_g* u_formant_g_allocArgs(int32_t maxBlock, const int64_t* a) {
	u_formant_g* p = (u_formant_g*)calloc(1, sizeof(u_formant_g));
	if (!p) return nullptr;
	p->funs = u_formant_g_funs;
	p->nd0 = (i32)(dim_lcm(4, a[0])); p->nd0p = (p->nd0 + 3) & ~3; // lcm(4, chans)
	p->nd1 = (i32)(a[0]); p->nd1p = (p->nd1 + 3) & ~3; // chans
	if (maxBlock < 1) maxBlock = 1;
	bool ok = true;
	ok &= (p->bin0 = (f32*)calloc((size_t)maxBlock * p->nd1p, sizeof(f32))) != nullptr;
	ok &= (p->bin1 = (f32*)calloc((size_t)maxBlock * p->nd1p, sizeof(f32))) != nullptr;
	ok &= (p->bin2 = (f32*)calloc((size_t)maxBlock * p->nd1p, sizeof(f32))) != nullptr;
	ok &= (p->bout0 = (f32*)calloc((size_t)maxBlock * p->nd1p, sizeof(f32))) != nullptr;
	ok &= (p->bk6 = (f32*)calloc((size_t)maxBlock * p->nd1p, sizeof(f32))) != nullptr;
	ok &= (p->bk7 = (f32*)calloc((size_t)maxBlock * p->nd1p, sizeof(f32))) != nullptr;
	ok &= (p->bk12 = (f32*)calloc((size_t)maxBlock * p->nd1p, sizeof(f32))) != nullptr;
	ok &= (p->bk11 = (f32*)calloc((size_t)maxBlock * p->nd1p, sizeof(f32))) != nullptr;
	ok &= (p->bk18 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk48 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk49 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk38 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk56 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk65 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk71 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk66 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk70 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk72 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk28 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk32 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bt88 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->d0 = (decltype(p->d0))voice_calloc((size_t)(p->nd0p), sizeof(*p->d0))) != nullptr;
	ok &= (p->d1 = (decltype(p->d1))voice_calloc((size_t)(p->nd0p), sizeof(*p->d1))) != nullptr;
	ok &= (p->pgv1 = (decltype(p->pgv1))voice_calloc((size_t)(p->nd1), sizeof(*p->pgv1))) != nullptr;
	ok &= (p->pgv2 = (decltype(p->pgv2))voice_calloc((size_t)(p->nd1), sizeof(*p->pgv2))) != nullptr;
	ok &= (p->bm0 = (decltype(p->bm0))voice_calloc((size_t)(p->nd0p), sizeof(*p->bm0))) != nullptr;
	if (!ok) { u_formant_g_release(p); return nullptr; }
	{ const int sd[4] = {1, 1, 1, p->nd1}; const int dd[4] = {1, 1, 1, p->nd0}; broadcast_map(p->bm0, sd, dd, p->nd0); }
	return p;
}

u_formant_g* u_formant_g_alloc(int32_t maxBlock) {
	const int64_t a[1] = {1};
	return u_formant_g_allocArgs(maxBlock, a);
}

tzpl_SErr u_formant_g_free(u_formant_g* p) {
	tzpl_SErr u_formant_g_uninit(u_formant_g* p);
	u_formant_g_uninit(p);
	u_formant_g_release(p);
	return tzpl_errNone;
}

static inline void u_formant_g_gather(u_formant_g* p, i32 from, i32 count) {
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd1, p->nd1p, from, count, p->bin0);
	tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd1, p->nd1p, from, count, p->bin1);
	tzpl::dsp::portToBlock((f32* const*)p->ins[2].chans, p->nd1, p->nd1p, from, count, p->bin2);
}

static inline void u_formant_g_scatter(u_formant_g* p, i32 from, i32 count) {
	tzpl::dsp::blockToPort(p->bout0, p->nd1, p->nd1p, (f32* const*)p->outs[0].chans, from, count);
}

tzpl_SErr u_formant_g_init(u_formant_g* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in0 = p->bin0; (void)in0;
	f32* in1 = p->bin1; (void)in1;
	f32* in2 = p->bin2; (void)in2;
	static f32 k13[4] = {650.0f, 1080.0f, 2650.0f, 2900.0f};
	memcpy(p->c13, k13, 4 * sizeof(f32));
	static f32 k14[4] = {400.0f, 1700.0f, 2600.0f, 3200.0f};
	memcpy(p->c14, k14, 4 * sizeof(f32));
	static f32 k15[4] = {290.0f, 1870.0f, 2800.0f, 3250.0f};
	memcpy(p->c15, k15, 4 * sizeof(f32));
	static f32 k16[4] = {400.0f, 800.0f, 2600.0f, 2800.0f};
	memcpy(p->c16, k16, 4 * sizeof(f32));
	static f32 k17[4] = {350.0f, 600.0f, 2700.0f, 2900.0f};
	memcpy(p->c17, k17, 4 * sizeof(f32));
	static f32 k33[4] = {0.123f, 0.083f, 0.045f, 0.045f};
	memcpy(p->c33, k33, 4 * sizeof(f32));
	static f32 k34[4] = {0.175f, 0.047f, 0.038f, 0.038f};
	memcpy(p->c34, k34, 4 * sizeof(f32));
	static f32 k35[4] = {0.138f, 0.048f, 0.036f, 0.037f};
	memcpy(p->c35, k35, 4 * sizeof(f32));
	static f32 k36[4] = {0.1f, 0.1f, 0.038f, 0.043f};
	memcpy(p->c36, k36, 4 * sizeof(f32));
	static f32 k37[4] = {0.114f, 0.1f, 0.037f, 0.041f};
	memcpy(p->c37, k37, 4 * sizeof(f32));
	static f32 k23[4] = {1.0f, 0.501f, 0.447f, 0.398f};
	memcpy(p->c23, k23, 4 * sizeof(f32));
	static f32 k24[4] = {1.0f, 0.2f, 0.251f, 0.2f};
	memcpy(p->c24, k24, 4 * sizeof(f32));
	static f32 k25[4] = {1.0f, 0.178f, 0.126f, 0.1f};
	memcpy(p->c25, k25, 4 * sizeof(f32));
	static f32 k26[4] = {1.0f, 0.316f, 0.251f, 0.251f};
	memcpy(p->c26, k26, 4 * sizeof(f32));
	static f32 k27[4] = {1.0f, 0.1f, 0.141f, 0.2f};
	memcpy(p->c27, k27, 4 * sizeof(f32));

	// LOOP  0 [] Init 1
	p->v47 = (6.2831855f * (f32)(p->sd)); // 1 Rate

	memset(p->pgv1, 0xff, sizeof(u32) * (size_t)p->nd1);
	memset(p->pgv2, 0xff, sizeof(u32) * (size_t)p->nd1);
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_formant_g_uninit(u_formant_g* p) {
	return tzpl_errNone;
}

tzpl_SErr u_formant_g_reset(u_formant_g* p) {
	u_formant_g_uninit(p);
	u_formant_g_init(p);
	return tzpl_errNone;
}

void u_formant_g_process(u_formant_g* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	// parameter groups: 0 cached, 1 compute once, 2 every sample
	u8 pgd1 = 0;
	for (int c = 0; c < p->nd1; ++c) {
		bool k = p->ins[1].isConst[c];
		u32 v = p->ins[1].version[c];
		u8 d = !k ? 2 : (v != p->pgv1[c] ? 1 : 0);
		if (d > pgd1) pgd1 = d;
		p->pgv1[c] = k ? v : 0xffffffffu;
	}
	u8 pgd2 = 0;
	for (int c = 0; c < p->nd1; ++c) {
		bool k = p->ins[2].isConst[c];
		u32 v = p->ins[2].version[c];
		u8 d = !k ? 2 : (v != p->pgv2[c] ? 1 : 0);
		if (d > pgd2) pgd2 = d;
		p->pgv2[c] = k ? v : 0xffffffffu;
	}
	u8 pg0 = std::max<u8>({p->pg_first, pgd1});
	u8 pg1 = std::max<u8>({p->pg_first, pgd2});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd1, p->nd1p, off, n, p->bin0);
	if (p->pg_first || pgd1) tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd1, p->nd1p, off, n, p->bin1);
	tzpl::dsp::portToBlock((f32* const*)p->ins[2].chans, p->nd1, p->nd1p, off, n, p->bin2);
	if (pg0 == 2) {
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv6 = p->bk6;
	f32* __restrict r_bv7 = p->bk7;
	f32* __restrict r_bv12 = p->bk12;
	f32* __restrict r_bv11 = p->bk11;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * p->nd1p;
		f32* bv6 = r_bv6 + (bi) * pgS0 * p->nd1p;
		f32* bv7 = r_bv7 + (bi) * pgS0 * p->nd1p;
		f32* bv12 = r_bv12 + (bi) * pgS0 * p->nd1p;
		f32* bv11 = r_bv11 + (bi) * pgS0 * p->nd1p;

		// LOOP  1 [] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd1p; i += 4) {
			*(f32x4*)(&bv6[i]) = min(max(*(f32x4*)(&in1[i]), (f32x4)(0.0f)), (f32x4)(4.0f)); // 3 Rate
			*(f32x4*)(&bv7[i]) = floor(*(f32x4*)(&bv6[i])); // 4 Rate
			*(f32x4*)(&bv12[i]) = (*(f32x4*)(&bv6[i]) - *(f32x4*)(&bv7[i])); // 6 Rate
			*(f32x4*)(&bv11[i]) = min((*(f32x4*)(&bv7[i]) + (f32x4)(1.0f)), (f32x4)(4.0f)); // 7 Rate
		}

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv6 = p->bk6;
	f32* __restrict r_bv7 = p->bk7;
	f32* __restrict r_bv12 = p->bk12;
	f32* __restrict r_bv11 = p->bk11;
		f32* in1 = r_in1 + (bi) * p->nd1p;
		f32* bv6 = r_bv6 + (bi) * pgS0 * p->nd1p;
		f32* bv7 = r_bv7 + (bi) * pgS0 * p->nd1p;
		f32* bv12 = r_bv12 + (bi) * pgS0 * p->nd1p;
		f32* bv11 = r_bv11 + (bi) * pgS0 * p->nd1p;

		// LOOP  1 [] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd1p; i += 4) {
			*(f32x4*)(&bv6[i]) = min(max(*(f32x4*)(&in1[i]), (f32x4)(0.0f)), (f32x4)(4.0f)); // 3 Rate
			*(f32x4*)(&bv7[i]) = floor(*(f32x4*)(&bv6[i])); // 4 Rate
			*(f32x4*)(&bv12[i]) = (*(f32x4*)(&bv6[i]) - *(f32x4*)(&bv7[i])); // 6 Rate
			*(f32x4*)(&bv11[i]) = min((*(f32x4*)(&bv7[i]) + (f32x4)(1.0f)), (f32x4)(4.0f)); // 7 Rate
		}

	}
	if (pg0 == 2) {
	f32* __restrict r_bv7 = p->bk7;
	f32* __restrict r_bv12 = p->bk12;
	f32* __restrict r_bv11 = p->bk11;
	f32* __restrict r_bv18 = p->bk18;
	f32* __restrict r_bv48 = p->bk48;
	f32* __restrict r_bv49 = p->bk49;
	f32* __restrict r_bv38 = p->bk38;
	f32* __restrict r_bv56 = p->bk56;
	f32* __restrict r_bv65 = p->bk65;
	f32* __restrict r_bv71 = p->bk71;
	f32* __restrict r_bv66 = p->bk66;
	f32* __restrict r_bv70 = p->bk70;
	f32* __restrict r_bv72 = p->bk72;
	f32* __restrict r_bv28 = p->bk28;
	f32* __restrict r_bv32 = p->bk32;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* bv7 = r_bv7 + (bi) * pgS0 * p->nd1p;
		f32* bv12 = r_bv12 + (bi) * pgS0 * p->nd1p;
		f32* bv11 = r_bv11 + (bi) * pgS0 * p->nd1p;
		f32* bv18 = r_bv18 + (bi) * pgS0 * p->nd0p;
		f32* bv48 = r_bv48 + (bi) * pgS0 * p->nd0p;
		f32* bv49 = r_bv49 + (bi) * pgS0 * p->nd0p;
		f32* bv38 = r_bv38 + (bi) * pgS0 * p->nd0p;
		f32* bv56 = r_bv56 + (bi) * pgS0 * p->nd0p;
		f32* bv65 = r_bv65 + (bi) * pgS0 * p->nd0p;
		f32* bv71 = r_bv71 + (bi) * pgS0 * p->nd0p;
		f32* bv66 = r_bv66 + (bi) * pgS0 * p->nd0p;
		f32* bv70 = r_bv70 + (bi) * pgS0 * p->nd0p;
		f32* bv72 = r_bv72 + (bi) * pgS0 * p->nd0p;
		f32* bv28 = r_bv28 + (bi) * pgS0 * p->nd0p;
		f32* bv32 = r_bv32 + (bi) * pgS0 * p->nd0p;

		// LOOP  2 [0 1] Block lcm(4, chans)
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv18[i]) = vseln(f32x4{bv7[p->bm0[i]], bv7[p->bm0[i + 1]], bv7[p->bm0[i + 2]], bv7[p->bm0[i + 3]]}, std::array<f32x4, 5>{f32x4{p->c13[(i) % 4], p->c13[(i + 1) % 4], p->c13[(i + 2) % 4], p->c13[(i + 3) % 4]}, f32x4{p->c14[(i) % 4], p->c14[(i + 1) % 4], p->c14[(i + 2) % 4], p->c14[(i + 3) % 4]}, f32x4{p->c15[(i) % 4], p->c15[(i + 1) % 4], p->c15[(i + 2) % 4], p->c15[(i + 3) % 4]}, f32x4{p->c16[(i) % 4], p->c16[(i + 1) % 4], p->c16[(i + 2) % 4], p->c16[(i + 3) % 4]}, f32x4{p->c17[(i) % 4], p->c17[(i + 1) % 4], p->c17[(i + 2) % 4], p->c17[(i + 3) % 4]}}); // 5 Rate
			*(f32x4*)(&bv48[i]) = ((f32x4)(p->v47) * (*(f32x4*)(&bv18[i]) + (f32x4{bv12[p->bm0[i]], bv12[p->bm0[i + 1]], bv12[p->bm0[i + 2]], bv12[p->bm0[i + 3]]} * (vseln(f32x4{bv11[p->bm0[i]], bv11[p->bm0[i + 1]], bv11[p->bm0[i + 2]], bv11[p->bm0[i + 3]]}, std::array<f32x4, 5>{f32x4{p->c13[(i) % 4], p->c13[(i + 1) % 4], p->c13[(i + 2) % 4], p->c13[(i + 3) % 4]}, f32x4{p->c14[(i) % 4], p->c14[(i + 1) % 4], p->c14[(i + 2) % 4], p->c14[(i + 3) % 4]}, f32x4{p->c15[(i) % 4], p->c15[(i + 1) % 4], p->c15[(i + 2) % 4], p->c15[(i + 3) % 4]}, f32x4{p->c16[(i) % 4], p->c16[(i + 1) % 4], p->c16[(i + 2) % 4], p->c16[(i + 3) % 4]}, f32x4{p->c17[(i) % 4], p->c17[(i + 1) % 4], p->c17[(i + 2) % 4], p->c17[(i + 3) % 4]}}) - *(f32x4*)(&bv18[i]))))); // 8 Rate
			*(f32x4*)(&bv49[i]) = sin(*(f32x4*)(&bv48[i])); // 9 Rate
			*(f32x4*)(&bv38[i]) = vseln(f32x4{bv7[p->bm0[i]], bv7[p->bm0[i + 1]], bv7[p->bm0[i + 2]], bv7[p->bm0[i + 3]]}, std::array<f32x4, 5>{f32x4{p->c33[(i) % 4], p->c33[(i + 1) % 4], p->c33[(i + 2) % 4], p->c33[(i + 3) % 4]}, f32x4{p->c34[(i) % 4], p->c34[(i + 1) % 4], p->c34[(i + 2) % 4], p->c34[(i + 3) % 4]}, f32x4{p->c35[(i) % 4], p->c35[(i + 1) % 4], p->c35[(i + 2) % 4], p->c35[(i + 3) % 4]}, f32x4{p->c36[(i) % 4], p->c36[(i + 1) % 4], p->c36[(i + 2) % 4], p->c36[(i + 3) % 4]}, f32x4{p->c37[(i) % 4], p->c37[(i + 1) % 4], p->c37[(i + 2) % 4], p->c37[(i + 3) % 4]}}); // 10 Rate
			*(f32x4*)(&bv56[i]) = (*(f32x4*)(&bv49[i]) * sinh(((((f32x4)(0.3465736f) * (*(f32x4*)(&bv38[i]) + (f32x4{bv12[p->bm0[i]], bv12[p->bm0[i + 1]], bv12[p->bm0[i + 2]], bv12[p->bm0[i + 3]]} * (vseln(f32x4{bv11[p->bm0[i]], bv11[p->bm0[i + 1]], bv11[p->bm0[i + 2]], bv11[p->bm0[i + 3]]}, std::array<f32x4, 5>{f32x4{p->c33[(i) % 4], p->c33[(i + 1) % 4], p->c33[(i + 2) % 4], p->c33[(i + 3) % 4]}, f32x4{p->c34[(i) % 4], p->c34[(i + 1) % 4], p->c34[(i + 2) % 4], p->c34[(i + 3) % 4]}, f32x4{p->c35[(i) % 4], p->c35[(i + 1) % 4], p->c35[(i + 2) % 4], p->c35[(i + 3) % 4]}, f32x4{p->c36[(i) % 4], p->c36[(i + 1) % 4], p->c36[(i + 2) % 4], p->c36[(i + 3) % 4]}, f32x4{p->c37[(i) % 4], p->c37[(i + 1) % 4], p->c37[(i + 2) % 4], p->c37[(i + 3) % 4]}}) - *(f32x4*)(&bv38[i]))))) * *(f32x4*)(&bv48[i])) / *(f32x4*)(&bv49[i])))); // 11 Rate
			*(f32x4*)(&bv65[i]) = ((f32x4)(1.0f) / ((f32x4)(1.0f) + *(f32x4*)(&bv56[i]))); // 12 Rate
			*(f32x4*)(&bv71[i]) = (((f32x4)(-2.0f) * cos(*(f32x4*)(&bv48[i]))) * *(f32x4*)(&bv65[i])); // 13 Rate
			*(f32x4*)(&bv66[i]) = (*(f32x4*)(&bv56[i]) * *(f32x4*)(&bv65[i])); // 14 Rate
			*(f32x4*)(&bv70[i]) = (-*(f32x4*)(&bv56[i]) * *(f32x4*)(&bv65[i])); // 18 Rate
			*(f32x4*)(&bv72[i]) = (((f32x4)(1.0f) - *(f32x4*)(&bv56[i])) * *(f32x4*)(&bv65[i])); // 19 Rate
			*(f32x4*)(&bv28[i]) = vseln(f32x4{bv7[p->bm0[i]], bv7[p->bm0[i + 1]], bv7[p->bm0[i + 2]], bv7[p->bm0[i + 3]]}, std::array<f32x4, 5>{f32x4{p->c23[(i) % 4], p->c23[(i + 1) % 4], p->c23[(i + 2) % 4], p->c23[(i + 3) % 4]}, f32x4{p->c24[(i) % 4], p->c24[(i + 1) % 4], p->c24[(i + 2) % 4], p->c24[(i + 3) % 4]}, f32x4{p->c25[(i) % 4], p->c25[(i + 1) % 4], p->c25[(i + 2) % 4], p->c25[(i + 3) % 4]}, f32x4{p->c26[(i) % 4], p->c26[(i + 1) % 4], p->c26[(i + 2) % 4], p->c26[(i + 3) % 4]}, f32x4{p->c27[(i) % 4], p->c27[(i + 1) % 4], p->c27[(i + 2) % 4], p->c27[(i + 3) % 4]}}); // 22 Rate
			*(f32x4*)(&bv32[i]) = (*(f32x4*)(&bv28[i]) + (f32x4{bv12[p->bm0[i]], bv12[p->bm0[i + 1]], bv12[p->bm0[i + 2]], bv12[p->bm0[i + 3]]} * (vseln(f32x4{bv11[p->bm0[i]], bv11[p->bm0[i + 1]], bv11[p->bm0[i + 2]], bv11[p->bm0[i + 3]]}, std::array<f32x4, 5>{f32x4{p->c23[(i) % 4], p->c23[(i + 1) % 4], p->c23[(i + 2) % 4], p->c23[(i + 3) % 4]}, f32x4{p->c24[(i) % 4], p->c24[(i + 1) % 4], p->c24[(i + 2) % 4], p->c24[(i + 3) % 4]}, f32x4{p->c25[(i) % 4], p->c25[(i + 1) % 4], p->c25[(i + 2) % 4], p->c25[(i + 3) % 4]}, f32x4{p->c26[(i) % 4], p->c26[(i + 1) % 4], p->c26[(i + 2) % 4], p->c26[(i + 3) % 4]}, f32x4{p->c27[(i) % 4], p->c27[(i + 1) % 4], p->c27[(i + 2) % 4], p->c27[(i + 3) % 4]}}) - *(f32x4*)(&bv28[i])))); // 23 Rate
		}

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_bv7 = p->bk7;
	f32* __restrict r_bv12 = p->bk12;
	f32* __restrict r_bv11 = p->bk11;
	f32* __restrict r_bv18 = p->bk18;
	f32* __restrict r_bv48 = p->bk48;
	f32* __restrict r_bv49 = p->bk49;
	f32* __restrict r_bv38 = p->bk38;
	f32* __restrict r_bv56 = p->bk56;
	f32* __restrict r_bv65 = p->bk65;
	f32* __restrict r_bv71 = p->bk71;
	f32* __restrict r_bv66 = p->bk66;
	f32* __restrict r_bv70 = p->bk70;
	f32* __restrict r_bv72 = p->bk72;
	f32* __restrict r_bv28 = p->bk28;
	f32* __restrict r_bv32 = p->bk32;
		f32* bv7 = r_bv7 + (bi) * pgS0 * p->nd1p;
		f32* bv12 = r_bv12 + (bi) * pgS0 * p->nd1p;
		f32* bv11 = r_bv11 + (bi) * pgS0 * p->nd1p;
		f32* bv18 = r_bv18 + (bi) * pgS0 * p->nd0p;
		f32* bv48 = r_bv48 + (bi) * pgS0 * p->nd0p;
		f32* bv49 = r_bv49 + (bi) * pgS0 * p->nd0p;
		f32* bv38 = r_bv38 + (bi) * pgS0 * p->nd0p;
		f32* bv56 = r_bv56 + (bi) * pgS0 * p->nd0p;
		f32* bv65 = r_bv65 + (bi) * pgS0 * p->nd0p;
		f32* bv71 = r_bv71 + (bi) * pgS0 * p->nd0p;
		f32* bv66 = r_bv66 + (bi) * pgS0 * p->nd0p;
		f32* bv70 = r_bv70 + (bi) * pgS0 * p->nd0p;
		f32* bv72 = r_bv72 + (bi) * pgS0 * p->nd0p;
		f32* bv28 = r_bv28 + (bi) * pgS0 * p->nd0p;
		f32* bv32 = r_bv32 + (bi) * pgS0 * p->nd0p;

		// LOOP  2 [0 1] Block lcm(4, chans)
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv18[i]) = vseln(f32x4{bv7[p->bm0[i]], bv7[p->bm0[i + 1]], bv7[p->bm0[i + 2]], bv7[p->bm0[i + 3]]}, std::array<f32x4, 5>{f32x4{p->c13[(i) % 4], p->c13[(i + 1) % 4], p->c13[(i + 2) % 4], p->c13[(i + 3) % 4]}, f32x4{p->c14[(i) % 4], p->c14[(i + 1) % 4], p->c14[(i + 2) % 4], p->c14[(i + 3) % 4]}, f32x4{p->c15[(i) % 4], p->c15[(i + 1) % 4], p->c15[(i + 2) % 4], p->c15[(i + 3) % 4]}, f32x4{p->c16[(i) % 4], p->c16[(i + 1) % 4], p->c16[(i + 2) % 4], p->c16[(i + 3) % 4]}, f32x4{p->c17[(i) % 4], p->c17[(i + 1) % 4], p->c17[(i + 2) % 4], p->c17[(i + 3) % 4]}}); // 5 Rate
			*(f32x4*)(&bv48[i]) = ((f32x4)(p->v47) * (*(f32x4*)(&bv18[i]) + (f32x4{bv12[p->bm0[i]], bv12[p->bm0[i + 1]], bv12[p->bm0[i + 2]], bv12[p->bm0[i + 3]]} * (vseln(f32x4{bv11[p->bm0[i]], bv11[p->bm0[i + 1]], bv11[p->bm0[i + 2]], bv11[p->bm0[i + 3]]}, std::array<f32x4, 5>{f32x4{p->c13[(i) % 4], p->c13[(i + 1) % 4], p->c13[(i + 2) % 4], p->c13[(i + 3) % 4]}, f32x4{p->c14[(i) % 4], p->c14[(i + 1) % 4], p->c14[(i + 2) % 4], p->c14[(i + 3) % 4]}, f32x4{p->c15[(i) % 4], p->c15[(i + 1) % 4], p->c15[(i + 2) % 4], p->c15[(i + 3) % 4]}, f32x4{p->c16[(i) % 4], p->c16[(i + 1) % 4], p->c16[(i + 2) % 4], p->c16[(i + 3) % 4]}, f32x4{p->c17[(i) % 4], p->c17[(i + 1) % 4], p->c17[(i + 2) % 4], p->c17[(i + 3) % 4]}}) - *(f32x4*)(&bv18[i]))))); // 8 Rate
			*(f32x4*)(&bv49[i]) = sin(*(f32x4*)(&bv48[i])); // 9 Rate
			*(f32x4*)(&bv38[i]) = vseln(f32x4{bv7[p->bm0[i]], bv7[p->bm0[i + 1]], bv7[p->bm0[i + 2]], bv7[p->bm0[i + 3]]}, std::array<f32x4, 5>{f32x4{p->c33[(i) % 4], p->c33[(i + 1) % 4], p->c33[(i + 2) % 4], p->c33[(i + 3) % 4]}, f32x4{p->c34[(i) % 4], p->c34[(i + 1) % 4], p->c34[(i + 2) % 4], p->c34[(i + 3) % 4]}, f32x4{p->c35[(i) % 4], p->c35[(i + 1) % 4], p->c35[(i + 2) % 4], p->c35[(i + 3) % 4]}, f32x4{p->c36[(i) % 4], p->c36[(i + 1) % 4], p->c36[(i + 2) % 4], p->c36[(i + 3) % 4]}, f32x4{p->c37[(i) % 4], p->c37[(i + 1) % 4], p->c37[(i + 2) % 4], p->c37[(i + 3) % 4]}}); // 10 Rate
			*(f32x4*)(&bv56[i]) = (*(f32x4*)(&bv49[i]) * sinh(((((f32x4)(0.3465736f) * (*(f32x4*)(&bv38[i]) + (f32x4{bv12[p->bm0[i]], bv12[p->bm0[i + 1]], bv12[p->bm0[i + 2]], bv12[p->bm0[i + 3]]} * (vseln(f32x4{bv11[p->bm0[i]], bv11[p->bm0[i + 1]], bv11[p->bm0[i + 2]], bv11[p->bm0[i + 3]]}, std::array<f32x4, 5>{f32x4{p->c33[(i) % 4], p->c33[(i + 1) % 4], p->c33[(i + 2) % 4], p->c33[(i + 3) % 4]}, f32x4{p->c34[(i) % 4], p->c34[(i + 1) % 4], p->c34[(i + 2) % 4], p->c34[(i + 3) % 4]}, f32x4{p->c35[(i) % 4], p->c35[(i + 1) % 4], p->c35[(i + 2) % 4], p->c35[(i + 3) % 4]}, f32x4{p->c36[(i) % 4], p->c36[(i + 1) % 4], p->c36[(i + 2) % 4], p->c36[(i + 3) % 4]}, f32x4{p->c37[(i) % 4], p->c37[(i + 1) % 4], p->c37[(i + 2) % 4], p->c37[(i + 3) % 4]}}) - *(f32x4*)(&bv38[i]))))) * *(f32x4*)(&bv48[i])) / *(f32x4*)(&bv49[i])))); // 11 Rate
			*(f32x4*)(&bv65[i]) = ((f32x4)(1.0f) / ((f32x4)(1.0f) + *(f32x4*)(&bv56[i]))); // 12 Rate
			*(f32x4*)(&bv71[i]) = (((f32x4)(-2.0f) * cos(*(f32x4*)(&bv48[i]))) * *(f32x4*)(&bv65[i])); // 13 Rate
			*(f32x4*)(&bv66[i]) = (*(f32x4*)(&bv56[i]) * *(f32x4*)(&bv65[i])); // 14 Rate
			*(f32x4*)(&bv70[i]) = (-*(f32x4*)(&bv56[i]) * *(f32x4*)(&bv65[i])); // 18 Rate
			*(f32x4*)(&bv72[i]) = (((f32x4)(1.0f) - *(f32x4*)(&bv56[i])) * *(f32x4*)(&bv65[i])); // 19 Rate
			*(f32x4*)(&bv28[i]) = vseln(f32x4{bv7[p->bm0[i]], bv7[p->bm0[i + 1]], bv7[p->bm0[i + 2]], bv7[p->bm0[i + 3]]}, std::array<f32x4, 5>{f32x4{p->c23[(i) % 4], p->c23[(i + 1) % 4], p->c23[(i + 2) % 4], p->c23[(i + 3) % 4]}, f32x4{p->c24[(i) % 4], p->c24[(i + 1) % 4], p->c24[(i + 2) % 4], p->c24[(i + 3) % 4]}, f32x4{p->c25[(i) % 4], p->c25[(i + 1) % 4], p->c25[(i + 2) % 4], p->c25[(i + 3) % 4]}, f32x4{p->c26[(i) % 4], p->c26[(i + 1) % 4], p->c26[(i + 2) % 4], p->c26[(i + 3) % 4]}, f32x4{p->c27[(i) % 4], p->c27[(i + 1) % 4], p->c27[(i + 2) % 4], p->c27[(i + 3) % 4]}}); // 22 Rate
			*(f32x4*)(&bv32[i]) = (*(f32x4*)(&bv28[i]) + (f32x4{bv12[p->bm0[i]], bv12[p->bm0[i + 1]], bv12[p->bm0[i + 2]], bv12[p->bm0[i + 3]]} * (vseln(f32x4{bv11[p->bm0[i]], bv11[p->bm0[i + 1]], bv11[p->bm0[i + 2]], bv11[p->bm0[i + 3]]}, std::array<f32x4, 5>{f32x4{p->c23[(i) % 4], p->c23[(i + 1) % 4], p->c23[(i + 2) % 4], p->c23[(i + 3) % 4]}, f32x4{p->c24[(i) % 4], p->c24[(i + 1) % 4], p->c24[(i + 2) % 4], p->c24[(i + 3) % 4]}, f32x4{p->c25[(i) % 4], p->c25[(i + 1) % 4], p->c25[(i + 2) % 4], p->c25[(i + 3) % 4]}, f32x4{p->c26[(i) % 4], p->c26[(i + 1) % 4], p->c26[(i + 2) % 4], p->c26[(i + 3) % 4]}, f32x4{p->c27[(i) % 4], p->c27[(i + 1) % 4], p->c27[(i + 2) % 4], p->c27[(i + 3) % 4]}}) - *(f32x4*)(&bv28[i])))); // 23 Rate
		}

	}
	{
	f32* __restrict r_in0 = p->bin0;
	f32* __restrict r_bv71 = p->bk71;
	f32* __restrict r_bv66 = p->bk66;
	f32* __restrict r_bv70 = p->bk70;
	f32* __restrict r_bv72 = p->bk72;
	f32* __restrict r_bv32 = p->bk32;
	f32* __restrict r_v88 = p->bt88;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * p->nd1p;
		f32* bv71 = r_bv71 + (bi) * pgS0 * p->nd0p;
		f32* bv66 = r_bv66 + (bi) * pgS0 * p->nd0p;
		f32* bv70 = r_bv70 + (bi) * pgS0 * p->nd0p;
		f32* bv72 = r_bv72 + (bi) * pgS0 * p->nd0p;
		f32* bv32 = r_bv32 + (bi) * pgS0 * p->nd0p;
		f32* v88 = r_v88 + (bi) * p->nd0p;

		// LOOP  4 [2 3] Audio lcm(4, chans)
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			f32x4 v75 = ((*(f32x4*)(&bv66[i]) * f32x4{in0[p->bm0[i]], in0[p->bm0[i + 1]], in0[p->bm0[i + 2]], in0[p->bm0[i + 3]]}) + *(f32x4*)(&p->d0[i])); // 16 FanOut
			*(f32x4*)(&p->d0[i]) = (-(*(f32x4*)(&bv71[i]) * v75) + *(f32x4*)(&p->d1[i])); // 17 DelayWrite
			*(f32x4*)(&p->d1[i]) = ((*(f32x4*)(&bv70[i]) * f32x4{in0[p->bm0[i]], in0[p->bm0[i + 1]], in0[p->bm0[i + 2]], in0[p->bm0[i + 3]]}) - (*(f32x4*)(&bv72[i]) * v75)); // 20 DelayWrite
			*(f32x4*)(&v88[i]) = (v75 * *(f32x4*)(&bv32[i])); // 24 Temp
		}

	}
	}
	{
	f32* __restrict r_in0 = p->bin0;
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_out0 = p->bout0;
	f32* __restrict r_v88 = p->bt88;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * p->nd1p;
		f32* in2 = r_in2 + (bi) * p->nd1p;
		f32* out0 = r_out0 + (bi) * p->nd1p;
		f32* v88 = r_v88 + (bi) * p->nd0p;

		// LOOP  6 [4] Audio 1
		f32 v89 = [&]{ f32 z = v88[0]; for (usize _k89 = 1; _k89 < (usize)p->nd0; ++_k89) { z = (z + v88[(0 + _k89)]); } return z; }(); // 25 SeparateLoop
		f32 v91 = (v89 * 2.0f); // 26 Broadcast


		// LOOP  7 [3 5 6] Audio chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd1p; i += 4) {
			*(f32x4*)&out0[i] = (*(f32x4*)(&in0[i]) + (*(f32x4*)(&in2[i]) * ((f32x4)(v91) - *(f32x4*)(&in0[i])))); // 27 Sink outlet
		}

	}
	}
	u_formant_g_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_formant_g_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_formant_g_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_formant_g_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_formant_g_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_formant_g_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_formant_g_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_formant_g_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_formant_g";
	def.funs = u_formant_g_funs;
	def.num_ins = 3;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"vowel", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"m", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 1.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}


static tzpl_SErr u_formant_g_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
	(void)ins; (void)outs;
	if (a[0] > 65536) return tzpl_errResourceLimit;
	ins[0].dims[0] = (uint32_t)(1);
	ins[0].dims[1] = (uint32_t)(1);
	ins[0].dims[2] = (uint32_t)(1);
	ins[0].dims[3] = (uint32_t)(a[0]);
	ins[0].rank = 1;
	if (a[0] > 65536) return tzpl_errResourceLimit;
	ins[1].dims[0] = (uint32_t)(1);
	ins[1].dims[1] = (uint32_t)(1);
	ins[1].dims[2] = (uint32_t)(1);
	ins[1].dims[3] = (uint32_t)(a[0]);
	ins[1].rank = 1;
	if (a[0] > 65536) return tzpl_errResourceLimit;
	ins[2].dims[0] = (uint32_t)(1);
	ins[2].dims[1] = (uint32_t)(1);
	ins[2].dims[2] = (uint32_t)(1);
	ins[2].dims[3] = (uint32_t)(a[0]);
	ins[2].rank = 1;
	if (a[0] > 65536) return tzpl_errResourceLimit;
	outs[0].dims[0] = (uint32_t)(1);
	outs[0].dims[1] = (uint32_t)(1);
	outs[0].dims[2] = (uint32_t)(1);
	outs[0].dims[3] = (uint32_t)(a[0]);
	outs[0].rank = 1;
	return tzpl_errNone;
}

tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = { {"chans", 1} };
	tzpl_ArgDefList list = {1, args, u_formant_g_shapes, (tzpl_SynthData* (*)(int32_t, const int64_t*))u_formant_g_allocArgs};
	return list;
}



} // namespace tzplv_u_formant_g

namespace {
struct u_formant_Variants {
	tzpl_SynthDef defs[2];
	u_formant_Variants() {
		defs[0] = tzplv_u_formant_0::load();
		defs[1] = tzplv_u_formant_1::load();
	}
};
u_formant_Variants const& u_formant_variants() { static u_formant_Variants v; return v; }
const int64_t u_formant_variantArgs[2][1] = {
	{1},
	{2},
};
int u_formant_findVariant(const int64_t* a) {
	for (int k = 0; k < 2; ++k) {
		bool same = true;
		for (int i = 0; i < 1; ++i) same = same && a[i] == u_formant_variantArgs[k][i];
		if (same) return k;
	}
	return -1;
}
} // namespace

static tzpl_SErr u_formant_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
	return tzplv_u_formant_g::loadArgDefs().shapes(a, ins, outs);
}

static tzpl_SynthData* u_formant_allocArgs(int32_t maxBlock, const int64_t* a) {
	int k = u_formant_findVariant(a);
	if (k < 0) return tzplv_u_formant_g::loadArgDefs().alloc(maxBlock, a);
	tzpl_SynthDef const& d = u_formant_variants().defs[k];
	tzpl_SynthData* p = d.funs.alloc(maxBlock);
	if (p) p->funs = d.funs;
	return p;
}

static tzpl_SynthDef load() {
	tzpl_SynthDef def = u_formant_variants().defs[0];
	def.name = "u_formant";
	return def;
}

static tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = {
		{"chans", 1},
	};
	tzpl_ArgDefList list = {1, args, u_formant_shapes, u_formant_allocArgs};
	return list;
}

extern "C" const tzpl_StaticPlugin tzplp_u_formant = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	loadArgDefs,
};
