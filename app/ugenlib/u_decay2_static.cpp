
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

// ---- variant 0: u_decay2(1)
namespace tzplv_u_decay2_0 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_decay2_v0_funs;

typedef struct u_decay2_v0 {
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
	f32 v3;

	// block buffers (maxBlock rows)
	f32* rc0_x;
	f32* rc0_a;
	f32* rc0_b;
	f32* rc0_w;
	tzpl::dsp::BlockStateSpaceIO<f32, 1, 1, 1> ss0[1];
	u8 ssv0;
	f32* rc1_x;
	f32* rc1_a;
	f32* rc1_b;
	f32* rc1_w;
	tzpl::dsp::BlockStateSpaceIO<f32, 1, 1, 1> ss1[1];
	u8 ssv1;
	f32* bk8;
	f32* bk18;
	f32* bt11;
	f32* bt21;

	// delays
	f32 d0;
	f32 d1;

	u64 d0_mask;
	u64 d1_mask;
	// parameter groups: cached source versions
	u32 pgv2[1];
	u32 pgv1[1];
	u8 pg_first;

} u_decay2_v0;

u_decay2_v0* u_decay2_v0_alloc(int32_t maxBlock) {
	u_decay2_v0* p = (u_decay2_v0*)calloc(1, sizeof(u_decay2_v0));
	p->funs = u_decay2_v0_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bk8 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk18 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt11 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt21 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_x = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_a = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_b = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_w = (f32*)calloc((size_t)maxBlock * 1 + 1, sizeof(f32));
	p->rc1_x = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc1_a = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc1_b = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc1_w = (f32*)calloc((size_t)maxBlock * 1 + 1, sizeof(f32));
	return p;
}

