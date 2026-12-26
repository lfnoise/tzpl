
#include "tzpl_plugin_abi.h"
#include "tzpl_matrix_transform.hpp"
#include "tzpl_random.hpp"
#include "tzpl_delay_interp.hpp"
#include "tzpl_dsp/scan.hpp"
#include "tzpl_dsp/state_space.hpp"
#include "tzpl_dsp/vec_types.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <array>

using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_fxDistortion_funs;

typedef struct u_fxDistortion {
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
	f32 v32;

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
	f32* bk33;
	f32* bk35;
	f32* bk41;
	f32* bk39;
	f32* bk53;
	f32* bk55;
	f32* bk57;
	f32* bk54;
	f32* bk56;
	f32* bk58;
	f32* bk23;
	f32* bt18;
	f32* bt61;
	f32* bt25;

	// delays
	f32 d0[2];
	f32 d1[2];
	f32 d2[2];
	f32 d3[2];

	u64 d0_mask;
	u64 d1_mask;
	u64 d2_mask;
	u64 d3_mask;
	// parameter groups: cached source versions
	u32 pgv2[1];
	u32 pgv1[1];
	u32 pgv3[1];
	u8 pg_first;

} u_fxDistortion;

u_fxDistortion* u_fxDistortion_alloc(int32_t maxBlock) {
	u_fxDistortion* p = (u_fxDistortion*)calloc(1, sizeof(u_fxDistortion));
	p->funs = u_fxDistortion_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bk33 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk35 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk41 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk39 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk53 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk55 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk57 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk54 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk56 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk58 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk23 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt18 = (f32*)calloc((size_t)maxBlock * 2, sizeof(f32));
	p->bt25 = (f32*)calloc((size_t)maxBlock * 2, sizeof(f32));
	p->rc0_x = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_a = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_b = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_w = (f32*)calloc((size_t)maxBlock * 1 + 1, sizeof(f32));
	p->rc1_x = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc1_a = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc1_b = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc1_w = (f32*)calloc((size_t)maxBlock * 1 + 1, sizeof(f32));
	p->bt61 = p->bt18;
	return p;
}

tzpl_SErr u_fxDistortion_free(u_fxDistortion* p) {
	tzpl_SErr u_fxDistortion_uninit(u_fxDistortion* p);
	u_fxDistortion_uninit(p);
	free(p->bk33);
	free(p->bk35);
	free(p->bk41);
	free(p->bk39);
	free(p->bk53);
	free(p->bk55);
	free(p->bk57);
	free(p->bk54);
	free(p->bk56);
	free(p->bk58);
	free(p->bk23);
	free(p->bt18);
	free(p->bt25);
	free(p->rc0_x);
	free(p->rc0_a);
	free(p->rc0_b);
	free(p->rc0_w);
	free(p->rc1_x);
	free(p->rc1_a);
	free(p->rc1_b);
	free(p->rc1_w);
	free(p);
	return tzpl_errNone;
}

static inline void u_fxDistortion_gather(u_fxDistortion* p, i32 from, i32 count) {
}

static inline void u_fxDistortion_scatter(u_fxDistortion* p, i32 from, i32 count) {
}

