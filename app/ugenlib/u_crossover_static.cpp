
#include "tzpl_plugin_abi.h"
#include "tzpl_matrix_transform.hpp"
#include "tzpl_random.hpp"
#include "tzpl_delay_interp.hpp"
#include "tzpl_dsp/scan.hpp"
#include "tzpl_dsp/state_space.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <array>
#include "tzpl_dsp/vec_types.hpp"

// ---- variant 0: u_crossover(1)
namespace tzplv_u_crossover_0 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_crossover_v0_funs;

typedef struct u_crossover_v0 {
	tzpl_SynthFuns funs;
	struct tzpl_Engine* engine;
	struct tzpl_Node* node;
	int32_t num_ins;
	int32_t num_outs;
	int32_t maxBlock;
	tzpl_InPort* ins;
	tzpl_OutPort* outs;
	double fs, sd; // sample rate, sample dur

	// instance variables
	f32 v6;
	f32 v63;

	// block buffers (maxBlock rows)
	f32* rc0_x;
	f32* rc0_a;
	f32* rc0_b;
	f32* rc0_w;
	tzpl::dsp::BlockStateSpaceIO<f32, 2, 1, 1> ss0[1];
	u8 ssv0;
	f32* rc1_x;
	f32* rc1_a;
	f32* rc1_b;
	f32* rc1_w;
	tzpl::dsp::BlockStateSpaceIO<f32, 2, 1, 1> ss1[1];
	u8 ssv1;
	f32* rc2_x;
	f32* rc2_a;
	f32* rc2_b;
	f32* rc2_w;
	tzpl::dsp::BlockStateSpaceIO<f32, 2, 1, 1> ss2[1];
	u8 ssv2;
	f32* rc3_x;
	f32* rc3_a;
	f32* rc3_b;
	f32* rc3_w;
	tzpl::dsp::BlockStateSpaceIO<f32, 2, 1, 1> ss3[1];
	u8 ssv3;
	f32* bk7;
	f32* bk9;
	f32* bk15;
	f32* bk13;
	f32* bk27;
	f32* bk29;
	f32* bk31;
	f32* bk28;
	f32* bk30;
	f32* bk32;
	f32* bk64;
	f32* bk66;
	f32* bk72;
	f32* bk70;
	f32* bk85;
	f32* bk87;
	f32* bk89;
	f32* bk86;
	f32* bk88;
	f32* bk90;
	f32* bt35;
	f32* bt48;
	f32* bt93;
	f32* bt106;

	// delays
	f32 d0;
	f32 d1;
	f32 d2;
	f32 d3;
	f32 d4;
	f32 d5;
	f32 d6;
	f32 d7;

	u64 d0_mask;
	u64 d1_mask;
	u64 d2_mask;
	u64 d3_mask;
	u64 d4_mask;
	u64 d5_mask;
	u64 d6_mask;
	u64 d7_mask;
	// parameter groups: cached source versions
	u32 pgv1[1];
	u8 pg_first;

} u_crossover_v0;

u_crossover_v0* u_crossover_v0_alloc(int32_t maxBlock) {
	u_crossover_v0* p = (u_crossover_v0*)calloc(1, sizeof(u_crossover_v0));
	p->funs = u_crossover_v0_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bk7 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk9 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk15 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk13 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk27 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk29 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk31 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk28 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk30 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk32 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk64 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk66 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk72 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk70 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk85 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk87 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk89 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk86 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk88 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk90 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt35 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt48 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt93 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt106 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_x = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_a = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_b = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_w = (f32*)calloc((size_t)maxBlock * 1 + 1, sizeof(f32));
	p->rc1_x = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc1_a = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc1_b = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc1_w = (f32*)calloc((size_t)maxBlock * 1 + 1, sizeof(f32));
	p->rc2_x = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc2_a = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc2_b = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc2_w = (f32*)calloc((size_t)maxBlock * 1 + 1, sizeof(f32));
	p->rc3_x = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc3_a = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc3_b = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc3_w = (f32*)calloc((size_t)maxBlock * 1 + 1, sizeof(f32));
	return p;
}

tzpl_SErr u_crossover_v0_free(u_crossover_v0* p) {
	tzpl_SErr u_crossover_v0_uninit(u_crossover_v0* p);
	u_crossover_v0_uninit(p);
	free(p->bk7);
	free(p->bk9);
	free(p->bk15);
	free(p->bk13);
	free(p->bk27);
	free(p->bk29);
	free(p->bk31);
	free(p->bk28);
	free(p->bk30);
	free(p->bk32);
	free(p->bk64);
	free(p->bk66);
	free(p->bk72);
	free(p->bk70);
	free(p->bk85);
	free(p->bk87);
	free(p->bk89);
	free(p->bk86);
	free(p->bk88);
	free(p->bk90);
	free(p->bt35);
	free(p->bt48);
	free(p->bt93);
	free(p->bt106);
	free(p->rc0_x);
	free(p->rc0_a);
	free(p->rc0_b);
	free(p->rc0_w);
	free(p->rc1_x);
	free(p->rc1_a);
	free(p->rc1_b);
	free(p->rc1_w);
	free(p->rc2_x);
	free(p->rc2_a);
	free(p->rc2_b);
	free(p->rc2_w);
	free(p->rc3_x);
	free(p->rc3_a);
	free(p->rc3_b);
	free(p->rc3_w);
	free(p);
	return tzpl_errNone;
}

static inline void u_crossover_v0_gather(u_crossover_v0* p, i32 from, i32 count) {
}

static inline void u_crossover_v0_scatter(u_crossover_v0* p, i32 from, i32 count) {
}