tzpl_SErr u_decay2_v0_free(u_decay2_v0* p) {
	tzpl_SErr u_decay2_v0_uninit(u_decay2_v0* p);
	u_decay2_v0_uninit(p);
	free(p->bk8);
	free(p->bk18);
	free(p->bt11);
	free(p->bt21);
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

static inline void u_decay2_v0_gather(u_decay2_v0* p, i32 from, i32 count) {
}

static inline void u_decay2_v0_scatter(u_decay2_v0* p, i32 from, i32 count) {
}

tzpl_SErr u_decay2_v0_init(u_decay2_v0* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z0[1] = {}; f32* in0 = z0; (void)in0;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;
	static f32 z2[1] = {}; f32* in2 = z2; (void)in2;

	// LOOP  2 [] Init 1
	p->v3 = (f32)(p->fs); // 3 Rate

	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_decay2_v0_uninit(u_decay2_v0* p) {
	return tzpl_errNone;
}

tzpl_SErr u_decay2_v0_reset(u_decay2_v0* p) {
	u_decay2_v0_uninit(p);
	u_decay2_v0_init(p);
	return tzpl_errNone;
}

void u_decay2_v0_process(u_decay2_v0* p, i32 off, i32 n) {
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
	u8 pg0 = std::max<u8>({p->pg_first, pgd2});
	u8 pg1 = std::max<u8>({p->pg_first, pgd1});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	if (pg0 == 2) {
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_bv8 = p->bk8;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in2 = r_in2 + (bi) * 1;
		f32& bv8 = r_bv8[(bi) * pgS0];

		// LOOP  1 [2] Block 1
		bv8 = std::pow(0.01f, (1.0f / (in2[0] * p->v3))); // 4 Rate

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_bv8 = p->bk8;
		f32* in2 = r_in2 + (bi) * 1;
		f32& bv8 = r_bv8[(bi) * pgS0];

		// LOOP  1 [2] Block 1
		bv8 = std::pow(0.01f, (1.0f / (in2[0] * p->v3))); // 4 Rate

	}
	if (pg1 == 2) {
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv18 = p->bk18;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv18 = r_bv18[(bi) * pgS1];

		// LOOP  3 [2] Block 1
		bv18 = std::pow(0.01f, (1.0f / (in1[0] * p->v3))); // 8 Rate

		}
	} else if (pg1 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv18 = p->bk18;
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv18 = r_bv18[(bi) * pgS1];

		// LOOP  3 [2] Block 1
		bv18 = std::pow(0.01f, (1.0f / (in1[0] * p->v3))); // 8 Rate

	}
	{ // recurrence 0: block state space (1 states, 1 in, 1 out, 1 chans)
	if (pgS0) {
	{ // recurrence 0: block form (affine)
	f32* __restrict r_x = p->rc0_x;
	f32* __restrict r_a = p->rc0_a;
	f32* __restrict r_b = p->rc0_b;
	f32* __restrict r_w = p->rc0_w + 1;
	{
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_bv8 = p->bk8;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32& bv8 = r_bv8[(bi) * pgS0];
		r_a[bi] = (bv8);
		r_b[bi] = (in0[0]);
	}
	}
	f32 s = p->d0;
	r_w[off - 1] = s;
	tzpl::dsp::scanAffineBlock(r_a + off, 1, r_b + off, 1, r_w + off, n, s);
	{
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_bv8 = p->bk8;
	f32* __restrict r_v11 = p->bt11;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32& bv8 = r_bv8[(bi) * pgS0];
		f32& v11 = r_v11[bi];
		f32 rv = r_w[bi - 1];

		// LOOP  0 [1] Audio 1
		v11 = (in0[0] + (bv8 * rv)); // 5 FanOut

	}
	}
	p->d0 = s;
	}
	} else {
	{
	f32* __restrict r_bv8 = p->bk8;
		i32 bi = off;
		f32& bv8 = r_bv8[(bi) * pgS0];
		bool rebuild = !p->ssv0 || pg0 == 1;
		auto step = [&](auto* s, auto const* x, auto* y) {
			using W = std::remove_pointer_t<decltype(s)>;
			(void)x;
			W n0 = W((x[0] + ((bv8) * s[0])));
			y[0] = W((x[0] + ((bv8) * s[0])));
			s[0] = n0;
		};
		if (rebuild) p->ss0[0] = tzpl::dsp::BlockStateSpaceIO<f32, 1, 1, 1>::build(step);
		f32 s[1] = {p->d0};
		f32 const* xin[1] = {(f32*)p->ins[0].chans[0] + off * 1};
		int xinc[1] = {1};
		f32* yout[1] = {p->bt11 + off * 1};
		int yinc[1] = {1};
		tzpl::dsp::runStateSpaceIO(p->ss0[0], step, s, xin, xinc, yout, yinc, n);
		p->d0 = s[0];
		p->ssv0 = 1;
	}
	}
	}
	{ // recurrence 1: block state space (1 states, 1 in, 1 out, 1 chans)
	if (pgS1) {
	{ // recurrence 1: block form (affine)
	f32* __restrict r_x = p->rc1_x;
	f32* __restrict r_a = p->rc1_a;
	f32* __restrict r_b = p->rc1_b;
	f32* __restrict r_w = p->rc1_w + 1;
	{
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_bv18 = p->bk18;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32& bv18 = r_bv18[(bi) * pgS1];
		r_a[bi] = (bv18);
		r_b[bi] = (in0[0]);
	}
	}
	f32 s = p->d1;
	r_w[off - 1] = s;
	tzpl::dsp::scanAffineBlock(r_a + off, 1, r_b + off, 1, r_w + off, n, s);
	{
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_bv18 = p->bk18;
	f32* __restrict r_v21 = p->bt21;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32& bv18 = r_bv18[(bi) * pgS1];
		f32& v21 = r_v21[bi];
		f32 rv = r_w[bi - 1];

		// LOOP  4 [0 3] Audio 1
		v21 = (in0[0] + (bv18 * rv)); // 9 FanOut

	}
	}
	p->d1 = s;
	}
	} else {
	{
	f32* __restrict r_bv18 = p->bk18;
		i32 bi = off;
		f32& bv18 = r_bv18[(bi) * pgS1];
		bool rebuild = !p->ssv1 || pg1 == 1;
		auto step = [&](auto* s, auto const* x, auto* y) {
			using W = std::remove_pointer_t<decltype(s)>;
			(void)x;
			W n0 = W((x[0] + ((bv18) * s[0])));
			y[0] = W((x[0] + ((bv18) * s[0])));
			s[0] = n0;
		};
		if (rebuild) p->ss1[0] = tzpl::dsp::BlockStateSpaceIO<f32, 1, 1, 1>::build(step);
		f32 s[1] = {p->d1};
		f32 const* xin[1] = {(f32*)p->ins[0].chans[0] + off * 1};
		int xinc[1] = {1};
		f32* yout[1] = {p->bt21 + off * 1};
		int yinc[1] = {1};
		tzpl::dsp::runStateSpaceIO(p->ss1[0], step, s, xin, xinc, yout, yinc, n);
		p->d1 = s[0];
		p->ssv1 = 1;
	}
	}
	}
	{
	f32* __restrict r_out0 = (f32*)p->outs[0].chans[0];
	f32* __restrict r_v11 = p->bt11;
	f32* __restrict r_v21 = p->bt21;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* out0 = r_out0 + (bi) * 1;
		f32& v11 = r_v11[bi];
		f32& v21 = r_v21[bi];

		// LOOP  5 [0 4] Audio 1
		out0[0] = (v11 - v21); // 11 Sink outlet

	}
	}
	u_decay2_v0_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_decay2_v0_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_decay2_v0_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_decay2_v0_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_decay2_v0_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_decay2_v0_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_decay2_v0_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_decay2_v0_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_decay2_v0";
	def.funs = u_decay2_v0_funs;
	def.num_ins = 3;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"atk", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.001, 10.0, 0.1, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"dcy", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.001, 10.0, 0.1, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_decay2_0

