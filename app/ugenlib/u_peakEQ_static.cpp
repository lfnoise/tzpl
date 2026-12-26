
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

// ---- variant 0: u_peakEQ(1)
namespace tzplv_u_peakEQ_0 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_peakEQ_v0_funs;

typedef struct u_peakEQ_v0 {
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
	f32 v11;

	// block buffers (maxBlock rows)
	f32* rc0_x;
	f32* rc0_a;
	f32* rc0_b;
	f32* rc0_w;
	tzpl::dsp::BlockStateSpaceIO<f32, 2, 1, 1> ss0[1];
	u8 ssv0;
	f32* bk12;
	f32* bk13;
	f32* bk20;
	f32* bk6;
	f32* bk29;
	f32* bk36;
	f32* bk38;
	f32* bk23;
	f32* bk37;
	f32* bk39;
	f32* bk41;
	f32* bt44;

	// delays
	f32 d0;
	f32 d1;

	u64 d0_mask;
	u64 d1_mask;
	// parameter groups: cached source versions
	u32 pgv1[1];
	u32 pgv3[1];
	u32 pgv2[1];
	u8 pg_first;

} u_peakEQ_v0;

u_peakEQ_v0* u_peakEQ_v0_alloc(int32_t maxBlock) {
	u_peakEQ_v0* p = (u_peakEQ_v0*)calloc(1, sizeof(u_peakEQ_v0));
	p->funs = u_peakEQ_v0_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bk12 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk13 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk20 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk6 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk29 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk36 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk38 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk23 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk37 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk39 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk41 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt44 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_x = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_a = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_b = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_w = (f32*)calloc((size_t)maxBlock * 1 + 1, sizeof(f32));
	return p;
}

tzpl_SErr u_peakEQ_v0_free(u_peakEQ_v0* p) {
	tzpl_SErr u_peakEQ_v0_uninit(u_peakEQ_v0* p);
	u_peakEQ_v0_uninit(p);
	free(p->bk12);
	free(p->bk13);
	free(p->bk20);
	free(p->bk6);
	free(p->bk29);
	free(p->bk36);
	free(p->bk38);
	free(p->bk23);
	free(p->bk37);
	free(p->bk39);
	free(p->bk41);
	free(p->bt44);
	free(p->rc0_x);
	free(p->rc0_a);
	free(p->rc0_b);
	free(p->rc0_w);
	free(p);
	return tzpl_errNone;
}

static inline void u_peakEQ_v0_gather(u_peakEQ_v0* p, i32 from, i32 count) {
}

static inline void u_peakEQ_v0_scatter(u_peakEQ_v0* p, i32 from, i32 count) {
}