tzpl_SErr u_crossover_v0_init(u_crossover_v0* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z0[1] = {}; f32* in0 = z0; (void)in0;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;

	// LOOP  0 [] Init 1
	f32 v4 = (f32)(p->sd); // 1 FanOut
	p->v6 = (6.2831855f * v4); // 2 Rate
	p->v63 = (6.2831855f * v4); // 21 Rate

	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_crossover_v0_uninit(u_crossover_v0* p) {
	return tzpl_errNone;
}

tzpl_SErr u_crossover_v0_reset(u_crossover_v0* p) {
	u_crossover_v0_uninit(p);
	u_crossover_v0_init(p);
	return tzpl_errNone;
}

void u_crossover_v0_process(u_crossover_v0* p, i32 off, i32 n) {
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
	u8 pg0 = std::max<u8>({p->pg_first, pgd1});
	i32 pgS0 = pg0 == 2;
	if (pg0 == 2) {
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv7 = p->bk7;
	f32* __restrict r_bv9 = p->bk9;
	f32* __restrict r_bv15 = p->bk15;
	f32* __restrict r_bv13 = p->bk13;
	f32* __restrict r_bv27 = p->bk27;
	f32* __restrict r_bv29 = p->bk29;
	f32* __restrict r_bv31 = p->bk31;
	f32* __restrict r_bv28 = p->bk28;
	f32* __restrict r_bv30 = p->bk30;
	f32* __restrict r_bv32 = p->bk32;
	f32* __restrict r_bv64 = p->bk64;
	f32* __restrict r_bv66 = p->bk66;
	f32* __restrict r_bv72 = p->bk72;
	f32* __restrict r_bv70 = p->bk70;
	f32* __restrict r_bv85 = p->bk85;
	f32* __restrict r_bv87 = p->bk87;
	f32* __restrict r_bv89 = p->bk89;
	f32* __restrict r_bv86 = p->bk86;
	f32* __restrict r_bv88 = p->bk88;
	f32* __restrict r_bv90 = p->bk90;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv7 = r_bv7[(bi) * pgS0];
		f32& bv9 = r_bv9[(bi) * pgS0];
		f32& bv15 = r_bv15[(bi) * pgS0];
		f32& bv13 = r_bv13[(bi) * pgS0];
		f32& bv27 = r_bv27[(bi) * pgS0];
		f32& bv29 = r_bv29[(bi) * pgS0];
		f32& bv31 = r_bv31[(bi) * pgS0];
		f32& bv28 = r_bv28[(bi) * pgS0];
		f32& bv30 = r_bv30[(bi) * pgS0];
		f32& bv32 = r_bv32[(bi) * pgS0];
		f32& bv64 = r_bv64[(bi) * pgS0];
		f32& bv66 = r_bv66[(bi) * pgS0];
		f32& bv72 = r_bv72[(bi) * pgS0];
		f32& bv70 = r_bv70[(bi) * pgS0];
		f32& bv85 = r_bv85[(bi) * pgS0];
		f32& bv87 = r_bv87[(bi) * pgS0];
		f32& bv89 = r_bv89[(bi) * pgS0];
		f32& bv86 = r_bv86[(bi) * pgS0];
		f32& bv88 = r_bv88[(bi) * pgS0];
		f32& bv90 = r_bv90[(bi) * pgS0];

		// LOOP  1 [0] Block 1
		bv7 = (p->v6 * in1[0]); // 4 Rate
		bv9 = std::cos(bv7); // 5 Rate
		bv15 = (1.0f - bv9); // 6 Rate
		bv13 = ((std::sin(bv7) * 1.4142135f) * 0.5f); // 7 Rate
		bv27 = (1.0f / (1.0f + bv13)); // 8 Rate
		bv29 = (bv15 * bv27); // 9 Rate
		bv31 = ((-2.0f * bv9) * bv27); // 11 Rate
		bv28 = ((bv15 * 0.5f) * bv27); // 12 Rate
		bv30 = ((bv15 * 0.5f) * bv27); // 15 Rate
		bv32 = ((1.0f - bv13) * bv27); // 16 Rate
		bv64 = (p->v63 * in1[0]); // 22 Rate
		bv66 = std::cos(bv64); // 23 Rate
		bv72 = (1.0f + bv66); // 24 Rate
		bv70 = ((std::sin(bv64) * 1.4142135f) * 0.5f); // 25 Rate
		bv85 = (1.0f / (1.0f + bv70)); // 26 Rate
		bv87 = (-bv72 * bv85); // 27 Rate
		bv89 = ((-2.0f * bv66) * bv85); // 28 Rate
		bv86 = ((bv72 * 0.5f) * bv85); // 29 Rate
		bv88 = ((bv72 * 0.5f) * bv85); // 32 Rate
		bv90 = ((1.0f - bv70) * bv85); // 33 Rate

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv7 = p->bk7;
	f32* __restrict r_bv9 = p->bk9;
	f32* __restrict r_bv15 = p->bk15;
	f32* __restrict r_bv13 = p->bk13;
	f32* __restrict r_bv27 = p->bk27;
	f32* __restrict r_bv29 = p->bk29;
	f32* __restrict r_bv31 = p->bk31;
	f32* __restrict r_bv28 = p->bk28;
	f32* __restrict r_bv30 = p->bk30;
	f32* __restrict r_bv32 = p->bk32;
	f32* __restrict r_bv64 = p->bk64;
	f32* __restrict r_bv66 = p->bk66;
	f32* __restrict r_bv72 = p->bk72;
	f32* __restrict r_bv70 = p->bk70;
	f32* __restrict r_bv85 = p->bk85;
	f32* __restrict r_bv87 = p->bk87;
	f32* __restrict r_bv89 = p->bk89;
	f32* __restrict r_bv86 = p->bk86;
	f32* __restrict r_bv88 = p->bk88;
	f32* __restrict r_bv90 = p->bk90;
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv7 = r_bv7[(bi) * pgS0];
		f32& bv9 = r_bv9[(bi) * pgS0];
		f32& bv15 = r_bv15[(bi) * pgS0];
		f32& bv13 = r_bv13[(bi) * pgS0];
		f32& bv27 = r_bv27[(bi) * pgS0];
		f32& bv29 = r_bv29[(bi) * pgS0];
		f32& bv31 = r_bv31[(bi) * pgS0];
		f32& bv28 = r_bv28[(bi) * pgS0];
		f32& bv30 = r_bv30[(bi) * pgS0];
		f32& bv32 = r_bv32[(bi) * pgS0];
		f32& bv64 = r_bv64[(bi) * pgS0];
		f32& bv66 = r_bv66[(bi) * pgS0];
		f32& bv72 = r_bv72[(bi) * pgS0];
		f32& bv70 = r_bv70[(bi) * pgS0];
		f32& bv85 = r_bv85[(bi) * pgS0];
		f32& bv87 = r_bv87[(bi) * pgS0];
		f32& bv89 = r_bv89[(bi) * pgS0];
		f32& bv86 = r_bv86[(bi) * pgS0];
		f32& bv88 = r_bv88[(bi) * pgS0];
		f32& bv90 = r_bv90[(bi) * pgS0];

		// LOOP  1 [0] Block 1
		bv7 = (p->v6 * in1[0]); // 4 Rate
		bv9 = std::cos(bv7); // 5 Rate
		bv15 = (1.0f - bv9); // 6 Rate
		bv13 = ((std::sin(bv7) * 1.4142135f) * 0.5f); // 7 Rate
		bv27 = (1.0f / (1.0f + bv13)); // 8 Rate
		bv29 = (bv15 * bv27); // 9 Rate
		bv31 = ((-2.0f * bv9) * bv27); // 11 Rate
		bv28 = ((bv15 * 0.5f) * bv27); // 12 Rate
		bv30 = ((bv15 * 0.5f) * bv27); // 15 Rate
		bv32 = ((1.0f - bv13) * bv27); // 16 Rate
		bv64 = (p->v63 * in1[0]); // 22 Rate
		bv66 = std::cos(bv64); // 23 Rate
		bv72 = (1.0f + bv66); // 24 Rate
		bv70 = ((std::sin(bv64) * 1.4142135f) * 0.5f); // 25 Rate
		bv85 = (1.0f / (1.0f + bv70)); // 26 Rate
		bv87 = (-bv72 * bv85); // 27 Rate
		bv89 = ((-2.0f * bv66) * bv85); // 28 Rate
		bv86 = ((bv72 * 0.5f) * bv85); // 29 Rate
		bv88 = ((bv72 * 0.5f) * bv85); // 32 Rate
		bv90 = ((1.0f - bv70) * bv85); // 33 Rate

	}
	{ // recurrence 0: block state space (2 states, 1 in, 1 out, 1 chans)
	if (pgS0) {
	{
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_bv29 = p->bk29;
	f32* __restrict r_bv31 = p->bk31;
	f32* __restrict r_bv28 = p->bk28;
	f32* __restrict r_bv30 = p->bk30;
	f32* __restrict r_bv32 = p->bk32;
	f32* __restrict r_v35 = p->bt35;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32& bv29 = r_bv29[(bi) * pgS0];
		f32& bv31 = r_bv31[(bi) * pgS0];
		f32& bv28 = r_bv28[(bi) * pgS0];
		f32& bv30 = r_bv30[(bi) * pgS0];
		f32& bv32 = r_bv32[(bi) * pgS0];
		f32& v35 = r_v35[bi];

		// LOOP  2 [1] Audio 1
		v35 = ((bv28 * in0[0]) + p->d0); // 13 FanOut
		p->d0 = (((bv29 * in0[0]) - (bv31 * v35)) + p->d1); // 14
		p->d1 = ((bv30 * in0[0]) - (bv32 * v35)); // 17

	}
	}
	} else {
	{
	f32* __restrict r_bv29 = p->bk29;
	f32* __restrict r_bv31 = p->bk31;
	f32* __restrict r_bv28 = p->bk28;
	f32* __restrict r_bv30 = p->bk30;
	f32* __restrict r_bv32 = p->bk32;
		i32 bi = off;
		f32& bv29 = r_bv29[(bi) * pgS0];
		f32& bv31 = r_bv31[(bi) * pgS0];
		f32& bv28 = r_bv28[(bi) * pgS0];
		f32& bv30 = r_bv30[(bi) * pgS0];
		f32& bv32 = r_bv32[(bi) * pgS0];
		bool rebuild = !p->ssv0 || pg0 == 1;
		auto step = [&](auto* s, auto const* x, auto* y) {
			using W = std::remove_pointer_t<decltype(s)>;
			(void)x;
			W n0 = W(((((bv29) * x[0]) - ((bv31) * (((bv28) * x[0]) + s[0]))) + s[1]));
			W n1 = W((((bv30) * x[0]) - ((bv32) * (((bv28) * x[0]) + s[0]))));
			y[0] = W((((bv28) * x[0]) + s[0]));
			s[0] = n0;
			s[1] = n1;
		};
		if (rebuild) p->ss0[0] = tzpl::dsp::BlockStateSpaceIO<f32, 2, 1, 1>::build(step);
		f32 s[2] = {p->d0, p->d1};
		f32 const* xin[1] = {(f32*)p->ins[0].chans[0] + off * 1};
		int xinc[1] = {1};
		f32* yout[1] = {p->bt35 + off * 1};
		int yinc[1] = {1};
		tzpl::dsp::runStateSpaceIO(p->ss0[0], step, s, xin, xinc, yout, yinc, n);
		p->d0 = s[0];
		p->d1 = s[1];
		p->ssv0 = 1;
	}
	}
	}
	{ // recurrence 2: block state space (2 states, 1 in, 1 out, 1 chans)
	if (pgS0) {
	{
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_bv87 = p->bk87;
	f32* __restrict r_bv89 = p->bk89;
	f32* __restrict r_bv86 = p->bk86;
	f32* __restrict r_bv88 = p->bk88;
	f32* __restrict r_bv90 = p->bk90;
	f32* __restrict r_v93 = p->bt93;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32& bv87 = r_bv87[(bi) * pgS0];
		f32& bv89 = r_bv89[(bi) * pgS0];
		f32& bv86 = r_bv86[(bi) * pgS0];
		f32& bv88 = r_bv88[(bi) * pgS0];
		f32& bv90 = r_bv90[(bi) * pgS0];
		f32& v93 = r_v93[bi];

		// LOOP  4 [1 2] Audio 1
		v93 = ((bv86 * in0[0]) + p->d4); // 30 FanOut
		p->d4 = (((bv87 * in0[0]) - (bv89 * v93)) + p->d5); // 31
		p->d5 = ((bv88 * in0[0]) - (bv90 * v93)); // 34

	}
	}
	} else {
	{
	f32* __restrict r_bv87 = p->bk87;
	f32* __restrict r_bv89 = p->bk89;
	f32* __restrict r_bv86 = p->bk86;
	f32* __restrict r_bv88 = p->bk88;
	f32* __restrict r_bv90 = p->bk90;
		i32 bi = off;
		f32& bv87 = r_bv87[(bi) * pgS0];
		f32& bv89 = r_bv89[(bi) * pgS0];
		f32& bv86 = r_bv86[(bi) * pgS0];
		f32& bv88 = r_bv88[(bi) * pgS0];
		f32& bv90 = r_bv90[(bi) * pgS0];
		bool rebuild = !p->ssv2 || pg0 == 1;
		auto step = [&](auto* s, auto const* x, auto* y) {
			using W = std::remove_pointer_t<decltype(s)>;
			(void)x;
			W n0 = W(((((bv87) * x[0]) - ((bv89) * (((bv86) * x[0]) + s[0]))) + s[1]));
			W n1 = W((((bv88) * x[0]) - ((bv90) * (((bv86) * x[0]) + s[0]))));
			y[0] = W((((bv86) * x[0]) + s[0]));
			s[0] = n0;
			s[1] = n1;
		};
		if (rebuild) p->ss2[0] = tzpl::dsp::BlockStateSpaceIO<f32, 2, 1, 1>::build(step);
		f32 s[2] = {p->d4, p->d5};
		f32 const* xin[1] = {(f32*)p->ins[0].chans[0] + off * 1};
		int xinc[1] = {1};
		f32* yout[1] = {p->bt93 + off * 1};
		int yinc[1] = {1};
		tzpl::dsp::runStateSpaceIO(p->ss2[0], step, s, xin, xinc, yout, yinc, n);
		p->d4 = s[0];
		p->d5 = s[1];
		p->ssv2 = 1;
	}
	}
	}
	{ // recurrence 3: block state space (2 states, 1 in, 1 out, 1 chans)
	if (pgS0) {
	{
	f32* __restrict r_bv87 = p->bk87;
	f32* __restrict r_bv89 = p->bk89;
	f32* __restrict r_bv86 = p->bk86;
	f32* __restrict r_bv88 = p->bk88;
	f32* __restrict r_bv90 = p->bk90;
	f32* __restrict r_v93 = p->bt93;
	f32* __restrict r_v106 = p->bt106;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32& bv87 = r_bv87[(bi) * pgS0];
		f32& bv89 = r_bv89[(bi) * pgS0];
		f32& bv86 = r_bv86[(bi) * pgS0];
		f32& bv88 = r_bv88[(bi) * pgS0];
		f32& bv90 = r_bv90[(bi) * pgS0];
		f32& v93 = r_v93[bi];
		f32& v106 = r_v106[bi];

		// LOOP  5 [1 4] Audio 1
		v106 = ((bv86 * v93) + p->d6); // 35 FanOut
		p->d6 = (((bv87 * v93) - (bv89 * v106)) + p->d7); // 36
		p->d7 = ((bv88 * v93) - (bv90 * v106)); // 37

	}
	}
	} else {
	{
	f32* __restrict r_bv87 = p->bk87;
	f32* __restrict r_bv89 = p->bk89;
	f32* __restrict r_bv86 = p->bk86;
	f32* __restrict r_bv88 = p->bk88;
	f32* __restrict r_bv90 = p->bk90;
		i32 bi = off;
		f32& bv87 = r_bv87[(bi) * pgS0];
		f32& bv89 = r_bv89[(bi) * pgS0];
		f32& bv86 = r_bv86[(bi) * pgS0];
		f32& bv88 = r_bv88[(bi) * pgS0];
		f32& bv90 = r_bv90[(bi) * pgS0];
		bool rebuild = !p->ssv3 || pg0 == 1;
		auto step = [&](auto* s, auto const* x, auto* y) {
			using W = std::remove_pointer_t<decltype(s)>;
			(void)x;
			W n0 = W(((((bv87) * x[0]) - ((bv89) * (((bv86) * x[0]) + s[0]))) + s[1]));
			W n1 = W((((bv88) * x[0]) - ((bv90) * (((bv86) * x[0]) + s[0]))));
			y[0] = W((((bv86) * x[0]) + s[0]));
			s[0] = n0;
			s[1] = n1;
		};
		if (rebuild) p->ss3[0] = tzpl::dsp::BlockStateSpaceIO<f32, 2, 1, 1>::build(step);
		f32 s[2] = {p->d6, p->d7};
		f32 const* xin[1] = {p->bt93 + off * 1};
		int xinc[1] = {1};
		f32* yout[1] = {p->bt106 + off * 1};
		int yinc[1] = {1};
		tzpl::dsp::runStateSpaceIO(p->ss3[0], step, s, xin, xinc, yout, yinc, n);
		p->d6 = s[0];
		p->d7 = s[1];
		p->ssv3 = 1;
	}
	}
	}
	{ // recurrence 1: block state space (2 states, 1 in, 1 out, 1 chans)
	if (pgS0) {
	{
	f32* __restrict r_bv29 = p->bk29;
	f32* __restrict r_bv31 = p->bk31;
	f32* __restrict r_bv28 = p->bk28;
	f32* __restrict r_bv30 = p->bk30;
	f32* __restrict r_bv32 = p->bk32;
	f32* __restrict r_v35 = p->bt35;
	f32* __restrict r_v48 = p->bt48;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32& bv29 = r_bv29[(bi) * pgS0];
		f32& bv31 = r_bv31[(bi) * pgS0];
		f32& bv28 = r_bv28[(bi) * pgS0];
		f32& bv30 = r_bv30[(bi) * pgS0];
		f32& bv32 = r_bv32[(bi) * pgS0];
		f32& v35 = r_v35[bi];
		f32& v48 = r_v48[bi];

		// LOOP  3 [1 2] Audio 1
		v48 = ((bv28 * v35) + p->d2); // 18 FanOut
		p->d2 = (((bv29 * v35) - (bv31 * v48)) + p->d3); // 19
		p->d3 = ((bv30 * v35) - (bv32 * v48)); // 20

	}
	}
	} else {
	{
	f32* __restrict r_bv29 = p->bk29;
	f32* __restrict r_bv31 = p->bk31;
	f32* __restrict r_bv28 = p->bk28;
	f32* __restrict r_bv30 = p->bk30;
	f32* __restrict r_bv32 = p->bk32;
		i32 bi = off;
		f32& bv29 = r_bv29[(bi) * pgS0];
		f32& bv31 = r_bv31[(bi) * pgS0];
		f32& bv28 = r_bv28[(bi) * pgS0];
		f32& bv30 = r_bv30[(bi) * pgS0];
		f32& bv32 = r_bv32[(bi) * pgS0];
		bool rebuild = !p->ssv1 || pg0 == 1;
		auto step = [&](auto* s, auto const* x, auto* y) {
			using W = std::remove_pointer_t<decltype(s)>;
			(void)x;
			W n0 = W(((((bv29) * x[0]) - ((bv31) * (((bv28) * x[0]) + s[0]))) + s[1]));
			W n1 = W((((bv30) * x[0]) - ((bv32) * (((bv28) * x[0]) + s[0]))));
			y[0] = W((((bv28) * x[0]) + s[0]));
			s[0] = n0;
			s[1] = n1;
		};
		if (rebuild) p->ss1[0] = tzpl::dsp::BlockStateSpaceIO<f32, 2, 1, 1>::build(step);
		f32 s[2] = {p->d2, p->d3};
		f32 const* xin[1] = {p->bt35 + off * 1};
		int xinc[1] = {1};
		f32* yout[1] = {p->bt48 + off * 1};
		int yinc[1] = {1};
		tzpl::dsp::runStateSpaceIO(p->ss1[0], step, s, xin, xinc, yout, yinc, n);
		p->d2 = s[0];
		p->d3 = s[1];
		p->ssv1 = 1;
	}
	}
	}
	{
	f32* __restrict r_out0 = (f32*)p->outs[0].chans[0];
	f32* __restrict r_out1 = (f32*)p->outs[1].chans[0];
	f32* __restrict r_v48 = p->bt48;
	f32* __restrict r_v106 = p->bt106;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* out0 = r_out0 + (bi) * 1;
		f32* out1 = r_out1 + (bi) * 1;
		f32& v48 = r_v48[bi];
		f32& v106 = r_v106[bi];

		// LOOP  6 [3 5] Audio 1
		out0[0] = v48; // 38 Sink outlet
		out1[0] = v106; // 39 Sink outlet

	}
	}
	u_crossover_v0_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_crossover_v0_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_crossover_v0_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_crossover_v0_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_crossover_v0_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_crossover_v0_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_crossover_v0_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_crossover_v0_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_crossover_v0";
	def.funs = u_crossover_v0_funs;
	def.num_ins = 2;
	def.num_outs = 2;
	static tzpl_PortDef ins[] = {
		{"in", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"freq", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {10.0, 20000.0, 1000.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"lo", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"hi", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_crossover_0

// ---- variant 1: u_crossover(2)
namespace tzplv_u_crossover_1 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_crossover_v1_funs;

typedef struct u_crossover_v1 {
	tzpl_SynthFuns funs;
	struct tzpl_Engine* engine;
	struct tzpl_Node* node;
	int32_t num_ins;
	int32_t num_outs;
	int32_t maxBlock;
	tzpl_InPort* ins;
	tzpl_OutPort* outs;
	double fs, sd; // sample rate, sample dur

	// ports: block buffers (maxBlock rows, interleaved)
	f32* bin1;

	// instance variables
	f32 v6;
	f32 v63;

	// block buffers (maxBlock rows)
	f32* rc0_x;
	f32* rc0_a;
	f32* rc0_b;
	f32* rc0_w;
	tzpl::dsp::BlockStateSpaceIO<f32, 2, 1, 1> ss0[2];
	u8 ssv0;
	f32* rc1_x;
	f32* rc1_a;
	f32* rc1_b;
	f32* rc1_w;
	tzpl::dsp::BlockStateSpaceIO<f32, 2, 1, 1> ss1[2];
	u8 ssv1;
	f32* rc2_x;
	f32* rc2_a;
	f32* rc2_b;
	f32* rc2_w;
	tzpl::dsp::BlockStateSpaceIO<f32, 2, 1, 1> ss2[2];
	u8 ssv2;
	f32* rc3_x;
	f32* rc3_a;
	f32* rc3_b;
	f32* rc3_w;
	tzpl::dsp::BlockStateSpaceIO<f32, 2, 1, 1> ss3[2];
	u8 ssv3;
	f32* bk7;
	f32* bk9;
	f32* bk15;
	f32* bk13;
	f32* bk27;
	f32* bk29;
	f32* bk31;
	f32* bk28;
	f32* bk30;
	f32* bk32;
	f32* bk64;
	f32* bk66;
	f32* bk72;
	f32* bk70;
	f32* bk85;
	f32* bk87;
	f32* bk89;
	f32* bk86;
	f32* bk88;
	f32* bk90;
	f32* bt35;
	f32* bt48;
	f32* bt93;
	f32* bt106;

	// delays
	f32 d0[2];
	f32 d1[2];
	f32 d2[2];
	f32 d3[2];
	f32 d4[2];
	f32 d5[2];
	f32 d6[2];
	f32 d7[2];

	u64 d0_mask;
	u64 d1_mask;
	u64 d2_mask;
	u64 d3_mask;
	u64 d4_mask;
	u64 d5_mask;
	u64 d6_mask;
	u64 d7_mask;
	// parameter groups: cached source versions
	u32 pgv1[2];
	u8 pg_first;

} u_crossover_v1;

u_crossover_v1* u_crossover_v1_alloc(int32_t maxBlock) {
	u_crossover_v1* p = (u_crossover_v1*)calloc(1, sizeof(u_crossover_v1));
	p->funs = u_crossover_v1_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bin1 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk7 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk9 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk15 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk13 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk27 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk29 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk31 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk28 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk30 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk32 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk64 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk66 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk72 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk70 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk85 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk87 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk89 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk86 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk88 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk90 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bt35 = (f32*)calloc((size_t)maxBlock * 2, sizeof(f32));
	p->bt48 = (f32*)calloc((size_t)maxBlock * 2, sizeof(f32));
	p->bt93 = (f32*)calloc((size_t)maxBlock * 2, sizeof(f32));
	p->bt106 = (f32*)calloc((size_t)maxBlock * 2, sizeof(f32));
	p->rc0_x = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_a = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_b = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_w = (f32*)calloc((size_t)maxBlock * 1 + 1, sizeof(f32));
	p->rc1_x = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc1_a = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc1_b = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc1_w = (f32*)calloc((size_t)maxBlock * 1 + 1, sizeof(f32));
	p->rc2_x = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc2_a = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc2_b = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc2_w = (f32*)calloc((size_t)maxBlock * 1 + 1, sizeof(f32));
	p->rc3_x = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc3_a = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc3_b = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc3_w = (f32*)calloc((size_t)maxBlock * 1 + 1, sizeof(f32));
	return p;
}

tzpl_SErr u_crossover_v1_free(u_crossover_v1* p) {
	tzpl_SErr u_crossover_v1_uninit(u_crossover_v1* p);
	u_crossover_v1_uninit(p);
	free(p->bin1);
	free(p->bk7);
	free(p->bk9);
	free(p->bk15);
	free(p->bk13);
	free(p->bk27);
	free(p->bk29);
	free(p->bk31);
	free(p->bk28);
	free(p->bk30);
	free(p->bk32);
	free(p->bk64);
	free(p->bk66);
	free(p->bk72);
	free(p->bk70);
	free(p->bk85);
	free(p->bk87);
	free(p->bk89);
	free(p->bk86);
	free(p->bk88);
	free(p->bk90);
	free(p->bt35);
	free(p->bt48);
	free(p->bt93);
	free(p->bt106);
	free(p->rc0_x);
	free(p->rc0_a);
	free(p->rc0_b);
	free(p->rc0_w);
	free(p->rc1_x);
	free(p->rc1_a);
	free(p->rc1_b);
	free(p->rc1_w);
	free(p->rc2_x);
	free(p->rc2_a);
	free(p->rc2_b);
	free(p->rc2_w);
	free(p->rc3_x);
	free(p->rc3_a);
	free(p->rc3_b);
	free(p->rc3_w);
	free(p);
	return tzpl_errNone;
}

static inline void u_crossover_v1_gather(u_crossover_v1* p, i32 from, i32 count) {
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[1].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin1[i * 4 + c] = src[i];
	}
}

static inline void u_crossover_v1_scatter(u_crossover_v1* p, i32 from, i32 count) {
}

tzpl_SErr u_crossover_v1_init(u_crossover_v1* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in1 = p->bin1; (void)in1;

	// LOOP  0 [] Init 1
	f32 v4 = (f32)(p->sd); // 1 FanOut
	p->v6 = (6.2831855f * v4); // 2 Rate
	p->v63 = (6.2831855f * v4); // 21 Rate

	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_crossover_v1_uninit(u_crossover_v1* p) {
	return tzpl_errNone;
}

tzpl_SErr u_crossover_v1_reset(u_crossover_v1* p) {
	u_crossover_v1_uninit(p);
	u_crossover_v1_init(p);
	return tzpl_errNone;
}

void u_crossover_v1_process(u_crossover_v1* p, i32 off, i32 n) {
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
	u8 pg0 = std::max<u8>({p->pg_first, pgd1});
	i32 pgS0 = pg0 == 2;
	if (p->pg_first || pgd1) for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[1].chans[c];
		for (i32 i = off; i < off + n; ++i) p->bin1[i * 4 + c] = src[i];
	}
	if (pg0 == 2) {
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv7 = p->bk7;
	f32* __restrict r_bv9 = p->bk9;
	f32* __restrict r_bv15 = p->bk15;
	f32* __restrict r_bv13 = p->bk13;
	f32* __restrict r_bv27 = p->bk27;
	f32* __restrict r_bv29 = p->bk29;
	f32* __restrict r_bv31 = p->bk31;
	f32* __restrict r_bv28 = p->bk28;
	f32* __restrict r_bv30 = p->bk30;
	f32* __restrict r_bv32 = p->bk32;
	f32* __restrict r_bv64 = p->bk64;
	f32* __restrict r_bv66 = p->bk66;
	f32* __restrict r_bv72 = p->bk72;
	f32* __restrict r_bv70 = p->bk70;
	f32* __restrict r_bv85 = p->bk85;
	f32* __restrict r_bv87 = p->bk87;
	f32* __restrict r_bv89 = p->bk89;
	f32* __restrict r_bv86 = p->bk86;
	f32* __restrict r_bv88 = p->bk88;
	f32* __restrict r_bv90 = p->bk90;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 4;
		f32* bv7 = r_bv7 + (bi) * pgS0 * 4;
		f32* bv9 = r_bv9 + (bi) * pgS0 * 4;
		f32* bv15 = r_bv15 + (bi) * pgS0 * 4;
		f32* bv13 = r_bv13 + (bi) * pgS0 * 4;
		f32* bv27 = r_bv27 + (bi) * pgS0 * 4;
		f32* bv29 = r_bv29 + (bi) * pgS0 * 4;
		f32* bv31 = r_bv31 + (bi) * pgS0 * 4;
		f32* bv28 = r_bv28 + (bi) * pgS0 * 4;
		f32* bv30 = r_bv30 + (bi) * pgS0 * 4;
		f32* bv32 = r_bv32 + (bi) * pgS0 * 4;
		f32* bv64 = r_bv64 + (bi) * pgS0 * 4;
		f32* bv66 = r_bv66 + (bi) * pgS0 * 4;
		f32* bv72 = r_bv72 + (bi) * pgS0 * 4;
		f32* bv70 = r_bv70 + (bi) * pgS0 * 4;
		f32* bv85 = r_bv85 + (bi) * pgS0 * 4;
		f32* bv87 = r_bv87 + (bi) * pgS0 * 4;
		f32* bv89 = r_bv89 + (bi) * pgS0 * 4;
		f32* bv86 = r_bv86 + (bi) * pgS0 * 4;
		f32* bv88 = r_bv88 + (bi) * pgS0 * 4;
		f32* bv90 = r_bv90 + (bi) * pgS0 * 4;

		// LOOP  1 [0] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv7[i] = (p->v6 * in1[i]); // 4 Rate
			bv9[i] = std::cos(bv7[i]); // 5 Rate
			bv15[i] = (1.0f - bv9[i]); // 6 Rate
			bv13[i] = ((std::sin(bv7[i]) * 1.4142135f) * 0.5f); // 7 Rate
			bv27[i] = (1.0f / (1.0f + bv13[i])); // 8 Rate
			bv29[i] = (bv15[i] * bv27[i]); // 9 Rate
			bv31[i] = ((-2.0f * bv9[i]) * bv27[i]); // 11 Rate
			bv28[i] = ((bv15[i] * 0.5f) * bv27[i]); // 12 Rate
			bv30[i] = ((bv15[i] * 0.5f) * bv27[i]); // 15 Rate
			bv32[i] = ((1.0f - bv13[i]) * bv27[i]); // 16 Rate
			bv64[i] = (p->v63 * in1[i]); // 22 Rate
			bv66[i] = std::cos(bv64[i]); // 23 Rate
			bv72[i] = (1.0f + bv66[i]); // 24 Rate
			bv70[i] = ((std::sin(bv64[i]) * 1.4142135f) * 0.5f); // 25 Rate
			bv85[i] = (1.0f / (1.0f + bv70[i])); // 26 Rate
			bv87[i] = (-bv72[i] * bv85[i]); // 27 Rate
			bv89[i] = ((-2.0f * bv66[i]) * bv85[i]); // 28 Rate
			bv86[i] = ((bv72[i] * 0.5f) * bv85[i]); // 29 Rate
			bv88[i] = ((bv72[i] * 0.5f) * bv85[i]); // 32 Rate
			bv90[i] = ((1.0f - bv70[i]) * bv85[i]); // 33 Rate
		}

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv7 = p->bk7;
	f32* __restrict r_bv9 = p->bk9;
	f32* __restrict r_bv15 = p->bk15;
	f32* __restrict r_bv13 = p->bk13;
	f32* __restrict r_bv27 = p->bk27;
	f32* __restrict r_bv29 = p->bk29;
	f32* __restrict r_bv31 = p->bk31;
	f32* __restrict r_bv28 = p->bk28;
	f32* __restrict r_bv30 = p->bk30;
	f32* __restrict r_bv32 = p->bk32;
	f32* __restrict r_bv64 = p->bk64;
	f32* __restrict r_bv66 = p->bk66;
	f32* __restrict r_bv72 = p->bk72;
	f32* __restrict r_bv70 = p->bk70;
	f32* __restrict r_bv85 = p->bk85;
	f32* __restrict r_bv87 = p->bk87;
	f32* __restrict r_bv89 = p->bk89;
	f32* __restrict r_bv86 = p->bk86;
	f32* __restrict r_bv88 = p->bk88;
	f32* __restrict r_bv90 = p->bk90;
		f32* in1 = r_in1 + (bi) * 4;
		f32* bv7 = r_bv7 + (bi) * pgS0 * 4;
		f32* bv9 = r_bv9 + (bi) * pgS0 * 4;
		f32* bv15 = r_bv15 + (bi) * pgS0 * 4;
		f32* bv13 = r_bv13 + (bi) * pgS0 * 4;
		f32* bv27 = r_bv27 + (bi) * pgS0 * 4;
		f32* bv29 = r_bv29 + (bi) * pgS0 * 4;
		f32* bv31 = r_bv31 + (bi) * pgS0 * 4;
		f32* bv28 = r_bv28 + (bi) * pgS0 * 4;
		f32* bv30 = r_bv30 + (bi) * pgS0 * 4;
		f32* bv32 = r_bv32 + (bi) * pgS0 * 4;
		f32* bv64 = r_bv64 + (bi) * pgS0 * 4;
		f32* bv66 = r_bv66 + (bi) * pgS0 * 4;
		f32* bv72 = r_bv72 + (bi) * pgS0 * 4;
		f32* bv70 = r_bv70 + (bi) * pgS0 * 4;
		f32* bv85 = r_bv85 + (bi) * pgS0 * 4;
		f32* bv87 = r_bv87 + (bi) * pgS0 * 4;
		f32* bv89 = r_bv89 + (bi) * pgS0 * 4;
		f32* bv86 = r_bv86 + (bi) * pgS0 * 4;
		f32* bv88 = r_bv88 + (bi) * pgS0 * 4;
		f32* bv90 = r_bv90 + (bi) * pgS0 * 4;

		// LOOP  1 [0] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv7[i] = (p->v6 * in1[i]); // 4 Rate
			bv9[i] = std::cos(bv7[i]); // 5 Rate
			bv15[i] = (1.0f - bv9[i]); // 6 Rate
			bv13[i] = ((std::sin(bv7[i]) * 1.4142135f) * 0.5f); // 7 Rate
			bv27[i] = (1.0f / (1.0f + bv13[i])); // 8 Rate
			bv29[i] = (bv15[i] * bv27[i]); // 9 Rate
			bv31[i] = ((-2.0f * bv9[i]) * bv27[i]); // 11 Rate
			bv28[i] = ((bv15[i] * 0.5f) * bv27[i]); // 12 Rate
			bv30[i] = ((bv15[i] * 0.5f) * bv27[i]); // 15 Rate
			bv32[i] = ((1.0f - bv13[i]) * bv27[i]); // 16 Rate
			bv64[i] = (p->v63 * in1[i]); // 22 Rate
			bv66[i] = std::cos(bv64[i]); // 23 Rate
			bv72[i] = (1.0f + bv66[i]); // 24 Rate
			bv70[i] = ((std::sin(bv64[i]) * 1.4142135f) * 0.5f); // 25 Rate
			bv85[i] = (1.0f / (1.0f + bv70[i])); // 26 Rate
			bv87[i] = (-bv72[i] * bv85[i]); // 27 Rate
			bv89[i] = ((-2.0f * bv66[i]) * bv85[i]); // 28 Rate
			bv86[i] = ((bv72[i] * 0.5f) * bv85[i]); // 29 Rate
			bv88[i] = ((bv72[i] * 0.5f) * bv85[i]); // 32 Rate
			bv90[i] = ((1.0f - bv70[i]) * bv85[i]); // 33 Rate
		}

	}
	{ // recurrence 0: block state space (2 states, 1 in, 1 out, 2 chans)
	if (pgS0) {
	{
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* __restrict r_bv29 = p->bk29;
	f32* __restrict r_bv31 = p->bk31;
	f32* __restrict r_bv28 = p->bk28;
	f32* __restrict r_bv30 = p->bk30;
	f32* __restrict r_bv32 = p->bk32;
	f32* __restrict r_v35 = p->bt35;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* bv29 = r_bv29 + (bi) * pgS0 * 4;
		f32* bv31 = r_bv31 + (bi) * pgS0 * 4;
		f32* bv28 = r_bv28 + (bi) * pgS0 * 4;
		f32* bv30 = r_bv30 + (bi) * pgS0 * 4;
		f32* bv32 = r_bv32 + (bi) * pgS0 * 4;
		f32* v35 = r_v35 + (bi);

		// LOOP  2 [1] Audio 2
		for (usize i = 0; i < 2; ++i) {
			v35[(i) * mb] = ((bv28[i] * r_in0[i][bi]) + p->d0[i]); // 13 FanOut
			p->d0[i] = (((bv29[i] * r_in0[i][bi]) - (bv31[i] * v35[(i) * mb])) + p->d1[i]); // 14
			p->d1[i] = ((bv30[i] * r_in0[i][bi]) - (bv32[i] * v35[(i) * mb])); // 17
		}

	}
	}
	} else {
	{
	f32* __restrict r_bv29 = p->bk29;
	f32* __restrict r_bv31 = p->bk31;
	f32* __restrict r_bv28 = p->bk28;
	f32* __restrict r_bv30 = p->bk30;
	f32* __restrict r_bv32 = p->bk32;
		i32 bi = off;
		f32* bv29 = r_bv29 + (bi) * pgS0 * 4;
		f32* bv31 = r_bv31 + (bi) * pgS0 * 4;
		f32* bv28 = r_bv28 + (bi) * pgS0 * 4;
		f32* bv30 = r_bv30 + (bi) * pgS0 * 4;
		f32* bv32 = r_bv32 + (bi) * pgS0 * 4;
		bool rebuild = !p->ssv0 || pg0 == 1;
		for (int c = 0; c < 2; ++c) {
			auto step = [&](auto* s, auto const* x, auto* y) {
			using W = std::remove_pointer_t<decltype(s)>;
			(void)x;
			W n0 = W(((((bv29[c]) * x[0]) - ((bv31[c]) * (((bv28[c]) * x[0]) + s[0]))) + s[1]));
			W n1 = W((((bv30[c]) * x[0]) - ((bv32[c]) * (((bv28[c]) * x[0]) + s[0]))));
			y[0] = W((((bv28[c]) * x[0]) + s[0]));
			s[0] = n0;
			s[1] = n1;
			};
			if (rebuild) p->ss0[c] = tzpl::dsp::BlockStateSpaceIO<f32, 2, 1, 1>::build(step);
			f32 s[2] = {p->d0[c], p->d1[c]};
			f32 const* xin[1] = {(f32*)p->ins[0].chans[c] + off};
			int xinc[1] = {1};
			f32* yout[1] = {p->bt35 + c * mb + off};
			int yinc[1] = {1};
			tzpl::dsp::runStateSpaceIO(p->ss0[c], step, s, xin, xinc, yout, yinc, n);
			p->d0[c] = s[0];
			p->d1[c] = s[1];
		}
		p->ssv0 = 1;
	}
	}
	}
	{ // recurrence 2: block state space (2 states, 1 in, 1 out, 2 chans)
	if (pgS0) {
	{
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* __restrict r_bv87 = p->bk87;
	f32* __restrict r_bv89 = p->bk89;
	f32* __restrict r_bv86 = p->bk86;
	f32* __restrict r_bv88 = p->bk88;
	f32* __restrict r_bv90 = p->bk90;
	f32* __restrict r_v93 = p->bt93;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* bv87 = r_bv87 + (bi) * pgS0 * 4;
		f32* bv89 = r_bv89 + (bi) * pgS0 * 4;
		f32* bv86 = r_bv86 + (bi) * pgS0 * 4;
		f32* bv88 = r_bv88 + (bi) * pgS0 * 4;
		f32* bv90 = r_bv90 + (bi) * pgS0 * 4;
		f32* v93 = r_v93 + (bi);

		// LOOP  4 [1 2] Audio 2
		for (usize i = 0; i < 2; ++i) {
			v93[(i) * mb] = ((bv86[i] * r_in0[i][bi]) + p->d4[i]); // 30 FanOut
			p->d4[i] = (((bv87[i] * r_in0[i][bi]) - (bv89[i] * v93[(i) * mb])) + p->d5[i]); // 31
			p->d5[i] = ((bv88[i] * r_in0[i][bi]) - (bv90[i] * v93[(i) * mb])); // 34
		}

	}
	}
	} else {
	{
	f32* __restrict r_bv87 = p->bk87;
	f32* __restrict r_bv89 = p->bk89;
	f32* __restrict r_bv86 = p->bk86;
	f32* __restrict r_bv88 = p->bk88;
	f32* __restrict r_bv90 = p->bk90;
		i32 bi = off;
		f32* bv87 = r_bv87 + (bi) * pgS0 * 4;
		f32* bv89 = r_bv89 + (bi) * pgS0 * 4;
		f32* bv86 = r_bv86 + (bi) * pgS0 * 4;
		f32* bv88 = r_bv88 + (bi) * pgS0 * 4;
		f32* bv90 = r_bv90 + (bi) * pgS0 * 4;
		bool rebuild = !p->ssv2 || pg0 == 1;
		for (int c = 0; c < 2; ++c) {
			auto step = [&](auto* s, auto const* x, auto* y) {
			using W = std::remove_pointer_t<decltype(s)>;
			(void)x;
			W n0 = W(((((bv87[c]) * x[0]) - ((bv89[c]) * (((bv86[c]) * x[0]) + s[0]))) + s[1]));
			W n1 = W((((bv88[c]) * x[0]) - ((bv90[c]) * (((bv86[c]) * x[0]) + s[0]))));
			y[0] = W((((bv86[c]) * x[0]) + s[0]));
			s[0] = n0;
			s[1] = n1;
			};
			if (rebuild) p->ss2[c] = tzpl::dsp::BlockStateSpaceIO<f32, 2, 1, 1>::build(step);
			f32 s[2] = {p->d4[c], p->d5[c]};
			f32 const* xin[1] = {(f32*)p->ins[0].chans[c] + off};
			int xinc[1] = {1};
			f32* yout[1] = {p->bt93 + c * mb + off};
			int yinc[1] = {1};
			tzpl::dsp::runStateSpaceIO(p->ss2[c], step, s, xin, xinc, yout, yinc, n);
			p->d4[c] = s[0];
			p->d5[c] = s[1];
		}
		p->ssv2 = 1;
	}
	}
	}
	{ // recurrence 3: block state space (2 states, 1 in, 1 out, 2 chans)
	if (pgS0) {
	{
	f32* __restrict r_bv87 = p->bk87;
	f32* __restrict r_bv89 = p->bk89;
	f32* __restrict r_bv86 = p->bk86;
	f32* __restrict r_bv88 = p->bk88;
	f32* __restrict r_bv90 = p->bk90;
	f32* __restrict r_v93 = p->bt93;
	f32* __restrict r_v106 = p->bt106;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* bv87 = r_bv87 + (bi) * pgS0 * 4;
		f32* bv89 = r_bv89 + (bi) * pgS0 * 4;
		f32* bv86 = r_bv86 + (bi) * pgS0 * 4;
		f32* bv88 = r_bv88 + (bi) * pgS0 * 4;
		f32* bv90 = r_bv90 + (bi) * pgS0 * 4;
		f32* v93 = r_v93 + (bi);
		f32* v106 = r_v106 + (bi);

		// LOOP  5 [1 4] Audio 2
		for (usize i = 0; i < 2; ++i) {
			v106[(i) * mb] = ((bv86[i] * v93[(i) * mb]) + p->d6[i]); // 35 FanOut
			p->d6[i] = (((bv87[i] * v93[(i) * mb]) - (bv89[i] * v106[(i) * mb])) + p->d7[i]); // 36
			p->d7[i] = ((bv88[i] * v93[(i) * mb]) - (bv90[i] * v106[(i) * mb])); // 37
		}

	}
	}
	} else {
	{
	f32* __restrict r_bv87 = p->bk87;
	f32* __restrict r_bv89 = p->bk89;
	f32* __restrict r_bv86 = p->bk86;
	f32* __restrict r_bv88 = p->bk88;
	f32* __restrict r_bv90 = p->bk90;
		i32 bi = off;
		f32* bv87 = r_bv87 + (bi) * pgS0 * 4;
		f32* bv89 = r_bv89 + (bi) * pgS0 * 4;
		f32* bv86 = r_bv86 + (bi) * pgS0 * 4;
		f32* bv88 = r_bv88 + (bi) * pgS0 * 4;
		f32* bv90 = r_bv90 + (bi) * pgS0 * 4;
		bool rebuild = !p->ssv3 || pg0 == 1;
		for (int c = 0; c < 2; ++c) {
			auto step = [&](auto* s, auto const* x, auto* y) {
			using W = std::remove_pointer_t<decltype(s)>;
			(void)x;
			W n0 = W(((((bv87[c]) * x[0]) - ((bv89[c]) * (((bv86[c]) * x[0]) + s[0]))) + s[1]));
			W n1 = W((((bv88[c]) * x[0]) - ((bv90[c]) * (((bv86[c]) * x[0]) + s[0]))));
			y[0] = W((((bv86[c]) * x[0]) + s[0]));
			s[0] = n0;
			s[1] = n1;
			};
			if (rebuild) p->ss3[c] = tzpl::dsp::BlockStateSpaceIO<f32, 2, 1, 1>::build(step);
			f32 s[2] = {p->d6[c], p->d7[c]};
			f32 const* xin[1] = {p->bt93 + c * mb + off};
			int xinc[1] = {1};
			f32* yout[1] = {p->bt106 + c * mb + off};
			int yinc[1] = {1};
			tzpl::dsp::runStateSpaceIO(p->ss3[c], step, s, xin, xinc, yout, yinc, n);
			p->d6[c] = s[0];
			p->d7[c] = s[1];
		}
		p->ssv3 = 1;
	}
	}
	}
	{ // recurrence 1: block state space (2 states, 1 in, 1 out, 2 chans)
	if (pgS0) {
	{
	f32* __restrict r_bv29 = p->bk29;
	f32* __restrict r_bv31 = p->bk31;
	f32* __restrict r_bv28 = p->bk28;
	f32* __restrict r_bv30 = p->bk30;
	f32* __restrict r_bv32 = p->bk32;
	f32* __restrict r_v35 = p->bt35;
	f32* __restrict r_v48 = p->bt48;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* bv29 = r_bv29 + (bi) * pgS0 * 4;
		f32* bv31 = r_bv31 + (bi) * pgS0 * 4;
		f32* bv28 = r_bv28 + (bi) * pgS0 * 4;
		f32* bv30 = r_bv30 + (bi) * pgS0 * 4;
		f32* bv32 = r_bv32 + (bi) * pgS0 * 4;
		f32* v35 = r_v35 + (bi);
		f32* v48 = r_v48 + (bi);

		// LOOP  3 [1 2] Audio 2
		for (usize i = 0; i < 2; ++i) {
			v48[(i) * mb] = ((bv28[i] * v35[(i) * mb]) + p->d2[i]); // 18 FanOut
			p->d2[i] = (((bv29[i] * v35[(i) * mb]) - (bv31[i] * v48[(i) * mb])) + p->d3[i]); // 19
			p->d3[i] = ((bv30[i] * v35[(i) * mb]) - (bv32[i] * v48[(i) * mb])); // 20
		}

	}
	}
	} else {
	{
	f32* __restrict r_bv29 = p->bk29;
	f32* __restrict r_bv31 = p->bk31;
	f32* __restrict r_bv28 = p->bk28;
	f32* __restrict r_bv30 = p->bk30;
	f32* __restrict r_bv32 = p->bk32;
		i32 bi = off;
		f32* bv29 = r_bv29 + (bi) * pgS0 * 4;
		f32* bv31 = r_bv31 + (bi) * pgS0 * 4;
		f32* bv28 = r_bv28 + (bi) * pgS0 * 4;
		f32* bv30 = r_bv30 + (bi) * pgS0 * 4;
		f32* bv32 = r_bv32 + (bi) * pgS0 * 4;
		bool rebuild = !p->ssv1 || pg0 == 1;
		for (int c = 0; c < 2; ++c) {
			auto step = [&](auto* s, auto const* x, auto* y) {
			using W = std::remove_pointer_t<decltype(s)>;
			(void)x;
			W n0 = W(((((bv29[c]) * x[0]) - ((bv31[c]) * (((bv28[c]) * x[0]) + s[0]))) + s[1]));
			W n1 = W((((bv30[c]) * x[0]) - ((bv32[c]) * (((bv28[c]) * x[0]) + s[0]))));
			y[0] = W((((bv28[c]) * x[0]) + s[0]));
			s[0] = n0;
			s[1] = n1;
			};
			if (rebuild) p->ss1[c] = tzpl::dsp::BlockStateSpaceIO<f32, 2, 1, 1>::build(step);
			f32 s[2] = {p->d2[c], p->d3[c]};
			f32 const* xin[1] = {p->bt35 + c * mb + off};
			int xinc[1] = {1};
			f32* yout[1] = {p->bt48 + c * mb + off};
			int yinc[1] = {1};
			tzpl::dsp::runStateSpaceIO(p->ss1[c], step, s, xin, xinc, yout, yinc, n);
			p->d2[c] = s[0];
			p->d3[c] = s[1];
		}
		p->ssv1 = 1;
	}
	}
	}
	{
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f32* const* __restrict r_out1 = (f32* const*)p->outs[1].chans;
	f32* __restrict r_v48 = p->bt48;
	f32* __restrict r_v106 = p->bt106;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* v48 = r_v48 + (bi);
		f32* v106 = r_v106 + (bi);

		// LOOP  6 [3 5] Audio 2
		for (usize i = 0; i < 2; ++i) {
			r_out0[i][bi] = v48[(i) * mb]; // 38 Sink outlet
			r_out1[i][bi] = v106[(i) * mb]; // 39 Sink outlet
		}

	}
	}
	u_crossover_v1_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_crossover_v1_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_crossover_v1_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_crossover_v1_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_crossover_v1_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_crossover_v1_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_crossover_v1_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_crossover_v1_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_crossover_v1";
	def.funs = u_crossover_v1_funs;
	def.num_ins = 2;
	def.num_outs = 2;
	static tzpl_PortDef ins[] = {
		{"in", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"freq", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {10.0, 20000.0, 1000.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"lo", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"hi", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_crossover_1

// ---- the general body: any other arguments
namespace tzplv_u_crossover_g {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_crossover_g_funs;

typedef struct u_crossover_g {
	tzpl_SynthFuns funs;
	struct tzpl_Engine* engine;
	struct tzpl_Node* node;
	int32_t num_ins;
	int32_t num_outs;
	int32_t maxBlock;
	tzpl_InPort* ins;
	tzpl_OutPort* outs;
	double fs, sd; // sample rate, sample dur

	// ports: block buffers (maxBlock rows, interleaved)
	f32* bin0;
	f32* bin1;
	f32* bout0;
	f32* bout1;

	// instance variables
	f32 v6;
	f32 v63;

	// block buffers (maxBlock rows)
	f32* bk7;
	f32* bk9;
	f32* bk15;
	f32* bk13;
	f32* bk27;
	f32* bk29;
	f32* bk31;
	f32* bk28;
	f32* bk30;
	f32* bk32;
	f32* bk64;
	f32* bk66;
	f32* bk72;
	f32* bk70;
	f32* bk85;
	f32* bk87;
	f32* bk89;
	f32* bk86;
	f32* bk88;
	f32* bk90;

	// delays
	f32* d0;
	f32* d1;
	f32* d2;
	f32* d3;
	f32* d4;
	f32* d5;
	f32* d6;
	f32* d7;

	u64 d0_mask;
	u64 d1_mask;
	u64 d2_mask;
	u64 d3_mask;
	u64 d4_mask;
	u64 d5_mask;
	u64 d6_mask;
	u64 d7_mask;
	// parameter groups: cached source versions
	u32* pgv1;
	u8 pg_first;

	// sizes that depend on the arguments, and each rounded up to 4
	i32 nd0, nd0p; // chans

} u_crossover_g;

static void u_crossover_g_release(u_crossover_g* p) {
	free(p->bin0);
	free(p->bin1);
	free(p->bout0);
	free(p->bout1);
	free(p->bk7);
	free(p->bk9);
	free(p->bk15);
	free(p->bk13);
	free(p->bk27);
	free(p->bk29);
	free(p->bk31);
	free(p->bk28);
	free(p->bk30);
	free(p->bk32);
	free(p->bk64);
	free(p->bk66);
	free(p->bk72);
	free(p->bk70);
	free(p->bk85);
	free(p->bk87);
	free(p->bk89);
	free(p->bk86);
	free(p->bk88);
	free(p->bk90);
	free(p->d0);
	free(p->d1);
	free(p->d2);
	free(p->d3);
	free(p->d4);
	free(p->d5);
	free(p->d6);
	free(p->d7);
	free(p->pgv1);
	free(p);
}

u_crossover_g* u_crossover_g_allocArgs(int32_t maxBlock, const int64_t* a) {
	u_crossover_g* p = (u_crossover_g*)calloc(1, sizeof(u_crossover_g));
	if (!p) return nullptr;
	p->funs = u_crossover_g_funs;
	p->nd0 = (i32)(a[0]); p->nd0p = (p->nd0 + 3) & ~3; // chans
	if (maxBlock < 1) maxBlock = 1;
	bool ok = true;
	ok &= (p->bin0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin1 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bout0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bout1 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk7 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk9 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk15 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk13 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk27 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk29 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk31 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk28 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk30 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk32 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk64 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk66 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk72 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk70 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk85 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk87 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk89 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk86 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk88 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk90 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->d0 = (decltype(p->d0))voice_calloc((size_t)(p->nd0p), sizeof(*p->d0))) != nullptr;
	ok &= (p->d1 = (decltype(p->d1))voice_calloc((size_t)(p->nd0p), sizeof(*p->d1))) != nullptr;
	ok &= (p->d2 = (decltype(p->d2))voice_calloc((size_t)(p->nd0p), sizeof(*p->d2))) != nullptr;
	ok &= (p->d3 = (decltype(p->d3))voice_calloc((size_t)(p->nd0p), sizeof(*p->d3))) != nullptr;
	ok &= (p->d4 = (decltype(p->d4))voice_calloc((size_t)(p->nd0p), sizeof(*p->d4))) != nullptr;
	ok &= (p->d5 = (decltype(p->d5))voice_calloc((size_t)(p->nd0p), sizeof(*p->d5))) != nullptr;
	ok &= (p->d6 = (decltype(p->d6))voice_calloc((size_t)(p->nd0p), sizeof(*p->d6))) != nullptr;
	ok &= (p->d7 = (decltype(p->d7))voice_calloc((size_t)(p->nd0p), sizeof(*p->d7))) != nullptr;
	ok &= (p->pgv1 = (decltype(p->pgv1))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv1))) != nullptr;
	if (!ok) { u_crossover_g_release(p); return nullptr; }
	return p;
}

u_crossover_g* u_crossover_g_alloc(int32_t maxBlock) {
	const int64_t a[1] = {1};
	return u_crossover_g_allocArgs(maxBlock, a);
}

tzpl_SErr u_crossover_g_free(u_crossover_g* p) {
	tzpl_SErr u_crossover_g_uninit(u_crossover_g* p);
	u_crossover_g_uninit(p);
	u_crossover_g_release(p);
	return tzpl_errNone;
}

static inline void u_crossover_g_gather(u_crossover_g* p, i32 from, i32 count) {
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, from, count, p->bin0);
	tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd0, p->nd0p, from, count, p->bin1);
}