// ---- variant 1: u_decay2(2)
namespace tzplv_u_decay2_1 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_decay2_v1_funs;

typedef struct u_decay2_v1 {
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
	f32 v3;

	// block buffers (maxBlock rows)
	f32* rc0_x;
	f32* rc0_a;
	f32* rc0_b;
	f32* rc0_w;
	tzpl::dsp::BlockStateSpaceIO<f32, 1, 1, 1> ss0[2];
	u8 ssv0;
	f32* rc1_x;
	f32* rc1_a;
	f32* rc1_b;
	f32* rc1_w;
	tzpl::dsp::BlockStateSpaceIO<f32, 1, 1, 1> ss1[2];
	u8 ssv1;
	f32* bk8;
	f32* bk18;
	f32* bt11;
	f32* bt21;

	// delays
	f32 d0[2];
	f32 d1[2];

	u64 d0_mask;
	u64 d1_mask;
	// parameter groups: cached source versions
	u32 pgv2[2];
	u32 pgv1[2];
	u8 pg_first;

} u_decay2_v1;

u_decay2_v1* u_decay2_v1_alloc(int32_t maxBlock) {
	u_decay2_v1* p = (u_decay2_v1*)calloc(1, sizeof(u_decay2_v1));
	p->funs = u_decay2_v1_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bin1 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bin2 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk8 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk18 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bt11 = (f32*)calloc((size_t)maxBlock * 2, sizeof(f32));
	p->bt21 = (f32*)calloc((size_t)maxBlock * 2, sizeof(f32));
	p->rc0_x = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_a = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_b = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_w = (f32*)calloc((size_t)maxBlock * 1 + 1, sizeof(f32));
	p->rc1_x = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc1_a = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc1_b = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc1_w = (f32*)calloc((size_t)maxBlock * 1 + 1, sizeof(f32));
	return p;
}

tzpl_SErr u_decay2_v1_free(u_decay2_v1* p) {
	tzpl_SErr u_decay2_v1_uninit(u_decay2_v1* p);
	u_decay2_v1_uninit(p);
	free(p->bin1);
	free(p->bin2);
	free(p->bk8);
	free(p->bk18);
	free(p->bt11);
	free(p->bt21);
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

static inline void u_decay2_v1_gather(u_decay2_v1* p, i32 from, i32 count) {
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[1].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin1[i * 4 + c] = src[i];
	}
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[2].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin2[i * 4 + c] = src[i];
	}
}

static inline void u_decay2_v1_scatter(u_decay2_v1* p, i32 from, i32 count) {
}

