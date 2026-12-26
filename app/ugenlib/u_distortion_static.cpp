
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

// ---- variant 0: u_distortion(1)
namespace tzplv_u_distortion_0 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_distortion_v0_funs;

typedef struct u_distortion_v0 {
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
	tzpl::dsp::BlockStateSpaceIO<f32, 2, 1, 1> ss0[1];
	u8 ssv0;
	f32* rc1_x;
	f32* rc1_a;
	f32* rc1_b;
	f32* rc1_w;
	tzpl::dsp::BlockStateSpaceIO<f32, 2, 1, 1> ss1[1];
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
	f32 d0;
	f32 d1;
	f32 d2;
	f32 d3;

	u64 d0_mask;
	u64 d1_mask;
	u64 d2_mask;
	u64 d3_mask;
	// parameter groups: cached source versions
	u32 pgv2[1];
	u32 pgv1[1];
	u32 pgv3[1];
	u8 pg_first;

} u_distortion_v0;

u_distortion_v0* u_distortion_v0_alloc(int32_t maxBlock) {
	u_distortion_v0* p = (u_distortion_v0*)calloc(1, sizeof(u_distortion_v0));
	p->funs = u_distortion_v0_funs;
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
	p->bt18 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt25 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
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

tzpl_SErr u_distortion_v0_free(u_distortion_v0* p) {
	tzpl_SErr u_distortion_v0_uninit(u_distortion_v0* p);
	u_distortion_v0_uninit(p);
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

static inline void u_distortion_v0_gather(u_distortion_v0* p, i32 from, i32 count) {
}

static inline void u_distortion_v0_scatter(u_distortion_v0* p, i32 from, i32 count) {
}

tzpl_SErr u_distortion_v0_init(u_distortion_v0* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z0[1] = {}; f32* in0 = z0; (void)in0;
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

tzpl_SErr u_distortion_v0_uninit(u_distortion_v0* p) {
	return tzpl_errNone;
}

tzpl_SErr u_distortion_v0_reset(u_distortion_v0* p) {
	u_distortion_v0_uninit(p);
	u_distortion_v0_init(p);
	return tzpl_errNone;
}

void u_distortion_v0_process(u_distortion_v0* p, i32 off, i32 n) {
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
	{ // recurrence 0: block state space (2 states, 1 in, 1 out, 1 chans)
	if (false) {
	{
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_v18 = p->bt18;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32& v18 = r_v18[bi];

		// LOOP  0 [] Audio 1
		v18 = ((in0[0] - p->d0) + (0.995f * p->d1)); // 3 FanOut
		p->d0 = in0[0]; // 2
		p->d1 = v18; // 4

	}
	}
	} else {
	{
		i32 bi = off;
		bool rebuild = !p->ssv0;
		auto step = [&](auto* s, auto const* x, auto* y) {
			using W = std::remove_pointer_t<decltype(s)>;
			(void)x;
			W n0 = W(((x[0] - s[1]) + ((0.995f) * s[0])));
			W n1 = W(x[0]);
			y[0] = W(((x[0] - s[1]) + ((0.995f) * s[0])));
			s[0] = n0;
			s[1] = n1;
		};
		if (rebuild) p->ss0[0] = tzpl::dsp::BlockStateSpaceIO<f32, 2, 1, 1>::build(step);
		f32 s[2] = {p->d1, p->d0};
		f32 const* xin[1] = {(f32*)p->ins[0].chans[0] + off * 1};
		int xinc[1] = {1};
		f32* yout[1] = {p->bt18 + off * 1};
		int yinc[1] = {1};
		tzpl::dsp::runStateSpaceIO(p->ss0[0], step, s, xin, xinc, yout, yinc, n);
		p->d1 = s[0];
		p->d0 = s[1];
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

		// LOOP  4 [0 3] Audio 1
		*(f32x4u*)(v25) = tanh((*(f32x4u*)(v18) * (pgS1 ? *(f32x4u*)(&bv23) : (f32x4)(bv23)))); // 15 FanOut

	}
	for (; bi < off + n; ++bi) {
		f32& bv23 = r_bv23[(bi) * pgS1];
		f32& v18 = r_v18[bi];
		f32& v25 = r_v25[bi];

		// LOOP  4 [0 3] Audio 1
		v25 = std::tanh((v18 * bv23)); // 15 FanOut

	}
	}
	{ // recurrence 1: block state space (2 states, 1 in, 1 out, 1 chans)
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
		f32& v61 = r_v61[bi];
		f32& v25 = r_v25[bi];

		// LOOP  5 [2 4] Audio 1
		v61 = ((bv54 * v25) + p->d2); // 18 FanOut
		p->d2 = (((bv55 * v25) - (bv57 * v61)) + p->d3); // 19
		p->d3 = ((bv56 * v25) - (bv58 * v61)); // 22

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
		auto step = [&](auto* s, auto const* x, auto* y) {
			using W = std::remove_pointer_t<decltype(s)>;
			(void)x;
			W n0 = W(((((bv55) * x[0]) - ((bv57) * (((bv54) * x[0]) + s[0]))) + s[1]));
			W n1 = W((((bv56) * x[0]) - ((bv58) * (((bv54) * x[0]) + s[0]))));
			y[0] = W((((bv54) * x[0]) + s[0]));
			s[0] = n0;
			s[1] = n1;
		};
		if (rebuild) p->ss1[0] = tzpl::dsp::BlockStateSpaceIO<f32, 2, 1, 1>::build(step);
		f32 s[2] = {p->d2, p->d3};
		f32 const* xin[1] = {p->bt25 + off * 1};
		int xinc[1] = {1};
		f32* yout[1] = {p->bt61 + off * 1};
		int yinc[1] = {1};
		tzpl::dsp::runStateSpaceIO(p->ss1[0], step, s, xin, xinc, yout, yinc, n);
		p->d2 = s[0];
		p->d3 = s[1];
		p->ssv1 = 1;
	}
	}
	}
	{
	f32* __restrict r_in3 = (f32*)p->ins[3].chans[0];
	f32* __restrict r_out0 = (f32*)p->outs[0].chans[0];
	f32* __restrict r_v61 = p->bt61;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in3 = r_in3 + (bi) * 1;
		f32* out0 = r_out0 + (bi) * 1;
		f32& v61 = r_v61[bi];

		// LOOP  7 [5 6] Audio 1
		out0[0] = (v61 * in3[0]); // 24 Sink outlet

	}
	}
	u_distortion_v0_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_distortion_v0_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_distortion_v0_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_distortion_v0_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_distortion_v0_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_distortion_v0_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_distortion_v0_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_distortion_v0_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_distortion_v0";
	def.funs = u_distortion_v0_funs;
	def.num_ins = 4;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"driveDb", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {-48.0, 48.0, 18.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"tone", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.5, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"level", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.5, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_distortion_0

// ---- variant 1: u_distortion(2)
namespace tzplv_u_distortion_1 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_distortion_v1_funs;

typedef struct u_distortion_v1 {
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
	u32 pgv2[2];
	u32 pgv1[2];
	u32 pgv3[2];
	u8 pg_first;

} u_distortion_v1;

u_distortion_v1* u_distortion_v1_alloc(int32_t maxBlock) {
	u_distortion_v1* p = (u_distortion_v1*)calloc(1, sizeof(u_distortion_v1));
	p->funs = u_distortion_v1_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bin1 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bin2 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk33 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk35 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk41 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk39 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk53 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk55 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk57 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk54 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk56 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk58 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk23 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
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

tzpl_SErr u_distortion_v1_free(u_distortion_v1* p) {
	tzpl_SErr u_distortion_v1_uninit(u_distortion_v1* p);
	u_distortion_v1_uninit(p);
	free(p->bin1);
	free(p->bin2);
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

static inline void u_distortion_v1_gather(u_distortion_v1* p, i32 from, i32 count) {
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[1].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin1[i * 4 + c] = src[i];
	}
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[2].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin2[i * 4 + c] = src[i];
	}
}

static inline void u_distortion_v1_scatter(u_distortion_v1* p, i32 from, i32 count) {
}

tzpl_SErr u_distortion_v1_init(u_distortion_v1* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in1 = p->bin1; (void)in1;
	f32* in2 = p->bin2; (void)in2;

	// LOOP  1 [] Init 1
	p->v32 = (3141.5928f * (f32)(p->sd)); // 5 Rate

	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	memset(p->pgv3, 0xff, sizeof(p->pgv3));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_distortion_v1_uninit(u_distortion_v1* p) {
	return tzpl_errNone;
}

tzpl_SErr u_distortion_v1_reset(u_distortion_v1* p) {
	u_distortion_v1_uninit(p);
	u_distortion_v1_init(p);
	return tzpl_errNone;
}

void u_distortion_v1_process(u_distortion_v1* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	// parameter groups: 0 cached, 1 compute once, 2 every sample
	u8 pgd2 = 0;
	for (int c = 0; c < 2; ++c) {
		bool k = p->ins[2].isConst[c];
		u32 v = p->ins[2].version[c];
		u8 d = !k ? 2 : (v != p->pgv2[c] ? 1 : 0);
		if (d > pgd2) pgd2 = d;
		p->pgv2[c] = k ? v : 0xffffffffu;
	}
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
	u8 pg0 = std::max<u8>({p->pg_first, pgd2});
	u8 pg1 = std::max<u8>({p->pg_first, pgd1});
	u8 pg2 = std::max<u8>({p->pg_first, pgd3});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	i32 pgS2 = pg2 == 2;
	if (p->pg_first || pgd1) for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[1].chans[c];
		for (i32 i = off; i < off + n; ++i) p->bin1[i * 4 + c] = src[i];
	}
	if (p->pg_first || pgd2) for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[2].chans[c];
		for (i32 i = off; i < off + n; ++i) p->bin2[i * 4 + c] = src[i];
	}
	if (pg0 == 2) {
	f32* __restrict r_in2 = p->bin2;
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
		f32* in2 = r_in2 + (bi) * 4;
		f32* bv33 = r_bv33 + (bi) * pgS0 * 4;
		f32* bv35 = r_bv35 + (bi) * pgS0 * 4;
		f32* bv41 = r_bv41 + (bi) * pgS0 * 4;
		f32* bv39 = r_bv39 + (bi) * pgS0 * 4;
		f32* bv53 = r_bv53 + (bi) * pgS0 * 4;
		f32* bv55 = r_bv55 + (bi) * pgS0 * 4;
		f32* bv57 = r_bv57 + (bi) * pgS0 * 4;
		f32* bv54 = r_bv54 + (bi) * pgS0 * 4;
		f32* bv56 = r_bv56 + (bi) * pgS0 * 4;
		f32* bv58 = r_bv58 + (bi) * pgS0 * 4;

		// LOOP  2 [1] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv33[i] = (p->v32 * std::pow(16.0f, std::min(std::max(in2[i], 0.0f), 1.0f))); // 7 Rate
			bv35[i] = std::cos(bv33[i]); // 8 Rate
			bv41[i] = (1.0f - bv35[i]); // 9 Rate
			bv39[i] = ((std::sin(bv33[i]) * 1.4142135f) * 0.5f); // 10 Rate
			bv53[i] = (1.0f / (1.0f + bv39[i])); // 11 Rate
			bv55[i] = (bv41[i] * bv53[i]); // 12 Rate
			bv57[i] = ((-2.0f * bv35[i]) * bv53[i]); // 16 Rate
			bv54[i] = ((bv41[i] * 0.5f) * bv53[i]); // 17 Rate
			bv56[i] = ((bv41[i] * 0.5f) * bv53[i]); // 20 Rate
			bv58[i] = ((1.0f - bv39[i]) * bv53[i]); // 21 Rate
		}

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in2 = p->bin2;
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
		f32* in2 = r_in2 + (bi) * 4;
		f32* bv33 = r_bv33 + (bi) * pgS0 * 4;
		f32* bv35 = r_bv35 + (bi) * pgS0 * 4;
		f32* bv41 = r_bv41 + (bi) * pgS0 * 4;
		f32* bv39 = r_bv39 + (bi) * pgS0 * 4;
		f32* bv53 = r_bv53 + (bi) * pgS0 * 4;
		f32* bv55 = r_bv55 + (bi) * pgS0 * 4;
		f32* bv57 = r_bv57 + (bi) * pgS0 * 4;
		f32* bv54 = r_bv54 + (bi) * pgS0 * 4;
		f32* bv56 = r_bv56 + (bi) * pgS0 * 4;
		f32* bv58 = r_bv58 + (bi) * pgS0 * 4;

		// LOOP  2 [1] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv33[i] = (p->v32 * std::pow(16.0f, std::min(std::max(in2[i], 0.0f), 1.0f))); // 7 Rate
			bv35[i] = std::cos(bv33[i]); // 8 Rate
			bv41[i] = (1.0f - bv35[i]); // 9 Rate
			bv39[i] = ((std::sin(bv33[i]) * 1.4142135f) * 0.5f); // 10 Rate
			bv53[i] = (1.0f / (1.0f + bv39[i])); // 11 Rate
			bv55[i] = (bv41[i] * bv53[i]); // 12 Rate
			bv57[i] = ((-2.0f * bv35[i]) * bv53[i]); // 16 Rate
			bv54[i] = ((bv41[i] * 0.5f) * bv53[i]); // 17 Rate
			bv56[i] = ((bv41[i] * 0.5f) * bv53[i]); // 20 Rate
			bv58[i] = ((1.0f - bv39[i]) * bv53[i]); // 21 Rate
		}

	}
	if (pg1 == 2) {
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv23 = p->bk23;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 4;
		f32* bv23 = r_bv23 + (bi) * pgS1 * 4;

		// LOOP  3 [] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv23[i] = std::pow(10.0f, (0.05f * in1[i])); // 14 Rate
		}

		}
	} else if (pg1 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv23 = p->bk23;
		f32* in1 = r_in1 + (bi) * 4;
		f32* bv23 = r_bv23 + (bi) * pgS1 * 4;

		// LOOP  3 [] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv23[i] = std::pow(10.0f, (0.05f * in1[i])); // 14 Rate
		}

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
		f32* bv23 = r_bv23 + (bi) * pgS1 * 4;
		f32* v18 = r_v18 + (bi);
		f32* v25 = r_v25 + (bi);

		// LOOP  4 [0 3] Audio 2
		for (usize i = 0; i < 2; ++i) {
			*(f32x4u*)&v25[(i) * mb] = tanh((*(f32x4u*)(&v18[(i) * mb]) * (pgS1 ? f32x4{bv23[i], bv23[(i) + 4], bv23[(i) + 8], bv23[(i) + 12]} : (f32x4)(bv23[i])))); // 15 FanOut
		}

	}
	for (; bi < off + n; ++bi) {
		f32* bv23 = r_bv23 + (bi) * pgS1 * 4;
		f32* v18 = r_v18 + (bi);
		f32* v25 = r_v25 + (bi);

		// LOOP  4 [0 3] Audio 2
		for (usize i = 0; i < 2; ++i) {
			v25[(i) * mb] = std::tanh((v18[(i) * mb] * bv23[i])); // 15 FanOut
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
		f32* bv55 = r_bv55 + (bi) * pgS0 * 4;
		f32* bv57 = r_bv57 + (bi) * pgS0 * 4;
		f32* bv54 = r_bv54 + (bi) * pgS0 * 4;
		f32* bv56 = r_bv56 + (bi) * pgS0 * 4;
		f32* bv58 = r_bv58 + (bi) * pgS0 * 4;
		f32* v61 = r_v61 + (bi);
		f32* v25 = r_v25 + (bi);

		// LOOP  5 [2 4] Audio 2
		for (usize i = 0; i < 2; ++i) {
			v61[(i) * mb] = ((bv54[i] * v25[(i) * mb]) + p->d2[i]); // 18 FanOut
			p->d2[i] = (((bv55[i] * v25[(i) * mb]) - (bv57[i] * v61[(i) * mb])) + p->d3[i]); // 19
			p->d3[i] = ((bv56[i] * v25[(i) * mb]) - (bv58[i] * v61[(i) * mb])); // 22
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
		f32* bv55 = r_bv55 + (bi) * pgS0 * 4;
		f32* bv57 = r_bv57 + (bi) * pgS0 * 4;
		f32* bv54 = r_bv54 + (bi) * pgS0 * 4;
		f32* bv56 = r_bv56 + (bi) * pgS0 * 4;
		f32* bv58 = r_bv58 + (bi) * pgS0 * 4;
		bool rebuild = !p->ssv1 || pg0 == 1;
		for (int c = 0; c < 2; ++c) {
			auto step = [&](auto* s, auto const* x, auto* y) {
			using W = std::remove_pointer_t<decltype(s)>;
			(void)x;
			W n0 = W(((((bv55[c]) * x[0]) - ((bv57[c]) * (((bv54[c]) * x[0]) + s[0]))) + s[1]));
			W n1 = W((((bv56[c]) * x[0]) - ((bv58[c]) * (((bv54[c]) * x[0]) + s[0]))));
			y[0] = W((((bv54[c]) * x[0]) + s[0]));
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
	f32* const* __restrict r_in3 = (f32* const*)p->ins[3].chans;
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f32* __restrict r_v61 = p->bt61;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* v61 = r_v61 + (bi);

		// LOOP  7 [5 6] Audio 2
		for (usize i = 0; i < 2; ++i) {
			r_out0[i][bi] = (v61[(i) * mb] * r_in3[i][bi]); // 24 Sink outlet
		}

	}
	}
	u_distortion_v1_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_distortion_v1_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_distortion_v1_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_distortion_v1_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_distortion_v1_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_distortion_v1_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_distortion_v1_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_distortion_v1_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_distortion_v1";
	def.funs = u_distortion_v1_funs;
	def.num_ins = 4;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"driveDb", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {-48.0, 48.0, 18.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"tone", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.5, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"level", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.5, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_distortion_1

// ---- the general body: any other arguments
namespace tzplv_u_distortion_g {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_distortion_g_funs;

typedef struct u_distortion_g {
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
	f32 v32;

	// block buffers (maxBlock rows)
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

	// delays
	f32* d0;
	f32* d1;
	f32* d2;
	f32* d3;

	u64 d0_mask;
	u64 d1_mask;
	u64 d2_mask;
	u64 d3_mask;
	// parameter groups: cached source versions
	u32* pgv2;
	u32* pgv1;
	u32* pgv3;
	u8 pg_first;

	// sizes that depend on the arguments, and each rounded up to 4
	i32 nd0, nd0p; // chans

} u_distortion_g;

static void u_distortion_g_release(u_distortion_g* p) {
	free(p->bin0);
	free(p->bin1);
	free(p->bin2);
	free(p->bin3);
	free(p->bout0);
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
	free(p->d0);
	free(p->d1);
	free(p->d2);
	free(p->d3);
	free(p->pgv2);
	free(p->pgv1);
	free(p->pgv3);
	free(p);
}

u_distortion_g* u_distortion_g_allocArgs(int32_t maxBlock, const int64_t* a) {
	u_distortion_g* p = (u_distortion_g*)calloc(1, sizeof(u_distortion_g));
	if (!p) return nullptr;
	p->funs = u_distortion_g_funs;
	p->nd0 = (i32)(a[0]); p->nd0p = (p->nd0 + 3) & ~3; // chans
	if (maxBlock < 1) maxBlock = 1;
	bool ok = true;
	ok &= (p->bin0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin1 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin2 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin3 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bout0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk33 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk35 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk41 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk39 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk53 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk55 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk57 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk54 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk56 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk58 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk23 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->d0 = (decltype(p->d0))voice_calloc((size_t)(p->nd0p), sizeof(*p->d0))) != nullptr;
	ok &= (p->d1 = (decltype(p->d1))voice_calloc((size_t)(p->nd0p), sizeof(*p->d1))) != nullptr;
	ok &= (p->d2 = (decltype(p->d2))voice_calloc((size_t)(p->nd0p), sizeof(*p->d2))) != nullptr;
	ok &= (p->d3 = (decltype(p->d3))voice_calloc((size_t)(p->nd0p), sizeof(*p->d3))) != nullptr;
	ok &= (p->pgv2 = (decltype(p->pgv2))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv2))) != nullptr;
	ok &= (p->pgv1 = (decltype(p->pgv1))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv1))) != nullptr;
	ok &= (p->pgv3 = (decltype(p->pgv3))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv3))) != nullptr;
	if (!ok) { u_distortion_g_release(p); return nullptr; }
	return p;
}