static inline void u_crossover_g_scatter(u_crossover_g* p, i32 from, i32 count) {
	tzpl::dsp::blockToPort(p->bout0, p->nd0, p->nd0p, (f32* const*)p->outs[0].chans, from, count);
	tzpl::dsp::blockToPort(p->bout1, p->nd0, p->nd0p, (f32* const*)p->outs[1].chans, from, count);
}

tzpl_SErr u_crossover_g_init(u_crossover_g* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in0 = p->bin0; (void)in0;
	f32* in1 = p->bin1; (void)in1;

	// LOOP  0 [] Init 1
	f32 v4 = (f32)(p->sd); // 1 FanOut
	p->v6 = (6.2831855f * v4); // 2 Rate
	p->v63 = (6.2831855f * v4); // 21 Rate

	memset(p->pgv1, 0xff, sizeof(u32) * (size_t)p->nd0);
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_crossover_g_uninit(u_crossover_g* p) {
	return tzpl_errNone;
}

tzpl_SErr u_crossover_g_reset(u_crossover_g* p) {
	u_crossover_g_uninit(p);
	u_crossover_g_init(p);
	return tzpl_errNone;
}

void u_crossover_g_process(u_crossover_g* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	// parameter groups: 0 cached, 1 compute once, 2 every sample
	u8 pgd1 = 0;
	for (int c = 0; c < p->nd0; ++c) {
		bool k = p->ins[1].isConst[c];
		u32 v = p->ins[1].version[c];
		u8 d = !k ? 2 : (v != p->pgv1[c] ? 1 : 0);
		if (d > pgd1) pgd1 = d;
		p->pgv1[c] = k ? v : 0xffffffffu;
	}
	u8 pg0 = std::max<u8>({p->pg_first, pgd1});
	i32 pgS0 = pg0 == 2;
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, off, n, p->bin0);
	if (p->pg_first || pgd1) tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd0, p->nd0p, off, n, p->bin1);
	if (pg0 == 2) {
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv7 = p->bk7;
	f32* __restrict r_bv9 = p->bk9;
	f32* __restrict r_bv15 = p->bk15;
	f32* __restrict r_bv13 = p->bk13;
	f32* __restrict r_bv27 = p->bk27;
	f32* __restrict r_bv29 = p->bk29;
	f32* __restrict r_bv31 = p->bk31;
	f32* __restrict r_bv28 = p->bk28;
	f32* __restrict r_bv30 = p->bk30;
	f32* __restrict r_bv32 = p->bk32;
	f32* __restrict r_bv64 = p->bk64;
	f32* __restrict r_bv66 = p->bk66;
	f32* __restrict r_bv72 = p->bk72;
	f32* __restrict r_bv70 = p->bk70;
	f32* __restrict r_bv85 = p->bk85;
	f32* __restrict r_bv87 = p->bk87;
	f32* __restrict r_bv89 = p->bk89;
	f32* __restrict r_bv86 = p->bk86;
	f32* __restrict r_bv88 = p->bk88;
	f32* __restrict r_bv90 = p->bk90;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * p->nd0p;
		f32* bv7 = r_bv7 + (bi) * pgS0 * p->nd0p;
		f32* bv9 = r_bv9 + (bi) * pgS0 * p->nd0p;
		f32* bv15 = r_bv15 + (bi) * pgS0 * p->nd0p;
		f32* bv13 = r_bv13 + (bi) * pgS0 * p->nd0p;
		f32* bv27 = r_bv27 + (bi) * pgS0 * p->nd0p;
		f32* bv29 = r_bv29 + (bi) * pgS0 * p->nd0p;
		f32* bv31 = r_bv31 + (bi) * pgS0 * p->nd0p;
		f32* bv28 = r_bv28 + (bi) * pgS0 * p->nd0p;
		f32* bv30 = r_bv30 + (bi) * pgS0 * p->nd0p;
		f32* bv32 = r_bv32 + (bi) * pgS0 * p->nd0p;
		f32* bv64 = r_bv64 + (bi) * pgS0 * p->nd0p;
		f32* bv66 = r_bv66 + (bi) * pgS0 * p->nd0p;
		f32* bv72 = r_bv72 + (bi) * pgS0 * p->nd0p;
		f32* bv70 = r_bv70 + (bi) * pgS0 * p->nd0p;
		f32* bv85 = r_bv85 + (bi) * pgS0 * p->nd0p;
		f32* bv87 = r_bv87 + (bi) * pgS0 * p->nd0p;
		f32* bv89 = r_bv89 + (bi) * pgS0 * p->nd0p;
		f32* bv86 = r_bv86 + (bi) * pgS0 * p->nd0p;
		f32* bv88 = r_bv88 + (bi) * pgS0 * p->nd0p;
		f32* bv90 = r_bv90 + (bi) * pgS0 * p->nd0p;

		// LOOP  1 [0] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv7[i]) = ((f32x4)(p->v6) * *(f32x4*)(&in1[i])); // 4 Rate
			*(f32x4*)(&bv9[i]) = cos(*(f32x4*)(&bv7[i])); // 5 Rate
			*(f32x4*)(&bv15[i]) = ((f32x4)(1.0f) - *(f32x4*)(&bv9[i])); // 6 Rate
			*(f32x4*)(&bv13[i]) = ((sin(*(f32x4*)(&bv7[i])) * (f32x4)(1.4142135f)) * (f32x4)(0.5f)); // 7 Rate
			*(f32x4*)(&bv27[i]) = ((f32x4)(1.0f) / ((f32x4)(1.0f) + *(f32x4*)(&bv13[i]))); // 8 Rate
			*(f32x4*)(&bv29[i]) = (*(f32x4*)(&bv15[i]) * *(f32x4*)(&bv27[i])); // 9 Rate
			*(f32x4*)(&bv31[i]) = (((f32x4)(-2.0f) * *(f32x4*)(&bv9[i])) * *(f32x4*)(&bv27[i])); // 11 Rate
			*(f32x4*)(&bv28[i]) = ((*(f32x4*)(&bv15[i]) * (f32x4)(0.5f)) * *(f32x4*)(&bv27[i])); // 12 Rate
			*(f32x4*)(&bv30[i]) = ((*(f32x4*)(&bv15[i]) * (f32x4)(0.5f)) * *(f32x4*)(&bv27[i])); // 15 Rate
			*(f32x4*)(&bv32[i]) = (((f32x4)(1.0f) - *(f32x4*)(&bv13[i])) * *(f32x4*)(&bv27[i])); // 16 Rate
			*(f32x4*)(&bv64[i]) = ((f32x4)(p->v63) * *(f32x4*)(&in1[i])); // 22 Rate
			*(f32x4*)(&bv66[i]) = cos(*(f32x4*)(&bv64[i])); // 23 Rate
			*(f32x4*)(&bv72[i]) = ((f32x4)(1.0f) + *(f32x4*)(&bv66[i])); // 24 Rate
			*(f32x4*)(&bv70[i]) = ((sin(*(f32x4*)(&bv64[i])) * (f32x4)(1.4142135f)) * (f32x4)(0.5f)); // 25 Rate
			*(f32x4*)(&bv85[i]) = ((f32x4)(1.0f) / ((f32x4)(1.0f) + *(f32x4*)(&bv70[i]))); // 26 Rate
			*(f32x4*)(&bv87[i]) = (-*(f32x4*)(&bv72[i]) * *(f32x4*)(&bv85[i])); // 27 Rate
			*(f32x4*)(&bv89[i]) = (((f32x4)(-2.0f) * *(f32x4*)(&bv66[i])) * *(f32x4*)(&bv85[i])); // 28 Rate
			*(f32x4*)(&bv86[i]) = ((*(f32x4*)(&bv72[i]) * (f32x4)(0.5f)) * *(f32x4*)(&bv85[i])); // 29 Rate
			*(f32x4*)(&bv88[i]) = ((*(f32x4*)(&bv72[i]) * (f32x4)(0.5f)) * *(f32x4*)(&bv85[i])); // 32 Rate
			*(f32x4*)(&bv90[i]) = (((f32x4)(1.0f) - *(f32x4*)(&bv70[i])) * *(f32x4*)(&bv85[i])); // 33 Rate
		}

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv7 = p->bk7;
	f32* __restrict r_bv9 = p->bk9;
	f32* __restrict r_bv15 = p->bk15;
	f32* __restrict r_bv13 = p->bk13;
	f32* __restrict r_bv27 = p->bk27;
	f32* __restrict r_bv29 = p->bk29;
	f32* __restrict r_bv31 = p->bk31;
	f32* __restrict r_bv28 = p->bk28;
	f32* __restrict r_bv30 = p->bk30;
	f32* __restrict r_bv32 = p->bk32;
	f32* __restrict r_bv64 = p->bk64;
	f32* __restrict r_bv66 = p->bk66;
	f32* __restrict r_bv72 = p->bk72;
	f32* __restrict r_bv70 = p->bk70;
	f32* __restrict r_bv85 = p->bk85;
	f32* __restrict r_bv87 = p->bk87;
	f32* __restrict r_bv89 = p->bk89;
	f32* __restrict r_bv86 = p->bk86;
	f32* __restrict r_bv88 = p->bk88;
	f32* __restrict r_bv90 = p->bk90;
		f32* in1 = r_in1 + (bi) * p->nd0p;
		f32* bv7 = r_bv7 + (bi) * pgS0 * p->nd0p;
		f32* bv9 = r_bv9 + (bi) * pgS0 * p->nd0p;
		f32* bv15 = r_bv15 + (bi) * pgS0 * p->nd0p;
		f32* bv13 = r_bv13 + (bi) * pgS0 * p->nd0p;
		f32* bv27 = r_bv27 + (bi) * pgS0 * p->nd0p;
		f32* bv29 = r_bv29 + (bi) * pgS0 * p->nd0p;
		f32* bv31 = r_bv31 + (bi) * pgS0 * p->nd0p;
		f32* bv28 = r_bv28 + (bi) * pgS0 * p->nd0p;
		f32* bv30 = r_bv30 + (bi) * pgS0 * p->nd0p;
		f32* bv32 = r_bv32 + (bi) * pgS0 * p->nd0p;
		f32* bv64 = r_bv64 + (bi) * pgS0 * p->nd0p;
		f32* bv66 = r_bv66 + (bi) * pgS0 * p->nd0p;
		f32* bv72 = r_bv72 + (bi) * pgS0 * p->nd0p;
		f32* bv70 = r_bv70 + (bi) * pgS0 * p->nd0p;
		f32* bv85 = r_bv85 + (bi) * pgS0 * p->nd0p;
		f32* bv87 = r_bv87 + (bi) * pgS0 * p->nd0p;
		f32* bv89 = r_bv89 + (bi) * pgS0 * p->nd0p;
		f32* bv86 = r_bv86 + (bi) * pgS0 * p->nd0p;
		f32* bv88 = r_bv88 + (bi) * pgS0 * p->nd0p;
		f32* bv90 = r_bv90 + (bi) * pgS0 * p->nd0p;

		// LOOP  1 [0] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv7[i]) = ((f32x4)(p->v6) * *(f32x4*)(&in1[i])); // 4 Rate
			*(f32x4*)(&bv9[i]) = cos(*(f32x4*)(&bv7[i])); // 5 Rate
			*(f32x4*)(&bv15[i]) = ((f32x4)(1.0f) - *(f32x4*)(&bv9[i])); // 6 Rate
			*(f32x4*)(&bv13[i]) = ((sin(*(f32x4*)(&bv7[i])) * (f32x4)(1.4142135f)) * (f32x4)(0.5f)); // 7 Rate
			*(f32x4*)(&bv27[i]) = ((f32x4)(1.0f) / ((f32x4)(1.0f) + *(f32x4*)(&bv13[i]))); // 8 Rate
			*(f32x4*)(&bv29[i]) = (*(f32x4*)(&bv15[i]) * *(f32x4*)(&bv27[i])); // 9 Rate
			*(f32x4*)(&bv31[i]) = (((f32x4)(-2.0f) * *(f32x4*)(&bv9[i])) * *(f32x4*)(&bv27[i])); // 11 Rate
			*(f32x4*)(&bv28[i]) = ((*(f32x4*)(&bv15[i]) * (f32x4)(0.5f)) * *(f32x4*)(&bv27[i])); // 12 Rate
			*(f32x4*)(&bv30[i]) = ((*(f32x4*)(&bv15[i]) * (f32x4)(0.5f)) * *(f32x4*)(&bv27[i])); // 15 Rate
			*(f32x4*)(&bv32[i]) = (((f32x4)(1.0f) - *(f32x4*)(&bv13[i])) * *(f32x4*)(&bv27[i])); // 16 Rate
			*(f32x4*)(&bv64[i]) = ((f32x4)(p->v63) * *(f32x4*)(&in1[i])); // 22 Rate
			*(f32x4*)(&bv66[i]) = cos(*(f32x4*)(&bv64[i])); // 23 Rate
			*(f32x4*)(&bv72[i]) = ((f32x4)(1.0f) + *(f32x4*)(&bv66[i])); // 24 Rate
			*(f32x4*)(&bv70[i]) = ((sin(*(f32x4*)(&bv64[i])) * (f32x4)(1.4142135f)) * (f32x4)(0.5f)); // 25 Rate
			*(f32x4*)(&bv85[i]) = ((f32x4)(1.0f) / ((f32x4)(1.0f) + *(f32x4*)(&bv70[i]))); // 26 Rate
			*(f32x4*)(&bv87[i]) = (-*(f32x4*)(&bv72[i]) * *(f32x4*)(&bv85[i])); // 27 Rate
			*(f32x4*)(&bv89[i]) = (((f32x4)(-2.0f) * *(f32x4*)(&bv66[i])) * *(f32x4*)(&bv85[i])); // 28 Rate
			*(f32x4*)(&bv86[i]) = ((*(f32x4*)(&bv72[i]) * (f32x4)(0.5f)) * *(f32x4*)(&bv85[i])); // 29 Rate
			*(f32x4*)(&bv88[i]) = ((*(f32x4*)(&bv72[i]) * (f32x4)(0.5f)) * *(f32x4*)(&bv85[i])); // 32 Rate
			*(f32x4*)(&bv90[i]) = (((f32x4)(1.0f) - *(f32x4*)(&bv70[i])) * *(f32x4*)(&bv85[i])); // 33 Rate
		}

	}
	{
	f32* __restrict r_in0 = p->bin0;
	f32* __restrict r_out0 = p->bout0;
	f32* __restrict r_out1 = p->bout1;
	f32* __restrict r_bv29 = p->bk29;
	f32* __restrict r_bv31 = p->bk31;
	f32* __restrict r_bv28 = p->bk28;
	f32* __restrict r_bv30 = p->bk30;
	f32* __restrict r_bv32 = p->bk32;
	f32* __restrict r_bv87 = p->bk87;
	f32* __restrict r_bv89 = p->bk89;
	f32* __restrict r_bv86 = p->bk86;
	f32* __restrict r_bv88 = p->bk88;
	f32* __restrict r_bv90 = p->bk90;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * p->nd0p;
		f32* out0 = r_out0 + (bi) * p->nd0p;
		f32* out1 = r_out1 + (bi) * p->nd0p;
		f32* bv29 = r_bv29 + (bi) * pgS0 * p->nd0p;
		f32* bv31 = r_bv31 + (bi) * pgS0 * p->nd0p;
		f32* bv28 = r_bv28 + (bi) * pgS0 * p->nd0p;
		f32* bv30 = r_bv30 + (bi) * pgS0 * p->nd0p;
		f32* bv32 = r_bv32 + (bi) * pgS0 * p->nd0p;
		f32* bv87 = r_bv87 + (bi) * pgS0 * p->nd0p;
		f32* bv89 = r_bv89 + (bi) * pgS0 * p->nd0p;
		f32* bv86 = r_bv86 + (bi) * pgS0 * p->nd0p;
		f32* bv88 = r_bv88 + (bi) * pgS0 * p->nd0p;
		f32* bv90 = r_bv90 + (bi) * pgS0 * p->nd0p;

		// LOOP  2 [1] Audio chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			f32x4 v35 = ((*(f32x4*)(&bv28[i]) * *(f32x4*)(&in0[i])) + *(f32x4*)(&p->d0[i])); // 13 FanOut
			*(f32x4*)(&p->d0[i]) = (((*(f32x4*)(&bv29[i]) * *(f32x4*)(&in0[i])) - (*(f32x4*)(&bv31[i]) * v35)) + *(f32x4*)(&p->d1[i])); // 14 DelayWrite
			*(f32x4*)(&p->d1[i]) = ((*(f32x4*)(&bv30[i]) * *(f32x4*)(&in0[i])) - (*(f32x4*)(&bv32[i]) * v35)); // 17 DelayWrite
			f32x4 v48 = ((*(f32x4*)(&bv28[i]) * v35) + *(f32x4*)(&p->d2[i])); // 18 FanOut
			*(f32x4*)(&p->d2[i]) = (((*(f32x4*)(&bv29[i]) * v35) - (*(f32x4*)(&bv31[i]) * v48)) + *(f32x4*)(&p->d3[i])); // 19 DelayWrite
			*(f32x4*)(&p->d3[i]) = ((*(f32x4*)(&bv30[i]) * v35) - (*(f32x4*)(&bv32[i]) * v48)); // 20 DelayWrite
			f32x4 v93 = ((*(f32x4*)(&bv86[i]) * *(f32x4*)(&in0[i])) + *(f32x4*)(&p->d4[i])); // 30 FanOut
			*(f32x4*)(&p->d4[i]) = (((*(f32x4*)(&bv87[i]) * *(f32x4*)(&in0[i])) - (*(f32x4*)(&bv89[i]) * v93)) + *(f32x4*)(&p->d5[i])); // 31 DelayWrite
			*(f32x4*)(&p->d5[i]) = ((*(f32x4*)(&bv88[i]) * *(f32x4*)(&in0[i])) - (*(f32x4*)(&bv90[i]) * v93)); // 34 DelayWrite
			f32x4 v106 = ((*(f32x4*)(&bv86[i]) * v93) + *(f32x4*)(&p->d6[i])); // 35 FanOut
			*(f32x4*)(&p->d6[i]) = (((*(f32x4*)(&bv87[i]) * v93) - (*(f32x4*)(&bv89[i]) * v106)) + *(f32x4*)(&p->d7[i])); // 36 DelayWrite
			*(f32x4*)(&p->d7[i]) = ((*(f32x4*)(&bv88[i]) * v93) - (*(f32x4*)(&bv90[i]) * v106)); // 37 DelayWrite
			*(f32x4*)&out0[i] = v48; // 38 Sink outlet
			*(f32x4*)&out1[i] = v106; // 39 Sink outlet
		}

	}
	}
	u_crossover_g_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_crossover_g_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_crossover_g_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_crossover_g_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_crossover_g_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_crossover_g_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_crossover_g_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_crossover_g_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_crossover_g";
	def.funs = u_crossover_g_funs;
	def.num_ins = 2;
	def.num_outs = 2;
	static tzpl_PortDef ins[] = {
		{"in", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"freq", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {10.0, 20000.0, 1000.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"lo", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"hi", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}


static tzpl_SErr u_crossover_g_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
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
	outs[0].dims[0] = (uint32_t)(1);
	outs[0].dims[1] = (uint32_t)(1);
	outs[0].dims[2] = (uint32_t)(1);
	outs[0].dims[3] = (uint32_t)(a[0]);
	outs[0].rank = 1;
	if (a[0] > 65536) return tzpl_errResourceLimit;
	outs[1].dims[0] = (uint32_t)(1);
	outs[1].dims[1] = (uint32_t)(1);
	outs[1].dims[2] = (uint32_t)(1);
	outs[1].dims[3] = (uint32_t)(a[0]);
	outs[1].rank = 1;
	return tzpl_errNone;
}

tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = { {"chans", 1} };
	tzpl_ArgDefList list = {1, args, u_crossover_g_shapes, (tzpl_SynthData* (*)(int32_t, const int64_t*))u_crossover_g_allocArgs};
	return list;
}



} // namespace tzplv_u_crossover_g