tzpl_SErr u_peakEQ_v0_init(u_peakEQ_v0* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z0[1] = {}; f32* in0 = z0; (void)in0;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;
	static f32 z2[1] = {}; f32* in2 = z2; (void)in2;
	static f32 z3[1] = {}; f32* in3 = z3; (void)in3;

	// LOOP  0 [] Init 1
	p->v11 = (6.2831855f * (f32)(p->sd)); // 1 Rate

	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	memset(p->pgv3, 0xff, sizeof(p->pgv3));
	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_peakEQ_v0_uninit(u_peakEQ_v0* p) {
	return tzpl_errNone;
}

tzpl_SErr u_peakEQ_v0_reset(u_peakEQ_v0* p) {
	u_peakEQ_v0_uninit(p);
	u_peakEQ_v0_init(p);
	return tzpl_errNone;
}

void u_peakEQ_v0_process(u_peakEQ_v0* p, i32 off, i32 n) {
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
	u8 pgd3 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[3].isConst[c];
		u32 v = p->ins[3].version[c];
		u8 d = !k ? 2 : (v != p->pgv3[c] ? 1 : 0);
		if (d > pgd3) pgd3 = d;
		p->pgv3[c] = k ? v : 0xffffffffu;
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
	u8 pg1 = std::max<u8>({p->pg_first, pgd3});
	u8 pg2 = std::max<u8>({p->pg_first, pgd3, pgd1});
	u8 pg3 = std::max<u8>({p->pg_first, pgd2});
	u8 pg4 = std::max<u8>({p->pg_first, pgd1, pgd3, pgd2});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	i32 pgS2 = pg2 == 2;
	i32 pgS3 = pg3 == 2;
	i32 pgS4 = pg4 == 2;
	if (pg0 == 2) {
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv12 = p->bk12;
	f32* __restrict r_bv13 = p->bk13;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv12 = r_bv12[(bi) * pgS0];
		f32& bv13 = r_bv13[(bi) * pgS0];

		// LOOP  1 [0] Block 1
		bv12 = (p->v11 * in1[0]); // 3 Rate
		bv13 = std::sin(bv12); // 4 Rate

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv12 = p->bk12;
	f32* __restrict r_bv13 = p->bk13;
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv12 = r_bv12[(bi) * pgS0];
		f32& bv13 = r_bv13[(bi) * pgS0];

		// LOOP  1 [0] Block 1
		bv12 = (p->v11 * in1[0]); // 3 Rate
		bv13 = std::sin(bv12); // 4 Rate

	}
	if (pg2 == 2) {
	f32* __restrict r_in3 = (f32*)p->ins[3].chans[0];
	f32* __restrict r_bv12 = p->bk12;
	f32* __restrict r_bv13 = p->bk13;
	f32* __restrict r_bv20 = p->bk20;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in3 = r_in3 + (bi) * 1;
		f32& bv12 = r_bv12[(bi) * pgS0];
		f32& bv13 = r_bv13[(bi) * pgS0];
		f32& bv20 = r_bv20[(bi) * pgS2];

		// LOOP  3 [1 2] Block 1
		bv20 = (bv13 * std::sinh((((0.3465736f * in3[0]) * bv12) / bv13))); // 6 Rate

		}
	} else if (pg2 == 1) {
		i32 bi = off;
	f32* __restrict r_in3 = (f32*)p->ins[3].chans[0];
	f32* __restrict r_bv12 = p->bk12;
	f32* __restrict r_bv13 = p->bk13;
	f32* __restrict r_bv20 = p->bk20;
		f32* in3 = r_in3 + (bi) * 1;
		f32& bv12 = r_bv12[(bi) * pgS0];
		f32& bv13 = r_bv13[(bi) * pgS0];
		f32& bv20 = r_bv20[(bi) * pgS2];

		// LOOP  3 [1 2] Block 1
		bv20 = (bv13 * std::sinh((((0.3465736f * in3[0]) * bv12) / bv13))); // 6 Rate

	}
	if (pg3 == 2) {
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_bv6 = p->bk6;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in2 = r_in2 + (bi) * 1;
		f32& bv6 = r_bv6[(bi) * pgS3];

		// LOOP  4 [] Block 1
		bv6 = tzpl_exp10((in2[0] * 0.025f)); // 8 Rate

		}
	} else if (pg3 == 1) {
		i32 bi = off;
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_bv6 = p->bk6;
		f32* in2 = r_in2 + (bi) * 1;
		f32& bv6 = r_bv6[(bi) * pgS3];

		// LOOP  4 [] Block 1
		bv6 = tzpl_exp10((in2[0] * 0.025f)); // 8 Rate

	}
	if (pg4 == 2) {
	f32* __restrict r_bv12 = p->bk12;
	f32* __restrict r_bv20 = p->bk20;
	f32* __restrict r_bv6 = p->bk6;
	f32* __restrict r_bv29 = p->bk29;
	f32* __restrict r_bv36 = p->bk36;
	f32* __restrict r_bv38 = p->bk38;
	f32* __restrict r_bv23 = p->bk23;
	f32* __restrict r_bv37 = p->bk37;
	f32* __restrict r_bv39 = p->bk39;
	f32* __restrict r_bv41 = p->bk41;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32& bv12 = r_bv12[(bi) * pgS0];
		f32& bv20 = r_bv20[(bi) * pgS2];
		f32& bv6 = r_bv6[(bi) * pgS3];
		f32& bv29 = r_bv29[(bi) * pgS4];
		f32& bv36 = r_bv36[(bi) * pgS4];
		f32& bv38 = r_bv38[(bi) * pgS4];
		f32& bv23 = r_bv23[(bi) * pgS4];
		f32& bv37 = r_bv37[(bi) * pgS4];
		f32& bv39 = r_bv39[(bi) * pgS4];
		f32& bv41 = r_bv41[(bi) * pgS4];

		// LOOP  5 [1 3 4] Block 1
		bv29 = (bv20 / bv6); // 9 Rate
		bv36 = (1.0f / (1.0f + bv29)); // 10 Rate
		bv38 = ((-2.0f * std::cos(bv12)) * bv36); // 11 Rate
		bv23 = (bv20 * bv6); // 13 Rate
		bv37 = ((1.0f + bv23) * bv36); // 14 Rate
		bv39 = ((1.0f - bv23) * bv36); // 17 Rate
		bv41 = ((1.0f - bv29) * bv36); // 18 Rate

		}
	} else if (pg4 == 1) {
		i32 bi = off;
	f32* __restrict r_bv12 = p->bk12;
	f32* __restrict r_bv20 = p->bk20;
	f32* __restrict r_bv6 = p->bk6;
	f32* __restrict r_bv29 = p->bk29;
	f32* __restrict r_bv36 = p->bk36;
	f32* __restrict r_bv38 = p->bk38;
	f32* __restrict r_bv23 = p->bk23;
	f32* __restrict r_bv37 = p->bk37;
	f32* __restrict r_bv39 = p->bk39;
	f32* __restrict r_bv41 = p->bk41;
		f32& bv12 = r_bv12[(bi) * pgS0];
		f32& bv20 = r_bv20[(bi) * pgS2];
		f32& bv6 = r_bv6[(bi) * pgS3];
		f32& bv29 = r_bv29[(bi) * pgS4];
		f32& bv36 = r_bv36[(bi) * pgS4];
		f32& bv38 = r_bv38[(bi) * pgS4];
		f32& bv23 = r_bv23[(bi) * pgS4];
		f32& bv37 = r_bv37[(bi) * pgS4];
		f32& bv39 = r_bv39[(bi) * pgS4];
		f32& bv41 = r_bv41[(bi) * pgS4];

		// LOOP  5 [1 3 4] Block 1
		bv29 = (bv20 / bv6); // 9 Rate
		bv36 = (1.0f / (1.0f + bv29)); // 10 Rate
		bv38 = ((-2.0f * std::cos(bv12)) * bv36); // 11 Rate
		bv23 = (bv20 * bv6); // 13 Rate
		bv37 = ((1.0f + bv23) * bv36); // 14 Rate
		bv39 = ((1.0f - bv23) * bv36); // 17 Rate
		bv41 = ((1.0f - bv29) * bv36); // 18 Rate

	}
	{ // recurrence 0: block state space (2 states, 1 in, 1 out, 1 chans)
	if (pgS4) {
	{
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_bv38 = p->bk38;
	f32* __restrict r_bv37 = p->bk37;
	f32* __restrict r_bv39 = p->bk39;
	f32* __restrict r_bv41 = p->bk41;
	f32* __restrict r_v44 = p->bt44;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32& bv38 = r_bv38[(bi) * pgS4];
		f32& bv37 = r_bv37[(bi) * pgS4];
		f32& bv39 = r_bv39[(bi) * pgS4];
		f32& bv41 = r_bv41[(bi) * pgS4];
		f32& v44 = r_v44[bi];

		// LOOP  6 [5] Audio 1
		v44 = ((bv37 * in0[0]) + p->d0); // 15 FanOut
		p->d0 = (((bv38 * in0[0]) - (bv38 * v44)) + p->d1); // 16
		p->d1 = ((bv39 * in0[0]) - (bv41 * v44)); // 19

	}
	}
	} else {
	{
	f32* __restrict r_bv38 = p->bk38;
	f32* __restrict r_bv37 = p->bk37;
	f32* __restrict r_bv39 = p->bk39;
	f32* __restrict r_bv41 = p->bk41;
		i32 bi = off;
		f32& bv38 = r_bv38[(bi) * pgS4];
		f32& bv37 = r_bv37[(bi) * pgS4];
		f32& bv39 = r_bv39[(bi) * pgS4];
		f32& bv41 = r_bv41[(bi) * pgS4];
		bool rebuild = !p->ssv0 || pg4 == 1;
		auto step = [&](auto* s, auto const* x, auto* y) {
			using W = std::remove_pointer_t<decltype(s)>;
			(void)x;
			W n0 = W(((((bv38) * x[0]) - ((bv38) * (((bv37) * x[0]) + s[0]))) + s[1]));
			W n1 = W((((bv39) * x[0]) - ((bv41) * (((bv37) * x[0]) + s[0]))));
			y[0] = W((((bv37) * x[0]) + s[0]));
			s[0] = n0;
			s[1] = n1;
		};
		if (rebuild) p->ss0[0] = tzpl::dsp::BlockStateSpaceIO<f32, 2, 1, 1>::build(step);
		f32 s[2] = {p->d0, p->d1};
		f32 const* xin[1] = {(f32*)p->ins[0].chans[0] + off * 1};
		int xinc[1] = {1};
		f32* yout[1] = {p->bt44 + off * 1};
		int yinc[1] = {1};
		tzpl::dsp::runStateSpaceIO(p->ss0[0], step, s, xin, xinc, yout, yinc, n);
		p->d0 = s[0];
		p->d1 = s[1];
		p->ssv0 = 1;
	}
	}
	}
	{
	f32* __restrict r_out0 = (f32*)p->outs[0].chans[0];
	f32* __restrict r_v44 = p->bt44;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* out0 = r_out0 + (bi) * 1;
		f32& v44 = r_v44[bi];

		// LOOP  7 [6] Audio 1
		out0[0] = v44; // 20 Sink outlet

	}
	}
	u_peakEQ_v0_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_peakEQ_v0_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_peakEQ_v0_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_peakEQ_v0_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_peakEQ_v0_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_peakEQ_v0_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_peakEQ_v0_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_peakEQ_v0_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_peakEQ_v0";
	def.funs = u_peakEQ_v0_funs;
	def.num_ins = 4;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"in", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"freq", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {10.0, 20000.0, 1000.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"db", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {-48.0, 48.0, 0.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"bw", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 8.0, 1.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_peakEQ_0

// ---- variant 1: u_peakEQ(2)
namespace tzplv_u_peakEQ_1 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_peakEQ_v1_funs;

typedef struct u_peakEQ_v1 {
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
	f32* bin2;
	f32* bin3;

	// instance variables
	f32 v11;

	// block buffers (maxBlock rows)
	f32* rc0_x;
	f32* rc0_a;
	f32* rc0_b;
	f32* rc0_w;
	tzpl::dsp::BlockStateSpaceIO<f32, 2, 1, 1> ss0[2];
	u8 ssv0;
	f32* bk12;
	f32* bk13;
	f32* bk20;
	f32* bk6;
	f32* bk29;
	f32* bk36;
	f32* bk38;
	f32* bk23;
	f32* bk37;
	f32* bk39;
	f32* bk41;
	f32* bt44;

	// delays
	f32 d0[2];
	f32 d1[2];

	u64 d0_mask;
	u64 d1_mask;
	// parameter groups: cached source versions
	u32 pgv1[2];
	u32 pgv3[2];
	u32 pgv2[2];
	u8 pg_first;

} u_peakEQ_v1;

u_peakEQ_v1* u_peakEQ_v1_alloc(int32_t maxBlock) {
	u_peakEQ_v1* p = (u_peakEQ_v1*)calloc(1, sizeof(u_peakEQ_v1));
	p->funs = u_peakEQ_v1_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bin1 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bin2 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bin3 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk12 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk13 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk20 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk6 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk29 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk36 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk38 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk23 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk37 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk39 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk41 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bt44 = (f32*)calloc((size_t)maxBlock * 2, sizeof(f32));
	p->rc0_x = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_a = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_b = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_w = (f32*)calloc((size_t)maxBlock * 1 + 1, sizeof(f32));
	return p;
}

tzpl_SErr u_peakEQ_v1_free(u_peakEQ_v1* p) {
	tzpl_SErr u_peakEQ_v1_uninit(u_peakEQ_v1* p);
	u_peakEQ_v1_uninit(p);
	free(p->bin1);
	free(p->bin2);
	free(p->bin3);
	free(p->bk12);
	free(p->bk13);
	free(p->bk20);
	free(p->bk6);
	free(p->bk29);
	free(p->bk36);
	free(p->bk38);
	free(p->bk23);
	free(p->bk37);
	free(p->bk39);
	free(p->bk41);
	free(p->bt44);
	free(p->rc0_x);
	free(p->rc0_a);
	free(p->rc0_b);
	free(p->rc0_w);
	free(p);
	return tzpl_errNone;
}

static inline void u_peakEQ_v1_gather(u_peakEQ_v1* p, i32 from, i32 count) {
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[1].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin1[i * 4 + c] = src[i];
	}
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[2].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin2[i * 4 + c] = src[i];
	}
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[3].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin3[i * 4 + c] = src[i];
	}
}