tzpl_SErr u_decay2_v1_init(u_decay2_v1* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in1 = p->bin1; (void)in1;
	f32* in2 = p->bin2; (void)in2;

	// LOOP  2 [] Init 1
	p->v3 = (f32)(p->fs); // 3 Rate

	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_decay2_v1_uninit(u_decay2_v1* p) {
	return tzpl_errNone;
}

tzpl_SErr u_decay2_v1_reset(u_decay2_v1* p) {
	u_decay2_v1_uninit(p);
	u_decay2_v1_init(p);
	return tzpl_errNone;
}

void u_decay2_v1_process(u_decay2_v1* p, i32 off, i32 n) {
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
	u8 pg0 = std::max<u8>({p->pg_first, pgd2});
	u8 pg1 = std::max<u8>({p->pg_first, pgd1});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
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
	f32* __restrict r_bv8 = p->bk8;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in2 = r_in2 + (bi) * 4;
		f32* bv8 = r_bv8 + (bi) * pgS0 * 4;

		// LOOP  1 [2] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv8[i] = std::pow(0.01f, (1.0f / (in2[i] * p->v3))); // 4 Rate
		}

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_bv8 = p->bk8;
		f32* in2 = r_in2 + (bi) * 4;
		f32* bv8 = r_bv8 + (bi) * pgS0 * 4;

		// LOOP  1 [2] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv8[i] = std::pow(0.01f, (1.0f / (in2[i] * p->v3))); // 4 Rate
		}

	}
	if (pg1 == 2) {
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv18 = p->bk18;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 4;
		f32* bv18 = r_bv18 + (bi) * pgS1 * 4;

		// LOOP  3 [2] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv18[i] = std::pow(0.01f, (1.0f / (in1[i] * p->v3))); // 8 Rate
		}

		}
	} else if (pg1 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv18 = p->bk18;
		f32* in1 = r_in1 + (bi) * 4;
		f32* bv18 = r_bv18 + (bi) * pgS1 * 4;

		// LOOP  3 [2] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv18[i] = std::pow(0.01f, (1.0f / (in1[i] * p->v3))); // 8 Rate
		}

	}
	{ // recurrence 0: block state space (1 states, 1 in, 1 out, 2 chans)
	if (pgS0) {
	{
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* __restrict r_bv8 = p->bk8;
	f32* __restrict r_v11 = p->bt11;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* bv8 = r_bv8 + (bi) * pgS0 * 4;
		f32* v11 = r_v11 + (bi);

		// LOOP  0 [1] Audio 2
		for (usize i = 0; i < 2; ++i) {
			v11[(i) * mb] = (r_in0[i][bi] + (bv8[i] * p->d0[i])); // 5 FanOut
			p->d0[i] = v11[(i) * mb]; // 6
		}

	}
	}
	} else {
	{
	f32* __restrict r_bv8 = p->bk8;
		i32 bi = off;
		f32* bv8 = r_bv8 + (bi) * pgS0 * 4;
		bool rebuild = !p->ssv0 || pg0 == 1;
		for (int c = 0; c < 2; ++c) {
			auto step = [&](auto* s, auto const* x, auto* y) {
			using W = std::remove_pointer_t<decltype(s)>;
			(void)x;
			W n0 = W((x[0] + ((bv8[c]) * s[0])));
			y[0] = W((x[0] + ((bv8[c]) * s[0])));
			s[0] = n0;
			};
			if (rebuild) p->ss0[c] = tzpl::dsp::BlockStateSpaceIO<f32, 1, 1, 1>::build(step);
			f32 s[1] = {p->d0[c]};
			f32 const* xin[1] = {(f32*)p->ins[0].chans[c] + off};
			int xinc[1] = {1};
			f32* yout[1] = {p->bt11 + c * mb + off};
			int yinc[1] = {1};
			tzpl::dsp::runStateSpaceIO(p->ss0[c], step, s, xin, xinc, yout, yinc, n);
			p->d0[c] = s[0];
		}
		p->ssv0 = 1;
	}
	}
	}
	{ // recurrence 1: block state space (1 states, 1 in, 1 out, 2 chans)
	if (pgS1) {
	{
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* __restrict r_bv18 = p->bk18;
	f32* __restrict r_v21 = p->bt21;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* bv18 = r_bv18 + (bi) * pgS1 * 4;
		f32* v21 = r_v21 + (bi);

		// LOOP  4 [0 3] Audio 2
		for (usize i = 0; i < 2; ++i) {
			v21[(i) * mb] = (r_in0[i][bi] + (bv18[i] * p->d1[i])); // 9 FanOut
			p->d1[i] = v21[(i) * mb]; // 10
		}

	}
	}
	} else {
	{
	f32* __restrict r_bv18 = p->bk18;
		i32 bi = off;
		f32* bv18 = r_bv18 + (bi) * pgS1 * 4;
		bool rebuild = !p->ssv1 || pg1 == 1;
		for (int c = 0; c < 2; ++c) {
			auto step = [&](auto* s, auto const* x, auto* y) {
			using W = std::remove_pointer_t<decltype(s)>;
			(void)x;
			W n0 = W((x[0] + ((bv18[c]) * s[0])));
			y[0] = W((x[0] + ((bv18[c]) * s[0])));
			s[0] = n0;
			};
			if (rebuild) p->ss1[c] = tzpl::dsp::BlockStateSpaceIO<f32, 1, 1, 1>::build(step);
			f32 s[1] = {p->d1[c]};
			f32 const* xin[1] = {(f32*)p->ins[0].chans[c] + off};
			int xinc[1] = {1};
			f32* yout[1] = {p->bt21 + c * mb + off};
			int yinc[1] = {1};
			tzpl::dsp::runStateSpaceIO(p->ss1[c], step, s, xin, xinc, yout, yinc, n);
			p->d1[c] = s[0];
		}
		p->ssv1 = 1;
	}
	}
	}
	{
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f32* __restrict r_v11 = p->bt11;
	f32* __restrict r_v21 = p->bt21;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* v11 = r_v11 + (bi);
		f32* v21 = r_v21 + (bi);

		// LOOP  5 [0 4] Audio 2
		for (usize i = 0; i < 2; ++i) {
			r_out0[i][bi] = (v11[(i) * mb] - v21[(i) * mb]); // 11 Sink outlet
		}

	}
	}
	u_decay2_v1_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_decay2_v1_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_decay2_v1_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_decay2_v1_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_decay2_v1_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_decay2_v1_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_decay2_v1_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_decay2_v1_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_decay2_v1";
	def.funs = u_decay2_v1_funs;
	def.num_ins = 3;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"atk", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.001, 10.0, 0.1, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"dcy", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.001, 10.0, 0.1, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_decay2_1