u_distortion_g* u_distortion_g_alloc(int32_t maxBlock) {
	const int64_t a[1] = {1};
	return u_distortion_g_allocArgs(maxBlock, a);
}

tzpl_SErr u_distortion_g_free(u_distortion_g* p) {
	tzpl_SErr u_distortion_g_uninit(u_distortion_g* p);
	u_distortion_g_uninit(p);
	u_distortion_g_release(p);
	return tzpl_errNone;
}

static inline void u_distortion_g_gather(u_distortion_g* p, i32 from, i32 count) {
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, from, count, p->bin0);
	tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd0, p->nd0p, from, count, p->bin1);
	tzpl::dsp::portToBlock((f32* const*)p->ins[2].chans, p->nd0, p->nd0p, from, count, p->bin2);
	tzpl::dsp::portToBlock((f32* const*)p->ins[3].chans, p->nd0, p->nd0p, from, count, p->bin3);
}

static inline void u_distortion_g_scatter(u_distortion_g* p, i32 from, i32 count) {
	tzpl::dsp::blockToPort(p->bout0, p->nd0, p->nd0p, (f32* const*)p->outs[0].chans, from, count);
}

tzpl_SErr u_distortion_g_init(u_distortion_g* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in0 = p->bin0; (void)in0;
	f32* in1 = p->bin1; (void)in1;
	f32* in2 = p->bin2; (void)in2;
	f32* in3 = p->bin3; (void)in3;

	// LOOP  1 [] Init 1
	p->v32 = (3141.5928f * (f32)(p->sd)); // 5 Rate

	memset(p->pgv2, 0xff, sizeof(u32) * (size_t)p->nd0);
	memset(p->pgv1, 0xff, sizeof(u32) * (size_t)p->nd0);
	memset(p->pgv3, 0xff, sizeof(u32) * (size_t)p->nd0);
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_distortion_g_uninit(u_distortion_g* p) {
	return tzpl_errNone;
}

tzpl_SErr u_distortion_g_reset(u_distortion_g* p) {
	u_distortion_g_uninit(p);
	u_distortion_g_init(p);
	return tzpl_errNone;
}

void u_distortion_g_process(u_distortion_g* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	// parameter groups: 0 cached, 1 compute once, 2 every sample
	u8 pgd2 = 0;
	for (int c = 0; c < p->nd0; ++c) {
		bool k = p->ins[2].isConst[c];
		u32 v = p->ins[2].version[c];
		u8 d = !k ? 2 : (v != p->pgv2[c] ? 1 : 0);
		if (d > pgd2) pgd2 = d;
		p->pgv2[c] = k ? v : 0xffffffffu;
	}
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
	u8 pg0 = std::max<u8>({p->pg_first, pgd2});
	u8 pg1 = std::max<u8>({p->pg_first, pgd1});
	u8 pg2 = std::max<u8>({p->pg_first, pgd3});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	i32 pgS2 = pg2 == 2;
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, off, n, p->bin0);
	if (p->pg_first || pgd1) tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd0, p->nd0p, off, n, p->bin1);
	if (p->pg_first || pgd2) tzpl::dsp::portToBlock((f32* const*)p->ins[2].chans, p->nd0, p->nd0p, off, n, p->bin2);
	tzpl::dsp::portToBlock((f32* const*)p->ins[3].chans, p->nd0, p->nd0p, off, n, p->bin3);
	if (pg0 == 2) {
	f32* __restrict r_in2 = p->bin2;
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
		f32* in2 = r_in2 + (bi) * p->nd0p;
		f32* bv33 = r_bv33 + (bi) * pgS0 * p->nd0p;
		f32* bv35 = r_bv35 + (bi) * pgS0 * p->nd0p;
		f32* bv41 = r_bv41 + (bi) * pgS0 * p->nd0p;
		f32* bv39 = r_bv39 + (bi) * pgS0 * p->nd0p;
		f32* bv53 = r_bv53 + (bi) * pgS0 * p->nd0p;
		f32* bv55 = r_bv55 + (bi) * pgS0 * p->nd0p;
		f32* bv57 = r_bv57 + (bi) * pgS0 * p->nd0p;
		f32* bv54 = r_bv54 + (bi) * pgS0 * p->nd0p;
		f32* bv56 = r_bv56 + (bi) * pgS0 * p->nd0p;
		f32* bv58 = r_bv58 + (bi) * pgS0 * p->nd0p;

		// LOOP  2 [1] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv33[i]) = ((f32x4)(p->v32) * pow((f32x4)(16.0f), min(max(*(f32x4*)(&in2[i]), (f32x4)(0.0f)), (f32x4)(1.0f)))); // 7 Rate
			*(f32x4*)(&bv35[i]) = cos(*(f32x4*)(&bv33[i])); // 8 Rate
			*(f32x4*)(&bv41[i]) = ((f32x4)(1.0f) - *(f32x4*)(&bv35[i])); // 9 Rate
			*(f32x4*)(&bv39[i]) = ((sin(*(f32x4*)(&bv33[i])) * (f32x4)(1.4142135f)) * (f32x4)(0.5f)); // 10 Rate
			*(f32x4*)(&bv53[i]) = ((f32x4)(1.0f) / ((f32x4)(1.0f) + *(f32x4*)(&bv39[i]))); // 11 Rate
			*(f32x4*)(&bv55[i]) = (*(f32x4*)(&bv41[i]) * *(f32x4*)(&bv53[i])); // 12 Rate
			*(f32x4*)(&bv57[i]) = (((f32x4)(-2.0f) * *(f32x4*)(&bv35[i])) * *(f32x4*)(&bv53[i])); // 16 Rate
			*(f32x4*)(&bv54[i]) = ((*(f32x4*)(&bv41[i]) * (f32x4)(0.5f)) * *(f32x4*)(&bv53[i])); // 17 Rate
			*(f32x4*)(&bv56[i]) = ((*(f32x4*)(&bv41[i]) * (f32x4)(0.5f)) * *(f32x4*)(&bv53[i])); // 20 Rate
			*(f32x4*)(&bv58[i]) = (((f32x4)(1.0f) - *(f32x4*)(&bv39[i])) * *(f32x4*)(&bv53[i])); // 21 Rate
		}

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in2 = p->bin2;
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
		f32* in2 = r_in2 + (bi) * p->nd0p;
		f32* bv33 = r_bv33 + (bi) * pgS0 * p->nd0p;
		f32* bv35 = r_bv35 + (bi) * pgS0 * p->nd0p;
		f32* bv41 = r_bv41 + (bi) * pgS0 * p->nd0p;
		f32* bv39 = r_bv39 + (bi) * pgS0 * p->nd0p;
		f32* bv53 = r_bv53 + (bi) * pgS0 * p->nd0p;
		f32* bv55 = r_bv55 + (bi) * pgS0 * p->nd0p;
		f32* bv57 = r_bv57 + (bi) * pgS0 * p->nd0p;
		f32* bv54 = r_bv54 + (bi) * pgS0 * p->nd0p;
		f32* bv56 = r_bv56 + (bi) * pgS0 * p->nd0p;
		f32* bv58 = r_bv58 + (bi) * pgS0 * p->nd0p;

		// LOOP  2 [1] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv33[i]) = ((f32x4)(p->v32) * pow((f32x4)(16.0f), min(max(*(f32x4*)(&in2[i]), (f32x4)(0.0f)), (f32x4)(1.0f)))); // 7 Rate
			*(f32x4*)(&bv35[i]) = cos(*(f32x4*)(&bv33[i])); // 8 Rate
			*(f32x4*)(&bv41[i]) = ((f32x4)(1.0f) - *(f32x4*)(&bv35[i])); // 9 Rate
			*(f32x4*)(&bv39[i]) = ((sin(*(f32x4*)(&bv33[i])) * (f32x4)(1.4142135f)) * (f32x4)(0.5f)); // 10 Rate
			*(f32x4*)(&bv53[i]) = ((f32x4)(1.0f) / ((f32x4)(1.0f) + *(f32x4*)(&bv39[i]))); // 11 Rate
			*(f32x4*)(&bv55[i]) = (*(f32x4*)(&bv41[i]) * *(f32x4*)(&bv53[i])); // 12 Rate
			*(f32x4*)(&bv57[i]) = (((f32x4)(-2.0f) * *(f32x4*)(&bv35[i])) * *(f32x4*)(&bv53[i])); // 16 Rate
			*(f32x4*)(&bv54[i]) = ((*(f32x4*)(&bv41[i]) * (f32x4)(0.5f)) * *(f32x4*)(&bv53[i])); // 17 Rate
			*(f32x4*)(&bv56[i]) = ((*(f32x4*)(&bv41[i]) * (f32x4)(0.5f)) * *(f32x4*)(&bv53[i])); // 20 Rate
			*(f32x4*)(&bv58[i]) = (((f32x4)(1.0f) - *(f32x4*)(&bv39[i])) * *(f32x4*)(&bv53[i])); // 21 Rate
		}

	}
	if (pg1 == 2) {
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv23 = p->bk23;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * p->nd0p;
		f32* bv23 = r_bv23 + (bi) * pgS1 * p->nd0p;

		// LOOP  3 [] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv23[i]) = pow((f32x4)(10.0f), ((f32x4)(0.05f) * *(f32x4*)(&in1[i]))); // 14 Rate
		}

		}
	} else if (pg1 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv23 = p->bk23;
		f32* in1 = r_in1 + (bi) * p->nd0p;
		f32* bv23 = r_bv23 + (bi) * pgS1 * p->nd0p;

		// LOOP  3 [] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv23[i]) = pow((f32x4)(10.0f), ((f32x4)(0.05f) * *(f32x4*)(&in1[i]))); // 14 Rate
		}

	}
	{
	f32* __restrict r_in0 = p->bin0;
	f32* __restrict r_in3 = p->bin3;
	f32* __restrict r_out0 = p->bout0;
	f32* __restrict r_bv55 = p->bk55;
	f32* __restrict r_bv57 = p->bk57;
	f32* __restrict r_bv54 = p->bk54;
	f32* __restrict r_bv56 = p->bk56;
	f32* __restrict r_bv58 = p->bk58;
	f32* __restrict r_bv23 = p->bk23;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * p->nd0p;
		f32* in3 = r_in3 + (bi) * p->nd0p;
		f32* out0 = r_out0 + (bi) * p->nd0p;
		f32* bv55 = r_bv55 + (bi) * pgS0 * p->nd0p;
		f32* bv57 = r_bv57 + (bi) * pgS0 * p->nd0p;
		f32* bv54 = r_bv54 + (bi) * pgS0 * p->nd0p;
		f32* bv56 = r_bv56 + (bi) * pgS0 * p->nd0p;
		f32* bv58 = r_bv58 + (bi) * pgS0 * p->nd0p;
		f32* bv23 = r_bv23 + (bi) * pgS1 * p->nd0p;

		// LOOP  0 [2 3 4] Audio chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			f32x4 v18 = ((*(f32x4*)(&in0[i]) - *(f32x4*)(&p->d0[i])) + ((f32x4)(0.995f) * *(f32x4*)(&p->d1[i]))); // 3 FanOut
			*(f32x4*)(&p->d0[i]) = *(f32x4*)(&in0[i]); // 2 DelayWrite
			*(f32x4*)(&p->d1[i]) = v18; // 4 DelayWrite
			f32x4 v25 = tanh((v18 * *(f32x4*)(&bv23[i]))); // 15 FanOut
			f32x4 v61 = ((*(f32x4*)(&bv54[i]) * v25) + *(f32x4*)(&p->d2[i])); // 18 FanOut
			*(f32x4*)(&p->d2[i]) = (((*(f32x4*)(&bv55[i]) * v25) - (*(f32x4*)(&bv57[i]) * v61)) + *(f32x4*)(&p->d3[i])); // 19 DelayWrite
			*(f32x4*)(&p->d3[i]) = ((*(f32x4*)(&bv56[i]) * v25) - (*(f32x4*)(&bv58[i]) * v61)); // 22 DelayWrite
			*(f32x4*)&out0[i] = (v61 * *(f32x4*)(&in3[i])); // 24 Sink outlet
		}

	}
	}
	u_distortion_g_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_distortion_g_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_distortion_g_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_distortion_g_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_distortion_g_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_distortion_g_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_distortion_g_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_distortion_g_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_distortion_g";
	def.funs = u_distortion_g_funs;
	def.num_ins = 4;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"driveDb", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {-48.0, 48.0, 18.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"tone", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.5, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"level", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.5, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}