static inline void u_peakEQ_v1_scatter(u_peakEQ_v1* p, i32 from, i32 count) {
}

tzpl_SErr u_peakEQ_v1_init(u_peakEQ_v1* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in1 = p->bin1; (void)in1;
	f32* in2 = p->bin2; (void)in2;
	f32* in3 = p->bin3; (void)in3;

	// LOOP  0 [] Init 1
	p->v11 = (6.2831855f * (f32)(p->sd)); // 1 Rate

	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	memset(p->pgv3, 0xff, sizeof(p->pgv3));
	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_peakEQ_v1_uninit(u_peakEQ_v1* p) {
	return tzpl_errNone;
}

tzpl_SErr u_peakEQ_v1_reset(u_peakEQ_v1* p) {
	u_peakEQ_v1_uninit(p);
	u_peakEQ_v1_init(p);
	return tzpl_errNone;
}

void u_peakEQ_v1_process(u_peakEQ_v1* p, i32 off, i32 n) {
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
	u8 pgd3 = 0;
	for (int c = 0; c < 2; ++c) {
		bool k = p->ins[3].isConst[c];
		u32 v = p->ins[3].version[c];
		u8 d = !k ? 2 : (v != p->pgv3[c] ? 1 : 0);
		if (d > pgd3) pgd3 = d;
		p->pgv3[c] = k ? v : 0xffffffffu;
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
	u8 pg1 = std::max<u8>({p->pg_first, pgd3});
	u8 pg2 = std::max<u8>({p->pg_first, pgd3, pgd1});
	u8 pg3 = std::max<u8>({p->pg_first, pgd2});
	u8 pg4 = std::max<u8>({p->pg_first, pgd1, pgd3, pgd2});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	i32 pgS2 = pg2 == 2;
	i32 pgS3 = pg3 == 2;
	i32 pgS4 = pg4 == 2;
	if (p->pg_first || pgd1) for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[1].chans[c];
		for (i32 i = off; i < off + n; ++i) p->bin1[i * 4 + c] = src[i];
	}
	if (p->pg_first || pgd2) for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[2].chans[c];
		for (i32 i = off; i < off + n; ++i) p->bin2[i * 4 + c] = src[i];
	}
	if (p->pg_first || pgd3) for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[3].chans[c];
		for (i32 i = off; i < off + n; ++i) p->bin3[i * 4 + c] = src[i];
	}
	if (pg0 == 2) {
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv12 = p->bk12;
	f32* __restrict r_bv13 = p->bk13;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 4;
		f32* bv12 = r_bv12 + (bi) * pgS0 * 4;
		f32* bv13 = r_bv13 + (bi) * pgS0 * 4;

		// LOOP  1 [0] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv12[i] = (p->v11 * in1[i]); // 3 Rate
			bv13[i] = std::sin(bv12[i]); // 4 Rate
		}

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv12 = p->bk12;
	f32* __restrict r_bv13 = p->bk13;
		f32* in1 = r_in1 + (bi) * 4;
		f32* bv12 = r_bv12 + (bi) * pgS0 * 4;
		f32* bv13 = r_bv13 + (bi) * pgS0 * 4;

		// LOOP  1 [0] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv12[i] = (p->v11 * in1[i]); // 3 Rate
			bv13[i] = std::sin(bv12[i]); // 4 Rate
		}

	}
	if (pg2 == 2) {
	f32* __restrict r_in3 = p->bin3;
	f32* __restrict r_bv12 = p->bk12;
	f32* __restrict r_bv13 = p->bk13;
	f32* __restrict r_bv20 = p->bk20;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in3 = r_in3 + (bi) * 4;
		f32* bv12 = r_bv12 + (bi) * pgS0 * 4;
		f32* bv13 = r_bv13 + (bi) * pgS0 * 4;
		f32* bv20 = r_bv20 + (bi) * pgS2 * 4;

		// LOOP  3 [1 2] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv20[i] = (bv13[i] * std::sinh((((0.3465736f * in3[i]) * bv12[i]) / bv13[i]))); // 6 Rate
		}

		}
	} else if (pg2 == 1) {
		i32 bi = off;
	f32* __restrict r_in3 = p->bin3;
	f32* __restrict r_bv12 = p->bk12;
	f32* __restrict r_bv13 = p->bk13;
	f32* __restrict r_bv20 = p->bk20;
		f32* in3 = r_in3 + (bi) * 4;
		f32* bv12 = r_bv12 + (bi) * pgS0 * 4;
		f32* bv13 = r_bv13 + (bi) * pgS0 * 4;
		f32* bv20 = r_bv20 + (bi) * pgS2 * 4;

		// LOOP  3 [1 2] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv20[i] = (bv13[i] * std::sinh((((0.3465736f * in3[i]) * bv12[i]) / bv13[i]))); // 6 Rate
		}

	}
	if (pg3 == 2) {
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_bv6 = p->bk6;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in2 = r_in2 + (bi) * 4;
		f32* bv6 = r_bv6 + (bi) * pgS3 * 4;

		// LOOP  4 [] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv6[i] = tzpl_exp10((in2[i] * 0.025f)); // 8 Rate
		}

		}
	} else if (pg3 == 1) {
		i32 bi = off;
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_bv6 = p->bk6;
		f32* in2 = r_in2 + (bi) * 4;
		f32* bv6 = r_bv6 + (bi) * pgS3 * 4;

		// LOOP  4 [] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv6[i] = tzpl_exp10((in2[i] * 0.025f)); // 8 Rate
		}

	}
	if (pg4 == 2) {
	f32* __restrict r_bv12 = p->bk12;
	f32* __restrict r_bv20 = p->bk20;
	f32* __restrict r_bv6 = p->bk6;
	f32* __restrict r_bv29 = p->bk29;
	f32* __restrict r_bv36 = p->bk36;
	f32* __restrict r_bv38 = p->bk38;
	f32* __restrict r_bv23 = p->bk23;
	f32* __restrict r_bv37 = p->bk37;
	f32* __restrict r_bv39 = p->bk39;
	f32* __restrict r_bv41 = p->bk41;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* bv12 = r_bv12 + (bi) * pgS0 * 4;
		f32* bv20 = r_bv20 + (bi) * pgS2 * 4;
		f32* bv6 = r_bv6 + (bi) * pgS3 * 4;
		f32* bv29 = r_bv29 + (bi) * pgS4 * 4;
		f32* bv36 = r_bv36 + (bi) * pgS4 * 4;
		f32* bv38 = r_bv38 + (bi) * pgS4 * 4;
		f32* bv23 = r_bv23 + (bi) * pgS4 * 4;
		f32* bv37 = r_bv37 + (bi) * pgS4 * 4;
		f32* bv39 = r_bv39 + (bi) * pgS4 * 4;
		f32* bv41 = r_bv41 + (bi) * pgS4 * 4;

		// LOOP  5 [1 3 4] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv29[i] = (bv20[i] / bv6[i]); // 9 Rate
			bv36[i] = (1.0f / (1.0f + bv29[i])); // 10 Rate
			bv38[i] = ((-2.0f * std::cos(bv12[i])) * bv36[i]); // 11 Rate
			bv23[i] = (bv20[i] * bv6[i]); // 13 Rate
			bv37[i] = ((1.0f + bv23[i]) * bv36[i]); // 14 Rate
			bv39[i] = ((1.0f - bv23[i]) * bv36[i]); // 17 Rate
			bv41[i] = ((1.0f - bv29[i]) * bv36[i]); // 18 Rate
		}

		}
	} else if (pg4 == 1) {
		i32 bi = off;
	f32* __restrict r_bv12 = p->bk12;
	f32* __restrict r_bv20 = p->bk20;
	f32* __restrict r_bv6 = p->bk6;
	f32* __restrict r_bv29 = p->bk29;
	f32* __restrict r_bv36 = p->bk36;
	f32* __restrict r_bv38 = p->bk38;
	f32* __restrict r_bv23 = p->bk23;
	f32* __restrict r_bv37 = p->bk37;
	f32* __restrict r_bv39 = p->bk39;
	f32* __restrict r_bv41 = p->bk41;
		f32* bv12 = r_bv12 + (bi) * pgS0 * 4;
		f32* bv20 = r_bv20 + (bi) * pgS2 * 4;
		f32* bv6 = r_bv6 + (bi) * pgS3 * 4;
		f32* bv29 = r_bv29 + (bi) * pgS4 * 4;
		f32* bv36 = r_bv36 + (bi) * pgS4 * 4;
		f32* bv38 = r_bv38 + (bi) * pgS4 * 4;
		f32* bv23 = r_bv23 + (bi) * pgS4 * 4;
		f32* bv37 = r_bv37 + (bi) * pgS4 * 4;
		f32* bv39 = r_bv39 + (bi) * pgS4 * 4;
		f32* bv41 = r_bv41 + (bi) * pgS4 * 4;

		// LOOP  5 [1 3 4] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv29[i] = (bv20[i] / bv6[i]); // 9 Rate
			bv36[i] = (1.0f / (1.0f + bv29[i])); // 10 Rate
			bv38[i] = ((-2.0f * std::cos(bv12[i])) * bv36[i]); // 11 Rate
			bv23[i] = (bv20[i] * bv6[i]); // 13 Rate
			bv37[i] = ((1.0f + bv23[i]) * bv36[i]); // 14 Rate
			bv39[i] = ((1.0f - bv23[i]) * bv36[i]); // 17 Rate
			bv41[i] = ((1.0f - bv29[i]) * bv36[i]); // 18 Rate
		}

	}
	{ // recurrence 0: block state space (2 states, 1 in, 1 out, 2 chans)
	if (pgS4) {
	{
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* __restrict r_bv38 = p->bk38;
	f32* __restrict r_bv37 = p->bk37;
	f32* __restrict r_bv39 = p->bk39;
	f32* __restrict r_bv41 = p->bk41;
	f32* __restrict r_v44 = p->bt44;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* bv38 = r_bv38 + (bi) * pgS4 * 4;
		f32* bv37 = r_bv37 + (bi) * pgS4 * 4;
		f32* bv39 = r_bv39 + (bi) * pgS4 * 4;
		f32* bv41 = r_bv41 + (bi) * pgS4 * 4;
		f32* v44 = r_v44 + (bi);

		// LOOP  6 [5] Audio 2
		for (usize i = 0; i < 2; ++i) {
			v44[(i) * mb] = ((bv37[i] * r_in0[i][bi]) + p->d0[i]); // 15 FanOut
			p->d0[i] = (((bv38[i] * r_in0[i][bi]) - (bv38[i] * v44[(i) * mb])) + p->d1[i]); // 16
			p->d1[i] = ((bv39[i] * r_in0[i][bi]) - (bv41[i] * v44[(i) * mb])); // 19
		}

	}
	}
	} else {
	{
	f32* __restrict r_bv38 = p->bk38;
	f32* __restrict r_bv37 = p->bk37;
	f32* __restrict r_bv39 = p->bk39;
	f32* __restrict r_bv41 = p->bk41;
		i32 bi = off;
		f32* bv38 = r_bv38 + (bi) * pgS4 * 4;
		f32* bv37 = r_bv37 + (bi) * pgS4 * 4;
		f32* bv39 = r_bv39 + (bi) * pgS4 * 4;
		f32* bv41 = r_bv41 + (bi) * pgS4 * 4;
		bool rebuild = !p->ssv0 || pg4 == 1;
		for (int c = 0; c < 2; ++c) {
			auto step = [&](auto* s, auto const* x, auto* y) {
			using W = std::remove_pointer_t<decltype(s)>;
			(void)x;
			W n0 = W(((((bv38[c]) * x[0]) - ((bv38[c]) * (((bv37[c]) * x[0]) + s[0]))) + s[1]));
			W n1 = W((((bv39[c]) * x[0]) - ((bv41[c]) * (((bv37[c]) * x[0]) + s[0]))));
			y[0] = W((((bv37[c]) * x[0]) + s[0]));
			s[0] = n0;
			s[1] = n1;
			};
			if (rebuild) p->ss0[c] = tzpl::dsp::BlockStateSpaceIO<f32, 2, 1, 1>::build(step);
			f32 s[2] = {p->d0[c], p->d1[c]};
			f32 const* xin[1] = {(f32*)p->ins[0].chans[c] + off};
			int xinc[1] = {1};
			f32* yout[1] = {p->bt44 + c * mb + off};
			int yinc[1] = {1};
			tzpl::dsp::runStateSpaceIO(p->ss0[c], step, s, xin, xinc, yout, yinc, n);
			p->d0[c] = s[0];
			p->d1[c] = s[1];
		}
		p->ssv0 = 1;
	}
	}
	}
	{
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f32* __restrict r_v44 = p->bt44;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* v44 = r_v44 + (bi);

		// LOOP  7 [6] Audio 2
		for (usize i = 0; i < 2; ++i) {
			r_out0[i][bi] = v44[(i) * mb]; // 20 Sink outlet
		}

	}
	}
	u_peakEQ_v1_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_peakEQ_v1_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_peakEQ_v1_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_peakEQ_v1_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_peakEQ_v1_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_peakEQ_v1_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_peakEQ_v1_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_peakEQ_v1_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_peakEQ_v1";
	def.funs = u_peakEQ_v1_funs;
	def.num_ins = 4;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"in", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"freq", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {10.0, 20000.0, 1000.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"db", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {-48.0, 48.0, 0.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"bw", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 8.0, 1.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_peakEQ_1

// ---- the general body: any other arguments
namespace tzplv_u_peakEQ_g {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_peakEQ_g_funs;

typedef struct u_peakEQ_g {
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
	f32* bin2;
	f32* bin3;
	f32* bout0;

	// instance variables
	f32 v11;

	// block buffers (maxBlock rows)
	f32* bk12;
	f32* bk13;
	f32* bk20;
	f32* bk6;
	f32* bk29;
	f32* bk36;
	f32* bk38;
	f32* bk23;
	f32* bk37;
	f32* bk39;
	f32* bk41;

	// delays
	f32* d0;
	f32* d1;

	u64 d0_mask;
	u64 d1_mask;
	// parameter groups: cached source versions
	u32* pgv1;
	u32* pgv3;
	u32* pgv2;
	u8 pg_first;

	// sizes that depend on the arguments, and each rounded up to 4
	i32 nd0, nd0p; // chans

} u_peakEQ_g;

static void u_peakEQ_g_release(u_peakEQ_g* p) {
	free(p->bin0);
	free(p->bin1);
	free(p->bin2);
	free(p->bin3);
	free(p->bout0);
	free(p->bk12);
	free(p->bk13);
	free(p->bk20);
	free(p->bk6);
	free(p->bk29);
	free(p->bk36);
	free(p->bk38);
	free(p->bk23);
	free(p->bk37);
	free(p->bk39);
	free(p->bk41);
	free(p->d0);
	free(p->d1);
	free(p->pgv1);
	free(p->pgv3);
	free(p->pgv2);
	free(p);
}

u_peakEQ_g* u_peakEQ_g_allocArgs(int32_t maxBlock, const int64_t* a) {
	u_peakEQ_g* p = (u_peakEQ_g*)calloc(1, sizeof(u_peakEQ_g));
	if (!p) return nullptr;
	p->funs = u_peakEQ_g_funs;
	p->nd0 = (i32)(a[0]); p->nd0p = (p->nd0 + 3) & ~3; // chans
	if (maxBlock < 1) maxBlock = 1;
	bool ok = true;
	ok &= (p->bin0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin1 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin2 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin3 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bout0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk12 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk13 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk20 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk6 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk29 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk36 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk38 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk23 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk37 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk39 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk41 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->d0 = (decltype(p->d0))voice_calloc((size_t)(p->nd0p), sizeof(*p->d0))) != nullptr;
	ok &= (p->d1 = (decltype(p->d1))voice_calloc((size_t)(p->nd0p), sizeof(*p->d1))) != nullptr;
	ok &= (p->pgv1 = (decltype(p->pgv1))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv1))) != nullptr;
	ok &= (p->pgv3 = (decltype(p->pgv3))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv3))) != nullptr;
	ok &= (p->pgv2 = (decltype(p->pgv2))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv2))) != nullptr;
	if (!ok) { u_peakEQ_g_release(p); return nullptr; }
	return p;
}