// ---- the general body: any other arguments
namespace tzplv_u_decay2_g {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_decay2_g_funs;

typedef struct u_decay2_g {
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
	f32* bout0;

	// instance variables
	f32 v3;

	// block buffers (maxBlock rows)
	f32* bk8;
	f32* bk18;

	// delays
	f32* d0;
	f32* d1;

	u64 d0_mask;
	u64 d1_mask;
	// parameter groups: cached source versions
	u32* pgv2;
	u32* pgv1;
	u8 pg_first;

	// sizes that depend on the arguments, and each rounded up to 4
	i32 nd0, nd0p; // chans

} u_decay2_g;

static void u_decay2_g_release(u_decay2_g* p) {
	free(p->bin0);
	free(p->bin1);
	free(p->bin2);
	free(p->bout0);
	free(p->bk8);
	free(p->bk18);
	free(p->d0);
	free(p->d1);
	free(p->pgv2);
	free(p->pgv1);
	free(p);
}

u_decay2_g* u_decay2_g_allocArgs(int32_t maxBlock, const int64_t* a) {
	u_decay2_g* p = (u_decay2_g*)calloc(1, sizeof(u_decay2_g));
	if (!p) return nullptr;
	p->funs = u_decay2_g_funs;
	p->nd0 = (i32)(a[0]); p->nd0p = (p->nd0 + 3) & ~3; // chans
	if (maxBlock < 1) maxBlock = 1;
	bool ok = true;
	ok &= (p->bin0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin1 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin2 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bout0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk8 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk18 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->d0 = (decltype(p->d0))voice_calloc((size_t)(p->nd0p), sizeof(*p->d0))) != nullptr;
	ok &= (p->d1 = (decltype(p->d1))voice_calloc((size_t)(p->nd0p), sizeof(*p->d1))) != nullptr;
	ok &= (p->pgv2 = (decltype(p->pgv2))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv2))) != nullptr;
	ok &= (p->pgv1 = (decltype(p->pgv1))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv1))) != nullptr;
	if (!ok) { u_decay2_g_release(p); return nullptr; }
	return p;
}