tzpl_SErr u_fxDistortion_init(u_fxDistortion* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;
	static f32 z2[1] = {}; f32* in2 = z2; (void)in2;
	static f32 z3[1] = {}; f32* in3 = z3; (void)in3;

	// LOOP  1 [] Init 1
	p->v32 = (3141.5928f * (f32)(p->sd)); // 5 Rate

	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	memset(p->pgv3, 0xff, sizeof(p->pgv3));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_fxDistortion_uninit(u_fxDistortion* p) {
	return tzpl_errNone;
}

tzpl_SErr u_fxDistortion_reset(u_fxDistortion* p) {
	u_fxDistortion_uninit(p);
	u_fxDistortion_init(p);
	return tzpl_errNone;
}

void u_fxDistortion_process(u_fxDistortion* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	// parameter groups: 0 cached, 1 compute once, 2 every sample
	u8 pgd2 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[2].isConst[c];
		u32 v = p->ins[2].version[c];
		u8 d = !k ? 2 : (v != p->pgv2[c] ? 1 : 0);
		if (d > pgd2) pgd2 = d;
		p->pgv2[c] = k ? v : 0xffffffffu;
	}
	u8 pgd1 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[1].isConst[c];
		u32 v = p->ins[1].version[c];
		u8 d = !k ? 2 : (v != p->pgv1[c] ? 1 : 0);
		if (d > pgd1) pgd1 = d;
		p->pgv1[c] = k ? v : 0xffffffffu;
	}
	u8 pgd3 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[3].isConst[c];
		u32 v = p->ins[3].version[c];
		u8 d = !k ? 2 : (v != p->pgv3[c] ? 1 : 0);
		if (d > pgd3) pgd3 = d;
		p->pgv3[c] = k ? v : 0xffffffffu;
	}
	u8 pg0 = std::max<u8>({p->pg_first, pgd2});
	u8 pg1 = std::max<u8>({p->pg_first, pgd1});
	u8 pg2 = std::max<u8>({p->pg_first, pgd3});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	i32 pgS2 = pg2 == 2;
	if (pg0 == 2) {
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_bv33 = p->bk33;
	f32* __restrict r_bv35 = p->bk35;
	f32* __restrict r_bv41 = p->bk41;
	f32* __restrict r_bv39 = p->bk39;
	f32* __restrict r_bv53 = p->bk53;
	f32* __restrict r_bv55 = p->bk55;
	f32* __restrict r_bv57 = p->bk57;
	f32* __restrict r_bv54 = p->bk54;
	f32* __restrict r_bv56 = p->bk56;
	f32* __restrict r_bv58 = p->bk58;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in2 = r_in2 + (bi) * 1;
		f32& bv33 = r_bv33[(bi) * pgS0];
		f32& bv35 = r_bv35[(bi) * pgS0];
		f32& bv41 = r_bv41[(bi) * pgS0];
		f32& bv39 = r_bv39[(bi) * pgS0];
		f32& bv53 = r_bv53[(bi) * pgS0];
		f32& bv55 = r_bv55[(bi) * pgS0];
		f32& bv57 = r_bv57[(bi) * pgS0];
		f32& bv54 = r_bv54[(bi) * pgS0];
		f32& bv56 = r_bv56[(bi) * pgS0];
		f32& bv58 = r_bv58[(bi) * pgS0];

		// LOOP  2 [1] Block 1
		bv33 = (p->v32 * std::pow(16.0f, std::min(std::max(in2[0], 0.0f), 1.0f))); // 7 Rate
		bv35 = std::cos(bv33); // 8 Rate
		bv41 = (1.0f - bv35); // 9 Rate
		bv39 = ((std::sin(bv33) * 1.4142135f) * 0.5f); // 10 Rate
		bv53 = (1.0f / (1.0f + bv39)); // 11 Rate
		bv55 = (bv41 * bv53); // 12 Rate
		bv57 = ((-2.0f * bv35) * bv53); // 16 Rate
		bv54 = ((bv41 * 0.5f) * bv53); // 17 Rate
		bv56 = ((bv41 * 0.5f) * bv53); // 20 Rate
		bv58 = ((1.0f - bv39) * bv53); // 21 Rate

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_bv33 = p->bk33;
	f32* __restrict r_bv35 = p->bk35;
	f32* __restrict r_bv41 = p->bk41;
	f32* __restrict r_bv39 = p->bk39;
	f32* __restrict r_bv53 = p->bk53;
	f32* __restrict r_bv55 = p->bk55;
	f32* __restrict r_bv57 = p->bk57;
	f32* __restrict r_bv54 = p->bk54;
	f32* __restrict r_bv56 = p->bk56;
	f32* __restrict r_bv58 = p->bk58;
		f32* in2 = r_in2 + (bi) * 1;
		f32& bv33 = r_bv33[(bi) * pgS0];
		f32& bv35 = r_bv35[(bi) * pgS0];
		f32& bv41 = r_bv41[(bi) * pgS0];
		f32& bv39 = r_bv39[(bi) * pgS0];
		f32& bv53 = r_bv53[(bi) * pgS0];
		f32& bv55 = r_bv55[(bi) * pgS0];
		f32& bv57 = r_bv57[(bi) * pgS0];
		f32& bv54 = r_bv54[(bi) * pgS0];
		f32& bv56 = r_bv56[(bi) * pgS0];
		f32& bv58 = r_bv58[(bi) * pgS0];

		// LOOP  2 [1] Block 1
		bv33 = (p->v32 * std::pow(16.0f, std::min(std::max(in2[0], 0.0f), 1.0f))); // 7 Rate
		bv35 = std::cos(bv33); // 8 Rate
		bv41 = (1.0f - bv35); // 9 Rate
		bv39 = ((std::sin(bv33) * 1.4142135f) * 0.5f); // 10 Rate
		bv53 = (1.0f / (1.0f + bv39)); // 11 Rate
		bv55 = (bv41 * bv53); // 12 Rate
		bv57 = ((-2.0f * bv35) * bv53); // 16 Rate
		bv54 = ((bv41 * 0.5f) * bv53); // 17 Rate
		bv56 = ((bv41 * 0.5f) * bv53); // 20 Rate
		bv58 = ((1.0f - bv39) * bv53); // 21 Rate

	}
	if (pg1 == 2) {
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv23 = p->bk23;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv23 = r_bv23[(bi) * pgS1];

		// LOOP  3 [] Block 1
		bv23 = std::pow(10.0f, (0.05f * in1[0])); // 14 Rate

		}
	} else if (pg1 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv23 = p->bk23;
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv23 = r_bv23[(bi) * pgS1];

		// LOOP  3 [] Block 1
		bv23 = std::pow(10.0f, (0.05f * in1[0])); // 14 Rate

	}
	{ // recurrence 0: block state space (2 states, 1 in, 1 out, 2 chans)
	if (false) {
	{
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* __restrict r_v18 = p->bt18;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* v18 = r_v18 + (bi);

		// LOOP  0 [] Audio 2
		for (usize i = 0; i < 2; ++i) {
			v18[(i) * mb] = ((r_in0[i][bi] - p->d0[i]) + (0.995f * p->d1[i])); // 3 FanOut
			p->d0[i] = r_in0[i][bi]; // 2
			p->d1[i] = v18[(i) * mb]; // 4
		}

	}
	}
	} else {
	{
		i32 bi = off;
		bool rebuild = !p->ssv0;
		for (int c = 0; c < 2; ++c) {
			auto step = [&](auto* s, auto const* x, auto* y) {
			using W = std::remove_pointer_t<decltype(s)>;
			(void)x;
			W n0 = W(((x[0] - s[1]) + ((0.995f) * s[0])));
			W n1 = W(x[0]);
			y[0] = W(((x[0] - s[1]) + ((0.995f) * s[0])));
			s[0] = n0;
			s[1] = n1;
			};
			if (rebuild) p->ss0[c] = tzpl::dsp::BlockStateSpaceIO<f32, 2, 1, 1>::build(step);
			f32 s[2] = {p->d1[c], p->d0[c]};
			f32 const* xin[1] = {(f32*)p->ins[0].chans[c] + off};
			int xinc[1] = {1};
			f32* yout[1] = {p->bt18 + c * mb + off};
			int yinc[1] = {1};
			tzpl::dsp::runStateSpaceIO(p->ss0[c], step, s, xin, xinc, yout, yinc, n);
			p->d1[c] = s[0];
			p->d0[c] = s[1];
		}
		p->ssv0 = 1;
	}
	}
	}
	{
	f32* __restrict r_bv23 = p->bk23;
	f32* __restrict r_v18 = p->bt18;
	f32* __restrict r_v25 = p->bt25;
	i32 bi = off;
	for (; bi + 4 <= off + n; bi += 4) {
		f32& bv23 = r_bv23[(bi) * pgS1];
		f32* v18 = r_v18 + (bi);
		f32* v25 = r_v25 + (bi);

		// LOOP  4 [0 3] Audio 2
		for (usize i = 0; i < 2; ++i) {
			*(f32x4u*)&v25[(i) * mb] = tanh((*(f32x4u*)(&v18[(i) * mb]) * (pgS1 ? *(f32x4u*)(&bv23) : (f32x4)(bv23)))); // 15 FanOut
		}

	}
	for (; bi < off + n; ++bi) {
		f32& bv23 = r_bv23[(bi) * pgS1];
		f32* v18 = r_v18 + (bi);
		f32* v25 = r_v25 + (bi);

		// LOOP  4 [0 3] Audio 2
		for (usize i = 0; i < 2; ++i) {
			v25[(i) * mb] = std::tanh((v18[(i) * mb] * bv23)); // 15 FanOut
		}

	}
	}
	{ // recurrence 1: block state space (2 states, 1 in, 1 out, 2 chans)
	if (pgS0) {
	{
	f32* __restrict r_bv55 = p->bk55;
	f32* __restrict r_bv57 = p->bk57;
	f32* __restrict r_bv54 = p->bk54;
	f32* __restrict r_bv56 = p->bk56;
	f32* __restrict r_bv58 = p->bk58;
	f32* __restrict r_v61 = p->bt61;
	f32* __restrict r_v25 = p->bt25;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32& bv55 = r_bv55[(bi) * pgS0];
		f32& bv57 = r_bv57[(bi) * pgS0];
		f32& bv54 = r_bv54[(bi) * pgS0];
		f32& bv56 = r_bv56[(bi) * pgS0];
		f32& bv58 = r_bv58[(bi) * pgS0];
		f32* v61 = r_v61 + (bi);
		f32* v25 = r_v25 + (bi);

		// LOOP  5 [2 4] Audio 2
		for (usize i = 0; i < 2; ++i) {
			v61[(i) * mb] = ((bv54 * v25[(i) * mb]) + p->d2[i]); // 18 FanOut
			p->d2[i] = (((bv55 * v25[(i) * mb]) - (bv57 * v61[(i) * mb])) + p->d3[i]); // 19
			p->d3[i] = ((bv56 * v25[(i) * mb]) - (bv58 * v61[(i) * mb])); // 22
		}

	}
	}
	} else {
	{
	f32* __restrict r_bv55 = p->bk55;
	f32* __restrict r_bv57 = p->bk57;
	f32* __restrict r_bv54 = p->bk54;
	f32* __restrict r_bv56 = p->bk56;
	f32* __restrict r_bv58 = p->bk58;
		i32 bi = off;
		f32& bv55 = r_bv55[(bi) * pgS0];
		f32& bv57 = r_bv57[(bi) * pgS0];
		f32& bv54 = r_bv54[(bi) * pgS0];
		f32& bv56 = r_bv56[(bi) * pgS0];
		f32& bv58 = r_bv58[(bi) * pgS0];
		bool rebuild = !p->ssv1 || pg0 == 1;
		for (int c = 0; c < 2; ++c) {
			auto step = [&](auto* s, auto const* x, auto* y) {
			using W = std::remove_pointer_t<decltype(s)>;
			(void)x;
			W n0 = W(((((bv55) * x[0]) - ((bv57) * (((bv54) * x[0]) + s[0]))) + s[1]));
			W n1 = W((((bv56) * x[0]) - ((bv58) * (((bv54) * x[0]) + s[0]))));
			y[0] = W((((bv54) * x[0]) + s[0]));
			s[0] = n0;
			s[1] = n1;
			};
			if (rebuild) p->ss1[c] = tzpl::dsp::BlockStateSpaceIO<f32, 2, 1, 1>::build(step);
			f32 s[2] = {p->d2[c], p->d3[c]};
			f32 const* xin[1] = {p->bt25 + c * mb + off};
			int xinc[1] = {1};
			f32* yout[1] = {p->bt61 + c * mb + off};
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
	f32* __restrict r_in3 = (f32*)p->ins[3].chans[0];
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f32* __restrict r_v61 = p->bt61;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in3 = r_in3 + (bi) * 1;
		f32* v61 = r_v61 + (bi);

		// LOOP  7 [5 6] Audio 2
		for (usize i = 0; i < 2; ++i) {
			r_out0[i][bi] = (v61[(i) * mb] * in3[0]); // 24 Sink outlet
		}

	}
	}
	u_fxDistortion_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_fxDistortion_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_fxDistortion_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_fxDistortion_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_fxDistortion_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_fxDistortion_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_fxDistortion_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_fxDistortion_process,
};

static tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_fxDistortion";
	def.funs = u_fxDistortion_funs;
	def.num_ins = 4;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"in", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"drive", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 40.0, 18.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"tone", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.5, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"level", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.5, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}


static tzpl_TagList loadTags() {
	static const char* tags[] = {"fx"};
	tzpl_TagList list;
	list.num_tags = 1;
	list.tags = tags;
	return list;
}


extern "C" const tzpl_StaticPlugin tzplp_u_fxDistortion = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	loadTags,
	nullptr,
	nullptr,
};