namespace {
struct u_crossover_Variants {
	tzpl_SynthDef defs[2];
	u_crossover_Variants() {
		defs[0] = tzplv_u_crossover_0::load();
		defs[1] = tzplv_u_crossover_1::load();
	}
};
u_crossover_Variants const& u_crossover_variants() { static u_crossover_Variants v; return v; }
const int64_t u_crossover_variantArgs[2][1] = {
	{1},
	{2},
};
int u_crossover_findVariant(const int64_t* a) {
	for (int k = 0; k < 2; ++k) {
		bool same = true;
		for (int i = 0; i < 1; ++i) same = same && a[i] == u_crossover_variantArgs[k][i];
		if (same) return k;
	}
	return -1;
}
} // namespace

static tzpl_SErr u_crossover_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
	return tzplv_u_crossover_g::loadArgDefs().shapes(a, ins, outs);
}

static tzpl_SynthData* u_crossover_allocArgs(int32_t maxBlock, const int64_t* a) {
	int k = u_crossover_findVariant(a);
	if (k < 0) return tzplv_u_crossover_g::loadArgDefs().alloc(maxBlock, a);
	tzpl_SynthDef const& d = u_crossover_variants().defs[k];
	tzpl_SynthData* p = d.funs.alloc(maxBlock);
	if (p) p->funs = d.funs;
	return p;
}

static tzpl_SynthDef load() {
	tzpl_SynthDef def = u_crossover_variants().defs[0];
	def.name = "u_crossover";
	return def;
}

static tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = {
		{"chans", 1},
	};
	tzpl_ArgDefList list = {1, args, u_crossover_shapes, u_crossover_allocArgs};
	return list;
}

extern "C" const tzpl_StaticPlugin tzplp_u_crossover = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	loadArgDefs,
};