u_decay2_g* u_decay2_g_alloc(int32_t maxBlock) {
	const int64_t a[1] = {1};
	return u_decay2_g_allocArgs(maxBlock, a);
}

tzpl_SErr u_decay2_g_free(u_decay2_g* p) {
	tzpl_SErr u_decay2_g_uninit(u_decay2_g* p);
	u_decay2_g_uninit(p);
	u_decay2_g_release(p);
	return tzpl_errNone;
}

static inline void u_decay2_g_gather(u_decay2_g* p, i32 from, i32 count) {
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, from, count, p->bin0);
	tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd0, p->nd0p, from, count, p->bin1);
	tzpl::dsp::portToBlock((f32* const*)p->ins[2].chans, p->nd0, p->nd0p, from, count, p->bin2);
}

static inline void u_decay2_g_scatter(u_decay2_g* p, i32 from, i32 count) {
	tzpl::dsp::blockToPort(p->bout0, p->nd0, p->nd0p, (f32* const*)p->outs[0].chans, from, count);
}

tzpl_SErr u_decay2_g_init(u_decay2_g* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in0 = p->bin0; (void)in0;
	f32* in1 = p->bin1; (void)in1;
	f32* in2 = p->bin2; (void)in2;

	// LOOP  2 [] Init 1
	p->v3 = (f32)(p->fs); // 3 Rate

	memset(p->pgv2, 0xff, sizeof(u32) * (size_t)p->nd0);
	memset(p->pgv1, 0xff, sizeof(u32) * (size_t)p->nd0);
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_decay2_g_uninit(u_decay2_g* p) {
	return tzpl_errNone;
}

tzpl_SErr u_decay2_g_reset(u_decay2_g* p) {
	u_decay2_g_uninit(p);
	u_decay2_g_init(p);
	return tzpl_errNone;
}

void u_decay2_g_process(u_decay2_g* p, i32 off, i32 n) {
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
	u8 pg0 = std::max<u8>({p->pg_first, pgd2});
	u8 pg1 = std::max<u8>({p->pg_first, pgd1});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, off, n, p->bin0);
	if (p->pg_first || pgd1) tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd0, p->nd0p, off, n, p->bin1);
	if (p->pg_first || pgd2) tzpl::dsp::portToBlock((f32* const*)p->ins[2].chans, p->nd0, p->nd0p, off, n, p->bin2);
	if (pg0 == 2) {
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_bv8 = p->bk8;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in2 = r_in2 + (bi) * p->nd0p;
		f32* bv8 = r_bv8 + (bi) * pgS0 * p->nd0p;

		// LOOP  1 [2] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv8[i]) = pow((f32x4)(0.01f), ((f32x4)(1.0f) / (*(f32x4*)(&in2[i]) * (f32x4)(p->v3)))); // 4 Rate
		}

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_bv8 = p->bk8;
		f32* in2 = r_in2 + (bi) * p->nd0p;
		f32* bv8 = r_bv8 + (bi) * pgS0 * p->nd0p;

		// LOOP  1 [2] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv8[i]) = pow((f32x4)(0.01f), ((f32x4)(1.0f) / (*(f32x4*)(&in2[i]) * (f32x4)(p->v3)))); // 4 Rate
		}

	}
	if (pg1 == 2) {
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv18 = p->bk18;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * p->nd0p;
		f32* bv18 = r_bv18 + (bi) * pgS1 * p->nd0p;

		// LOOP  3 [2] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv18[i]) = pow((f32x4)(0.01f), ((f32x4)(1.0f) / (*(f32x4*)(&in1[i]) * (f32x4)(p->v3)))); // 8 Rate
		}

		}
	} else if (pg1 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv18 = p->bk18;
		f32* in1 = r_in1 + (bi) * p->nd0p;
		f32* bv18 = r_bv18 + (bi) * pgS1 * p->nd0p;

		// LOOP  3 [2] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv18[i]) = pow((f32x4)(0.01f), ((f32x4)(1.0f) / (*(f32x4*)(&in1[i]) * (f32x4)(p->v3)))); // 8 Rate
		}

	}
	{
	f32* __restrict r_in0 = p->bin0;
	f32* __restrict r_out0 = p->bout0;
	f32* __restrict r_bv8 = p->bk8;
	f32* __restrict r_bv18 = p->bk18;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * p->nd0p;
		f32* out0 = r_out0 + (bi) * p->nd0p;
		f32* bv8 = r_bv8 + (bi) * pgS0 * p->nd0p;
		f32* bv18 = r_bv18 + (bi) * pgS1 * p->nd0p;

		// LOOP  0 [1 3] Audio chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			f32x4 v11 = (*(f32x4*)(&in0[i]) + (*(f32x4*)(&bv8[i]) * *(f32x4*)(&p->d0[i]))); // 5 FanOut
			*(f32x4*)(&p->d0[i]) = v11; // 6 DelayWrite
			f32x4 v21 = (*(f32x4*)(&in0[i]) + (*(f32x4*)(&bv18[i]) * *(f32x4*)(&p->d1[i]))); // 9 FanOut
			*(f32x4*)(&p->d1[i]) = v21; // 10 DelayWrite
			*(f32x4*)&out0[i] = (v11 - v21); // 11 Sink outlet
		}

	}
	}
	u_decay2_g_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_decay2_g_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_decay2_g_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_decay2_g_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_decay2_g_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_decay2_g_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_decay2_g_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_decay2_g_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_decay2_g";
	def.funs = u_decay2_g_funs;
	def.num_ins = 3;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"atk", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.001, 10.0, 0.1, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"dcy", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.001, 10.0, 0.1, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}