u_peakEQ_g* u_peakEQ_g_alloc(int32_t maxBlock) {
	const int64_t a[1] = {1};
	return u_peakEQ_g_allocArgs(maxBlock, a);
}

tzpl_SErr u_peakEQ_g_free(u_peakEQ_g* p) {
	tzpl_SErr u_peakEQ_g_uninit(u_peakEQ_g* p);
	u_peakEQ_g_uninit(p);
	u_peakEQ_g_release(p);
	return tzpl_errNone;
}

static inline void u_peakEQ_g_gather(u_peakEQ_g* p, i32 from, i32 count) {
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, from, count, p->bin0);
	tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd0, p->nd0p, from, count, p->bin1);
	tzpl::dsp::portToBlock((f32* const*)p->ins[2].chans, p->nd0, p->nd0p, from, count, p->bin2);
	tzpl::dsp::portToBlock((f32* const*)p->ins[3].chans, p->nd0, p->nd0p, from, count, p->bin3);
}

static inline void u_peakEQ_g_scatter(u_peakEQ_g* p, i32 from, i32 count) {
	tzpl::dsp::blockToPort(p->bout0, p->nd0, p->nd0p, (f32* const*)p->outs[0].chans, from, count);
}

tzpl_SErr u_peakEQ_g_init(u_peakEQ_g* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in0 = p->bin0; (void)in0;
	f32* in1 = p->bin1; (void)in1;
	f32* in2 = p->bin2; (void)in2;
	f32* in3 = p->bin3; (void)in3;

	// LOOP  0 [] Init 1
	p->v11 = (6.2831855f * (f32)(p->sd)); // 1 Rate

	memset(p->pgv1, 0xff, sizeof(u32) * (size_t)p->nd0);
	memset(p->pgv3, 0xff, sizeof(u32) * (size_t)p->nd0);
	memset(p->pgv2, 0xff, sizeof(u32) * (size_t)p->nd0);
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_peakEQ_g_uninit(u_peakEQ_g* p) {
	return tzpl_errNone;
}

tzpl_SErr u_peakEQ_g_reset(u_peakEQ_g* p) {
	u_peakEQ_g_uninit(p);
	u_peakEQ_g_init(p);
	return tzpl_errNone;
}

void u_peakEQ_g_process(u_peakEQ_g* p, i32 off, i32 n) {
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
	u8 pgd3 = 0;
	for (int c = 0; c < p->nd0; ++c) {
		bool k = p->ins[3].isConst[c];
		u32 v = p->ins[3].version[c];
		u8 d = !k ? 2 : (v != p->pgv3[c] ? 1 : 0);
		if (d > pgd3) pgd3 = d;
		p->pgv3[c] = k ? v : 0xffffffffu;
	}
	u8 pgd2 = 0;
	for (int c = 0; c < p->nd0; ++c) {
		bool k = p->ins[2].isConst[c];
		u32 v = p->ins[2].version[c];
		u8 d = !k ? 2 : (v != p->pgv2[c] ? 1 : 0);
		if (d > pgd2) pgd2 = d;
		p->pgv2[c] = k ? v : 0xffffffffu;
	}
	u8 pg0 = std::max<u8>({p->pg_first, pgd1});
	u8 pg1 = std::max<u8>({p->pg_first, pgd3});
	u8 pg2 = std::max<u8>({p->pg_first, pgd3, pgd1});
	u8 pg3 = std::max<u8>({p->pg_first, pgd2});
	u8 pg4 = std::max<u8>({p->pg_first, pgd1, pgd3, pgd2});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	i32 pgS2 = pg2 == 2;
	i32 pgS3 = pg3 == 2;
	i32 pgS4 = pg4 == 2;
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, off, n, p->bin0);
	if (p->pg_first || pgd1) tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd0, p->nd0p, off, n, p->bin1);
	if (p->pg_first || pgd2) tzpl::dsp::portToBlock((f32* const*)p->ins[2].chans, p->nd0, p->nd0p, off, n, p->bin2);
	if (p->pg_first || pgd3) tzpl::dsp::portToBlock((f32* const*)p->ins[3].chans, p->nd0, p->nd0p, off, n, p->bin3);
	if (pg0 == 2) {
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv12 = p->bk12;
	f32* __restrict r_bv13 = p->bk13;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * p->nd0p;
		f32* bv12 = r_bv12 + (bi) * pgS0 * p->nd0p;
		f32* bv13 = r_bv13 + (bi) * pgS0 * p->nd0p;

		// LOOP  1 [0] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv12[i]) = ((f32x4)(p->v11) * *(f32x4*)(&in1[i])); // 3 Rate
			*(f32x4*)(&bv13[i]) = sin(*(f32x4*)(&bv12[i])); // 4 Rate
		}

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv12 = p->bk12;
	f32* __restrict r_bv13 = p->bk13;
		f32* in1 = r_in1 + (bi) * p->nd0p;
		f32* bv12 = r_bv12 + (bi) * pgS0 * p->nd0p;
		f32* bv13 = r_bv13 + (bi) * pgS0 * p->nd0p;

		// LOOP  1 [0] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv12[i]) = ((f32x4)(p->v11) * *(f32x4*)(&in1[i])); // 3 Rate
			*(f32x4*)(&bv13[i]) = sin(*(f32x4*)(&bv12[i])); // 4 Rate
		}

	}
	if (pg2 == 2) {
	f32* __restrict r_in3 = p->bin3;
	f32* __restrict r_bv12 = p->bk12;
	f32* __restrict r_bv13 = p->bk13;
	f32* __restrict r_bv20 = p->bk20;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in3 = r_in3 + (bi) * p->nd0p;
		f32* bv12 = r_bv12 + (bi) * pgS0 * p->nd0p;
		f32* bv13 = r_bv13 + (bi) * pgS0 * p->nd0p;
		f32* bv20 = r_bv20 + (bi) * pgS2 * p->nd0p;

		// LOOP  3 [1 2] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv20[i]) = (*(f32x4*)(&bv13[i]) * sinh(((((f32x4)(0.3465736f) * *(f32x4*)(&in3[i])) * *(f32x4*)(&bv12[i])) / *(f32x4*)(&bv13[i])))); // 6 Rate
		}

		}
	} else if (pg2 == 1) {
		i32 bi = off;
	f32* __restrict r_in3 = p->bin3;
	f32* __restrict r_bv12 = p->bk12;
	f32* __restrict r_bv13 = p->bk13;
	f32* __restrict r_bv20 = p->bk20;
		f32* in3 = r_in3 + (bi) * p->nd0p;
		f32* bv12 = r_bv12 + (bi) * pgS0 * p->nd0p;
		f32* bv13 = r_bv13 + (bi) * pgS0 * p->nd0p;
		f32* bv20 = r_bv20 + (bi) * pgS2 * p->nd0p;

		// LOOP  3 [1 2] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv20[i]) = (*(f32x4*)(&bv13[i]) * sinh(((((f32x4)(0.3465736f) * *(f32x4*)(&in3[i])) * *(f32x4*)(&bv12[i])) / *(f32x4*)(&bv13[i])))); // 6 Rate
		}

	}
	if (pg3 == 2) {
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_bv6 = p->bk6;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in2 = r_in2 + (bi) * p->nd0p;
		f32* bv6 = r_bv6 + (bi) * pgS3 * p->nd0p;

		// LOOP  4 [] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv6[i]) = exp10((*(f32x4*)(&in2[i]) * (f32x4)(0.025f))); // 8 Rate
		}

		}
	} else if (pg3 == 1) {
		i32 bi = off;
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_bv6 = p->bk6;
		f32* in2 = r_in2 + (bi) * p->nd0p;
		f32* bv6 = r_bv6 + (bi) * pgS3 * p->nd0p;

		// LOOP  4 [] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv6[i]) = exp10((*(f32x4*)(&in2[i]) * (f32x4)(0.025f))); // 8 Rate
		}

	}
	if (pg4 == 2) {
	f32* __restrict r_bv12 = p->bk12;
	f32* __restrict r_bv20 = p->bk20;
	f32* __restrict r_bv6 = p->bk6;
	f32* __restrict r_bv29 = p->bk29;
	f32* __restrict r_bv36 = p->bk36;
	f32* __restrict r_bv38 = p->bk38;
	f32* __restrict r_bv23 = p->bk23;
	f32* __restrict r_bv37 = p->bk37;
	f32* __restrict r_bv39 = p->bk39;
	f32* __restrict r_bv41 = p->bk41;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* bv12 = r_bv12 + (bi) * pgS0 * p->nd0p;
		f32* bv20 = r_bv20 + (bi) * pgS2 * p->nd0p;
		f32* bv6 = r_bv6 + (bi) * pgS3 * p->nd0p;
		f32* bv29 = r_bv29 + (bi) * pgS4 * p->nd0p;
		f32* bv36 = r_bv36 + (bi) * pgS4 * p->nd0p;
		f32* bv38 = r_bv38 + (bi) * pgS4 * p->nd0p;
		f32* bv23 = r_bv23 + (bi) * pgS4 * p->nd0p;
		f32* bv37 = r_bv37 + (bi) * pgS4 * p->nd0p;
		f32* bv39 = r_bv39 + (bi) * pgS4 * p->nd0p;
		f32* bv41 = r_bv41 + (bi) * pgS4 * p->nd0p;

		// LOOP  5 [1 3 4] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv29[i]) = (*(f32x4*)(&bv20[i]) / *(f32x4*)(&bv6[i])); // 9 Rate
			*(f32x4*)(&bv36[i]) = ((f32x4)(1.0f) / ((f32x4)(1.0f) + *(f32x4*)(&bv29[i]))); // 10 Rate
			*(f32x4*)(&bv38[i]) = (((f32x4)(-2.0f) * cos(*(f32x4*)(&bv12[i]))) * *(f32x4*)(&bv36[i])); // 11 Rate
			*(f32x4*)(&bv23[i]) = (*(f32x4*)(&bv20[i]) * *(f32x4*)(&bv6[i])); // 13 Rate
			*(f32x4*)(&bv37[i]) = (((f32x4)(1.0f) + *(f32x4*)(&bv23[i])) * *(f32x4*)(&bv36[i])); // 14 Rate
			*(f32x4*)(&bv39[i]) = (((f32x4)(1.0f) - *(f32x4*)(&bv23[i])) * *(f32x4*)(&bv36[i])); // 17 Rate
			*(f32x4*)(&bv41[i]) = (((f32x4)(1.0f) - *(f32x4*)(&bv29[i])) * *(f32x4*)(&bv36[i])); // 18 Rate
		}

		}
	} else if (pg4 == 1) {
		i32 bi = off;
	f32* __restrict r_bv12 = p->bk12;
	f32* __restrict r_bv20 = p->bk20;
	f32* __restrict r_bv6 = p->bk6;
	f32* __restrict r_bv29 = p->bk29;
	f32* __restrict r_bv36 = p->bk36;
	f32* __restrict r_bv38 = p->bk38;
	f32* __restrict r_bv23 = p->bk23;
	f32* __restrict r_bv37 = p->bk37;
	f32* __restrict r_bv39 = p->bk39;
	f32* __restrict r_bv41 = p->bk41;
		f32* bv12 = r_bv12 + (bi) * pgS0 * p->nd0p;
		f32* bv20 = r_bv20 + (bi) * pgS2 * p->nd0p;
		f32* bv6 = r_bv6 + (bi) * pgS3 * p->nd0p;
		f32* bv29 = r_bv29 + (bi) * pgS4 * p->nd0p;
		f32* bv36 = r_bv36 + (bi) * pgS4 * p->nd0p;
		f32* bv38 = r_bv38 + (bi) * pgS4 * p->nd0p;
		f32* bv23 = r_bv23 + (bi) * pgS4 * p->nd0p;
		f32* bv37 = r_bv37 + (bi) * pgS4 * p->nd0p;
		f32* bv39 = r_bv39 + (bi) * pgS4 * p->nd0p;
		f32* bv41 = r_bv41 + (bi) * pgS4 * p->nd0p;

		// LOOP  5 [1 3 4] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv29[i]) = (*(f32x4*)(&bv20[i]) / *(f32x4*)(&bv6[i])); // 9 Rate
			*(f32x4*)(&bv36[i]) = ((f32x4)(1.0f) / ((f32x4)(1.0f) + *(f32x4*)(&bv29[i]))); // 10 Rate
			*(f32x4*)(&bv38[i]) = (((f32x4)(-2.0f) * cos(*(f32x4*)(&bv12[i]))) * *(f32x4*)(&bv36[i])); // 11 Rate
			*(f32x4*)(&bv23[i]) = (*(f32x4*)(&bv20[i]) * *(f32x4*)(&bv6[i])); // 13 Rate
			*(f32x4*)(&bv37[i]) = (((f32x4)(1.0f) + *(f32x4*)(&bv23[i])) * *(f32x4*)(&bv36[i])); // 14 Rate
			*(f32x4*)(&bv39[i]) = (((f32x4)(1.0f) - *(f32x4*)(&bv23[i])) * *(f32x4*)(&bv36[i])); // 17 Rate
			*(f32x4*)(&bv41[i]) = (((f32x4)(1.0f) - *(f32x4*)(&bv29[i])) * *(f32x4*)(&bv36[i])); // 18 Rate
		}

	}
	{
	f32* __restrict r_in0 = p->bin0;
	f32* __restrict r_out0 = p->bout0;
	f32* __restrict r_bv38 = p->bk38;
	f32* __restrict r_bv37 = p->bk37;
	f32* __restrict r_bv39 = p->bk39;
	f32* __restrict r_bv41 = p->bk41;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * p->nd0p;
		f32* out0 = r_out0 + (bi) * p->nd0p;
		f32* bv38 = r_bv38 + (bi) * pgS4 * p->nd0p;
		f32* bv37 = r_bv37 + (bi) * pgS4 * p->nd0p;
		f32* bv39 = r_bv39 + (bi) * pgS4 * p->nd0p;
		f32* bv41 = r_bv41 + (bi) * pgS4 * p->nd0p;

		// LOOP  6 [5] Audio chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			f32x4 v44 = ((*(f32x4*)(&bv37[i]) * *(f32x4*)(&in0[i])) + *(f32x4*)(&p->d0[i])); // 15 FanOut
			*(f32x4*)(&p->d0[i]) = (((*(f32x4*)(&bv38[i]) * *(f32x4*)(&in0[i])) - (*(f32x4*)(&bv38[i]) * v44)) + *(f32x4*)(&p->d1[i])); // 16 DelayWrite
			*(f32x4*)(&p->d1[i]) = ((*(f32x4*)(&bv39[i]) * *(f32x4*)(&in0[i])) - (*(f32x4*)(&bv41[i]) * v44)); // 19 DelayWrite
			*(f32x4*)&out0[i] = v44; // 20 Sink outlet
		}

	}
	}
	u_peakEQ_g_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_peakEQ_g_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_peakEQ_g_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_peakEQ_g_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_peakEQ_g_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_peakEQ_g_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_peakEQ_g_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_peakEQ_g_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_peakEQ_g";
	def.funs = u_peakEQ_g_funs;
	def.num_ins = 4;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"in", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"freq", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {10.0, 20000.0, 1000.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"db", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {-48.0, 48.0, 0.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"bw", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 8.0, 1.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}


static tzpl_SErr u_peakEQ_g_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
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
	ins[3].dims[0] = (uint32_t)(1);
	ins[3].dims[1] = (uint32_t)(1);
	ins[3].dims[2] = (uint32_t)(1);
	ins[3].dims[3] = (uint32_t)(a[0]);
	ins[3].rank = 1;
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
	tzpl_ArgDefList list = {1, args, u_peakEQ_g_shapes, (tzpl_SynthData* (*)(int32_t, const int64_t*))u_peakEQ_g_allocArgs};
	return list;
}



} // namespace tzplv_u_peakEQ_g