static tzpl_SErr u_distortion_g_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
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
	tzpl_ArgDefList list = {1, args, u_distortion_g_shapes, (tzpl_SynthData* (*)(int32_t, const int64_t*))u_distortion_g_allocArgs};
	return list;
}



} // namespace tzplv_u_distortion_g

namespace {
struct u_distortion_Variants {
	tzpl_SynthDef defs[2];
	u_distortion_Variants() {
		defs[0] = tzplv_u_distortion_0::load();
		defs[1] = tzplv_u_distortion_1::load();
	}
};
u_distortion_Variants const& u_distortion_variants() { static u_distortion_Variants v; return v; }
const int64_t u_distortion_variantArgs[2][1] = {
	{1},
	{2},
};
int u_distortion_findVariant(const int64_t* a) {
	for (int k = 0; k < 2; ++k) {
		bool same = true;
		for (int i = 0; i < 1; ++i) same = same && a[i] == u_distortion_variantArgs[k][i];
		if (same) return k;
	}
	return -1;
}
} // namespace

static tzpl_SErr u_distortion_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
	return tzplv_u_distortion_g::loadArgDefs().shapes(a, ins, outs);
}

static tzpl_SynthData* u_distortion_allocArgs(int32_t maxBlock, const int64_t* a) {
	int k = u_distortion_findVariant(a);
	if (k < 0) return tzplv_u_distortion_g::loadArgDefs().alloc(maxBlock, a);
	tzpl_SynthDef const& d = u_distortion_variants().defs[k];
	tzpl_SynthData* p = d.funs.alloc(maxBlock);
	if (p) p->funs = d.funs;
	return p;
}

static tzpl_SynthDef load() {
	tzpl_SynthDef def = u_distortion_variants().defs[0];
	def.name = "u_distortion";
	return def;
}

static tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = {
		{"chans", 1},
	};
	tzpl_ArgDefList list = {1, args, u_distortion_shapes, u_distortion_allocArgs};
	return list;
}

extern "C" const tzpl_StaticPlugin tzplp_u_distortion = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	loadArgDefs,
};