static tzpl_SErr u_decay2_g_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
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
	tzpl_ArgDefList list = {1, args, u_decay2_g_shapes, (tzpl_SynthData* (*)(int32_t, const int64_t*))u_decay2_g_allocArgs};
	return list;
}



} // namespace tzplv_u_decay2_g

namespace {
struct u_decay2_Variants {
	tzpl_SynthDef defs[2];
	u_decay2_Variants() {
		defs[0] = tzplv_u_decay2_0::load();
		defs[1] = tzplv_u_decay2_1::load();
	}
};
u_decay2_Variants const& u_decay2_variants() { static u_decay2_Variants v; return v; }
const int64_t u_decay2_variantArgs[2][1] = {
	{1},
	{2},
};
int u_decay2_findVariant(const int64_t* a) {
	for (int k = 0; k < 2; ++k) {
		bool same = true;
		for (int i = 0; i < 1; ++i) same = same && a[i] == u_decay2_variantArgs[k][i];
		if (same) return k;
	}
	return -1;
}
} // namespace

static tzpl_SErr u_decay2_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
	return tzplv_u_decay2_g::loadArgDefs().shapes(a, ins, outs);
}

static tzpl_SynthData* u_decay2_allocArgs(int32_t maxBlock, const int64_t* a) {
	int k = u_decay2_findVariant(a);
	if (k < 0) return tzplv_u_decay2_g::loadArgDefs().alloc(maxBlock, a);
	tzpl_SynthDef const& d = u_decay2_variants().defs[k];
	tzpl_SynthData* p = d.funs.alloc(maxBlock);
	if (p) p->funs = d.funs;
	return p;
}

static tzpl_SynthDef load() {
	tzpl_SynthDef def = u_decay2_variants().defs[0];
	def.name = "u_decay2";
	return def;
}

static tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = {
		{"chans", 1},
	};
	tzpl_ArgDefList list = {1, args, u_decay2_shapes, u_decay2_allocArgs};
	return list;
}

extern "C" const tzpl_StaticPlugin tzplp_u_decay2 = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	loadArgDefs,
};