namespace {
struct u_peakEQ_Variants {
	tzpl_SynthDef defs[2];
	u_peakEQ_Variants() {
		defs[0] = tzplv_u_peakEQ_0::load();
		defs[1] = tzplv_u_peakEQ_1::load();
	}
};
u_peakEQ_Variants const& u_peakEQ_variants() { static u_peakEQ_Variants v; return v; }
const int64_t u_peakEQ_variantArgs[2][1] = {
	{1},
	{2},
};
int u_peakEQ_findVariant(const int64_t* a) {
	for (int k = 0; k < 2; ++k) {
		bool same = true;
		for (int i = 0; i < 1; ++i) same = same && a[i] == u_peakEQ_variantArgs[k][i];
		if (same) return k;
	}
	return -1;
}
} // namespace

static tzpl_SErr u_peakEQ_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
	return tzplv_u_peakEQ_g::loadArgDefs().shapes(a, ins, outs);
}

static tzpl_SynthData* u_peakEQ_allocArgs(int32_t maxBlock, const int64_t* a) {
	int k = u_peakEQ_findVariant(a);
	if (k < 0) return tzplv_u_peakEQ_g::loadArgDefs().alloc(maxBlock, a);
	tzpl_SynthDef const& d = u_peakEQ_variants().defs[k];
	tzpl_SynthData* p = d.funs.alloc(maxBlock);
	if (p) p->funs = d.funs;
	return p;
}

static tzpl_SynthDef load() {
	tzpl_SynthDef def = u_peakEQ_variants().defs[0];
	def.name = "u_peakEQ";
	return def;
}

static tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = {
		{"chans", 1},
	};
	tzpl_ArgDefList list = {1, args, u_peakEQ_shapes, u_peakEQ_allocArgs};
	return list;
}

extern "C" const tzpl_StaticPlugin tzplp_u_peakEQ = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	loadArgDefs,
};
