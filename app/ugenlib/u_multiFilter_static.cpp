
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

// ---- variant 0: u_multiFilter(1)
namespace tzplv_u_multiFilter_0 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_multiFilter_v0_funs;

typedef struct u_multiFilter_v0 {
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
	f32 v4;

	// block buffers (maxBlock rows)
	f32* rc0_x;
	f32* rc0_a;
	f32* rc0_b;
	f32* rc0_w;
	tzpl::dsp::BlockStateSpaceIO<f32, 2, 1, 3> ss0[1];
	u8 ssv0;
	f32* bk10;
	i32* bk25;
	f32* bt14;
	f32* bt18;
	f32* bt21;

	// delays
	f32 d0;
	f32 d1;

	u64 d0_mask;
	u64 d1_mask;
	// parameter groups: cached source versions
	u32 pgv2[1];
	u32 pgv3[1];
	u32 pgv1[1];
	u8 pg_first;

} u_multiFilter_v0;

u_multiFilter_v0* u_multiFilter_v0_alloc(int32_t maxBlock) {
	u_multiFilter_v0* p = (u_multiFilter_v0*)calloc(1, sizeof(u_multiFilter_v0));
	p->funs = u_multiFilter_v0_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bk10 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk25 = (i32*)calloc((size_t)maxBlock * 1, sizeof(i32));
	p->bt14 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt18 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt21 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_x = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_a = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_b = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_w = (f32*)calloc((size_t)maxBlock * 1 + 1, sizeof(f32));
	return p;
}

tzpl_SErr u_multiFilter_v0_free(u_multiFilter_v0* p) {
	tzpl_SErr u_multiFilter_v0_uninit(u_multiFilter_v0* p);
	u_multiFilter_v0_uninit(p);
	free(p->bk10);
	free(p->bk25);
	free(p->bt14);
	free(p->bt18);
	free(p->bt21);
	free(p->rc0_x);
	free(p->rc0_a);
	free(p->rc0_b);
	free(p->rc0_w);
	free(p);
	return tzpl_errNone;
}

static inline void u_multiFilter_v0_gather(u_multiFilter_v0* p, i32 from, i32 count) {
}

static inline void u_multiFilter_v0_scatter(u_multiFilter_v0* p, i32 from, i32 count) {
}

tzpl_SErr u_multiFilter_v0_init(u_multiFilter_v0* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z0[1] = {}; f32* in0 = z0; (void)in0;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;
	static f32 z2[1] = {}; f32* in2 = z2; (void)in2;
	static f32 z3[1] = {}; f32* in3 = z3; (void)in3;

	// LOOP  1 [] Init 1
	p->v4 = (f32)(p->sd); // 2 Rate

	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	memset(p->pgv3, 0xff, sizeof(p->pgv3));
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_multiFilter_v0_uninit(u_multiFilter_v0* p) {
	return tzpl_errNone;
}

tzpl_SErr u_multiFilter_v0_reset(u_multiFilter_v0* p) {
	u_multiFilter_v0_uninit(p);
	u_multiFilter_v0_init(p);
	return tzpl_errNone;
}

void u_multiFilter_v0_process(u_multiFilter_v0* p, i32 off, i32 n) {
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
	u8 pgd3 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[3].isConst[c];
		u32 v = p->ins[3].version[c];
		u8 d = !k ? 2 : (v != p->pgv3[c] ? 1 : 0);
		if (d > pgd3) pgd3 = d;
		p->pgv3[c] = k ? v : 0xffffffffu;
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
	u8 pg1 = std::max<u8>({p->pg_first, pgd3});
	u8 pg2 = std::max<u8>({p->pg_first, pgd1});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	i32 pgS2 = pg2 == 2;
	if (pg0 == 2) {
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_bv10 = p->bk10;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in2 = r_in2 + (bi) * 1;
		f32& bv10 = r_bv10[(bi) * pgS0];

		// LOOP  0 [1] Block 1
		bv10 = (2.0f * tzpl_sinpi(std::min((in2[0] * p->v4), 0.24f))); // 3 Rate

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_bv10 = p->bk10;
		f32* in2 = r_in2 + (bi) * 1;
		f32& bv10 = r_bv10[(bi) * pgS0];

		// LOOP  0 [1] Block 1
		bv10 = (2.0f * tzpl_sinpi(std::min((in2[0] * p->v4), 0.24f))); // 3 Rate

	}
	if (pg2 == 2) {
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	i32* __restrict r_bv25 = p->bk25;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		i32& bv25 = r_bv25[(bi) * pgS2];

		// LOOP  4 [] Block 1
		bv25 = i32(in1[0]); // 13 Rate

		}
	} else if (pg2 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	i32* __restrict r_bv25 = p->bk25;
		f32* in1 = r_in1 + (bi) * 1;
		i32& bv25 = r_bv25[(bi) * pgS2];

		// LOOP  4 [] Block 1
		bv25 = i32(in1[0]); // 13 Rate

	}
	{ // recurrence 0: block state space (2 states, 1 in, 3 out, 1 chans)
	if (pgS0 || pgS1) {
	{
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_in3 = (f32*)p->ins[3].chans[0];
	f32* __restrict r_bv10 = p->bk10;
	f32* __restrict r_v14 = p->bt14;
	f32* __restrict r_v18 = p->bt18;
	f32* __restrict r_v21 = p->bt21;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32* in3 = r_in3 + (bi) * 1;
		f32& bv10 = r_bv10[(bi) * pgS0];
		f32& v14 = r_v14[bi];
		f32& v18 = r_v18[bi];
		f32& v21 = r_v21[bi];

		// LOOP  2 [0 3] Audio 1
		f32 v12 = p->d1; // 4 FanOut
		v14 = (p->d0 + (bv10 * v12)); // 5 FanOut
		p->d0 = v14; // 6
		v18 = ((in0[0] - v14) - (in3[0] * v12)); // 9 FanOut
		v21 = (v12 + (bv10 * v18)); // 10 FanOut
		p->d1 = v21; // 11

	}
	}
	} else {
	{
	f32* __restrict r_in3 = (f32*)p->ins[3].chans[0];
	f32* __restrict r_bv10 = p->bk10;
		i32 bi = off;
		f32* in3 = r_in3 + (bi) * 1;
		f32& bv10 = r_bv10[(bi) * pgS0];
		bool rebuild = !p->ssv0 || pg0 == 1 || pg1 == 1;
		auto step = [&](auto* s, auto const* x, auto* y) {
			using W = std::remove_pointer_t<decltype(s)>;
			(void)x;
			W n0 = W((s[0] + ((bv10) * s[1])));
			W n1 = W((s[1] + ((bv10) * ((x[0] - (s[0] + ((bv10) * s[1]))) - ((in3[0]) * s[1])))));
			y[0] = W((s[0] + ((bv10) * s[1])));
			y[1] = W(((x[0] - (s[0] + ((bv10) * s[1]))) - ((in3[0]) * s[1])));
			y[2] = W((s[1] + ((bv10) * ((x[0] - (s[0] + ((bv10) * s[1]))) - ((in3[0]) * s[1])))));
			s[0] = n0;
			s[1] = n1;
		};
		if (rebuild) p->ss0[0] = tzpl::dsp::BlockStateSpaceIO<f32, 2, 1, 3>::build(step);
		f32 s[2] = {p->d0, p->d1};
		f32 const* xin[1] = {(f32*)p->ins[0].chans[0] + off * 1};
		int xinc[1] = {1};
		f32* yout[3] = {p->bt14 + off * 1, p->bt18 + off * 1, p->bt21 + off * 1};
		int yinc[3] = {1, 1, 1};
		tzpl::dsp::runStateSpaceIO(p->ss0[0], step, s, xin, xinc, yout, yinc, n);
		p->d0 = s[0];
		p->d1 = s[1];
		p->ssv0 = 1;
	}
	}
	}
	{
	f32* __restrict r_out0 = (f32*)p->outs[0].chans[0];
	i32* __restrict r_bv25 = p->bk25;
	f32* __restrict r_v14 = p->bt14;
	f32* __restrict r_v18 = p->bt18;
	f32* __restrict r_v21 = p->bt21;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* out0 = r_out0 + (bi) * 1;
		i32& bv25 = r_bv25[(bi) * pgS2];
		f32& v14 = r_v14[bi];
		f32& v18 = r_v18[bi];
		f32& v21 = r_v21[bi];

		// LOOP  5 [2 4] Audio 1
		out0[0] = sel(bv25, std::array<f32,4>{
			(f32)(v14),
			(f32)(v18),
			(f32)(v21),
			(f32)((v18 + v14))})
		; // 14 Sink outlet

	}
	}
	u_multiFilter_v0_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_multiFilter_v0_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_multiFilter_v0_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_multiFilter_v0_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_multiFilter_v0_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_multiFilter_v0_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_multiFilter_v0_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_multiFilter_v0_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_multiFilter_v0";
	def.funs = u_multiFilter_v0_funs;
	def.num_ins = 4;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"typ", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 3.0, 0.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"freq", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 20000.0, 440.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"rq", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 2.0, 0.7071, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_multiFilter_0

// ---- variant 1: u_multiFilter(2)
namespace tzplv_u_multiFilter_1 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_multiFilter_v1_funs;

typedef struct u_multiFilter_v1 {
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
	f32 v4;

	// block buffers (maxBlock rows)
	f32* rc0_x;
	f32* rc0_a;
	f32* rc0_b;
	f32* rc0_w;
	tzpl::dsp::BlockStateSpaceIO<f32, 2, 1, 3> ss0[2];
	u8 ssv0;
	f32* bk10;
	i32* bk25;
	f32* bt14;
	f32* bt18;
	f32* bt21;

	// delays
	f32 d0[2];
	f32 d1[2];

	u64 d0_mask;
	u64 d1_mask;
	// parameter groups: cached source versions
	u32 pgv2[2];
	u32 pgv3[2];
	u32 pgv1[2];
	u8 pg_first;

} u_multiFilter_v1;

u_multiFilter_v1* u_multiFilter_v1_alloc(int32_t maxBlock) {
	u_multiFilter_v1* p = (u_multiFilter_v1*)calloc(1, sizeof(u_multiFilter_v1));
	p->funs = u_multiFilter_v1_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bin1 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bin2 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk10 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk25 = (i32*)calloc((size_t)maxBlock * 4, sizeof(i32));
	p->bt14 = (f32*)calloc((size_t)maxBlock * 2, sizeof(f32));
	p->bt18 = (f32*)calloc((size_t)maxBlock * 2, sizeof(f32));
	p->bt21 = (f32*)calloc((size_t)maxBlock * 2, sizeof(f32));
	p->rc0_x = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_a = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_b = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_w = (f32*)calloc((size_t)maxBlock * 1 + 1, sizeof(f32));
	return p;
}

tzpl_SErr u_multiFilter_v1_free(u_multiFilter_v1* p) {
	tzpl_SErr u_multiFilter_v1_uninit(u_multiFilter_v1* p);
	u_multiFilter_v1_uninit(p);
	free(p->bin1);
	free(p->bin2);
	free(p->bk10);
	free(p->bk25);
	free(p->bt14);
	free(p->bt18);
	free(p->bt21);
	free(p->rc0_x);
	free(p->rc0_a);
	free(p->rc0_b);
	free(p->rc0_w);
	free(p);
	return tzpl_errNone;
}

static inline void u_multiFilter_v1_gather(u_multiFilter_v1* p, i32 from, i32 count) {
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[1].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin1[i * 4 + c] = src[i];
	}
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[2].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin2[i * 4 + c] = src[i];
	}
}

static inline void u_multiFilter_v1_scatter(u_multiFilter_v1* p, i32 from, i32 count) {
}

tzpl_SErr u_multiFilter_v1_init(u_multiFilter_v1* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in1 = p->bin1; (void)in1;
	f32* in2 = p->bin2; (void)in2;

	// LOOP  1 [] Init 1
	p->v4 = (f32)(p->sd); // 2 Rate

	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	memset(p->pgv3, 0xff, sizeof(p->pgv3));
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_multiFilter_v1_uninit(u_multiFilter_v1* p) {
	return tzpl_errNone;
}

tzpl_SErr u_multiFilter_v1_reset(u_multiFilter_v1* p) {
	u_multiFilter_v1_uninit(p);
	u_multiFilter_v1_init(p);
	return tzpl_errNone;
}

void u_multiFilter_v1_process(u_multiFilter_v1* p, i32 off, i32 n) {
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
	u8 pgd3 = 0;
	for (int c = 0; c < 2; ++c) {
		bool k = p->ins[3].isConst[c];
		u32 v = p->ins[3].version[c];
		u8 d = !k ? 2 : (v != p->pgv3[c] ? 1 : 0);
		if (d > pgd3) pgd3 = d;
		p->pgv3[c] = k ? v : 0xffffffffu;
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
	u8 pg1 = std::max<u8>({p->pg_first, pgd3});
	u8 pg2 = std::max<u8>({p->pg_first, pgd1});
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
	f32* __restrict r_bv10 = p->bk10;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in2 = r_in2 + (bi) * 4;
		f32* bv10 = r_bv10 + (bi) * pgS0 * 4;

		// LOOP  0 [1] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv10[i] = (2.0f * tzpl_sinpi(std::min((in2[i] * p->v4), 0.24f))); // 3 Rate
		}

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_bv10 = p->bk10;
		f32* in2 = r_in2 + (bi) * 4;
		f32* bv10 = r_bv10 + (bi) * pgS0 * 4;

		// LOOP  0 [1] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv10[i] = (2.0f * tzpl_sinpi(std::min((in2[i] * p->v4), 0.24f))); // 3 Rate
		}

	}
	if (pg2 == 2) {
	f32* __restrict r_in1 = p->bin1;
	i32* __restrict r_bv25 = p->bk25;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 4;
		i32* bv25 = r_bv25 + (bi) * pgS2 * 4;

		// LOOP  4 [] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv25[i] = i32(in1[i]); // 13 Rate
		}

		}
	} else if (pg2 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = p->bin1;
	i32* __restrict r_bv25 = p->bk25;
		f32* in1 = r_in1 + (bi) * 4;
		i32* bv25 = r_bv25 + (bi) * pgS2 * 4;

		// LOOP  4 [] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv25[i] = i32(in1[i]); // 13 Rate
		}

	}
	{ // recurrence 0: block state space (2 states, 1 in, 3 out, 2 chans)
	if (pgS0 || pgS1) {
	{
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* const* __restrict r_in3 = (f32* const*)p->ins[3].chans;
	f32* __restrict r_bv10 = p->bk10;
	f32* __restrict r_v14 = p->bt14;
	f32* __restrict r_v18 = p->bt18;
	f32* __restrict r_v21 = p->bt21;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* bv10 = r_bv10 + (bi) * pgS0 * 4;
		f32* v14 = r_v14 + (bi);
		f32* v18 = r_v18 + (bi);
		f32* v21 = r_v21 + (bi);

		// LOOP  2 [0 3] Audio 2
		for (usize i = 0; i < 2; ++i) {
			f32 v12 = p->d1[i]; // 4 FanOut
			v14[(i) * mb] = (p->d0[i] + (bv10[i] * v12)); // 5 FanOut
			p->d0[i] = v14[(i) * mb]; // 6
			v18[(i) * mb] = ((r_in0[i][bi] - v14[(i) * mb]) - (r_in3[i][bi] * v12)); // 9 FanOut
			v21[(i) * mb] = (v12 + (bv10[i] * v18[(i) * mb])); // 10 FanOut
			p->d1[i] = v21[(i) * mb]; // 11
		}

	}
	}
	} else {
	{
	f32* const* __restrict r_in3 = (f32* const*)p->ins[3].chans;
	f32* __restrict r_bv10 = p->bk10;
		i32 bi = off;
		f32* bv10 = r_bv10 + (bi) * pgS0 * 4;
		bool rebuild = !p->ssv0 || pg0 == 1 || pg1 == 1;
		for (int c = 0; c < 2; ++c) {
			auto step = [&](auto* s, auto const* x, auto* y) {
			using W = std::remove_pointer_t<decltype(s)>;
			(void)x;
			W n0 = W((s[0] + ((bv10[c]) * s[1])));
			W n1 = W((s[1] + ((bv10[c]) * ((x[0] - (s[0] + ((bv10[c]) * s[1]))) - ((r_in3[c][bi]) * s[1])))));
			y[0] = W((s[0] + ((bv10[c]) * s[1])));
			y[1] = W(((x[0] - (s[0] + ((bv10[c]) * s[1]))) - ((r_in3[c][bi]) * s[1])));
			y[2] = W((s[1] + ((bv10[c]) * ((x[0] - (s[0] + ((bv10[c]) * s[1]))) - ((r_in3[c][bi]) * s[1])))));
			s[0] = n0;
			s[1] = n1;
			};
			if (rebuild) p->ss0[c] = tzpl::dsp::BlockStateSpaceIO<f32, 2, 1, 3>::build(step);
			f32 s[2] = {p->d0[c], p->d1[c]};
			f32 const* xin[1] = {(f32*)p->ins[0].chans[c] + off};
			int xinc[1] = {1};
			f32* yout[3] = {p->bt14 + c * mb + off, p->bt18 + c * mb + off, p->bt21 + c * mb + off};
			int yinc[3] = {1, 1, 1};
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
	i32* __restrict r_bv25 = p->bk25;
	f32* __restrict r_v14 = p->bt14;
	f32* __restrict r_v18 = p->bt18;
	f32* __restrict r_v21 = p->bt21;
	for (i32 bi = off; bi < off + n; ++bi) {
		i32* bv25 = r_bv25 + (bi) * pgS2 * 4;
		f32* v14 = r_v14 + (bi);
		f32* v18 = r_v18 + (bi);
		f32* v21 = r_v21 + (bi);

		// LOOP  5 [2 4] Audio 2
		for (usize i = 0; i < 2; ++i) {
			r_out0[i][bi] = sel(bv25[i], std::array<f32,4>{
				(f32)(v14[(i) * mb]),
				(f32)(v18[(i) * mb]),
				(f32)(v21[(i) * mb]),
				(f32)((v18[(i) * mb] + v14[(i) * mb]))})
			; // 14 Sink outlet
		}

	}
	}
	u_multiFilter_v1_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_multiFilter_v1_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_multiFilter_v1_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_multiFilter_v1_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_multiFilter_v1_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_multiFilter_v1_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_multiFilter_v1_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_multiFilter_v1_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_multiFilter_v1";
	def.funs = u_multiFilter_v1_funs;
	def.num_ins = 4;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"typ", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 3.0, 0.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"freq", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 20000.0, 440.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"rq", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 2.0, 0.7071, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_multiFilter_1

// ---- the general body: any other arguments
namespace tzplv_u_multiFilter_g {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_multiFilter_g_funs;

typedef struct u_multiFilter_g {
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
	f32 v4;

	// block buffers (maxBlock rows)
	f32* bk10;
	i32* bk25;

	// delays
	f32* d0;
	f32* d1;

	u64 d0_mask;
	u64 d1_mask;
	// parameter groups: cached source versions
	u32* pgv2;
	u32* pgv3;
	u32* pgv1;
	u8 pg_first;

	// sizes that depend on the arguments, and each rounded up to 4
	i32 nd0, nd0p; // chans

} u_multiFilter_g;

static void u_multiFilter_g_release(u_multiFilter_g* p) {
	free(p->bin0);
	free(p->bin1);
	free(p->bin2);
	free(p->bin3);
	free(p->bout0);
	free(p->bk10);
	free(p->bk25);
	free(p->d0);
	free(p->d1);
	free(p->pgv2);
	free(p->pgv3);
	free(p->pgv1);
	free(p);
}

u_multiFilter_g* u_multiFilter_g_allocArgs(int32_t maxBlock, const int64_t* a) {
	u_multiFilter_g* p = (u_multiFilter_g*)calloc(1, sizeof(u_multiFilter_g));
	if (!p) return nullptr;
	p->funs = u_multiFilter_g_funs;
	p->nd0 = (i32)(a[0]); p->nd0p = (p->nd0 + 3) & ~3; // chans
	if (maxBlock < 1) maxBlock = 1;
	bool ok = true;
	ok &= (p->bin0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin1 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin2 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin3 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bout0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk10 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk25 = (i32*)calloc((size_t)maxBlock * p->nd0p, sizeof(i32))) != nullptr;
	ok &= (p->d0 = (decltype(p->d0))voice_calloc((size_t)(p->nd0p), sizeof(*p->d0))) != nullptr;
	ok &= (p->d1 = (decltype(p->d1))voice_calloc((size_t)(p->nd0p), sizeof(*p->d1))) != nullptr;
	ok &= (p->pgv2 = (decltype(p->pgv2))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv2))) != nullptr;
	ok &= (p->pgv3 = (decltype(p->pgv3))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv3))) != nullptr;
	ok &= (p->pgv1 = (decltype(p->pgv1))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv1))) != nullptr;
	if (!ok) { u_multiFilter_g_release(p); return nullptr; }
	return p;
}

u_multiFilter_g* u_multiFilter_g_alloc(int32_t maxBlock) {
	const int64_t a[1] = {1};
	return u_multiFilter_g_allocArgs(maxBlock, a);
}

tzpl_SErr u_multiFilter_g_free(u_multiFilter_g* p) {
	tzpl_SErr u_multiFilter_g_uninit(u_multiFilter_g* p);
	u_multiFilter_g_uninit(p);
	u_multiFilter_g_release(p);
	return tzpl_errNone;
}

static inline void u_multiFilter_g_gather(u_multiFilter_g* p, i32 from, i32 count) {
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, from, count, p->bin0);
	tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd0, p->nd0p, from, count, p->bin1);
	tzpl::dsp::portToBlock((f32* const*)p->ins[2].chans, p->nd0, p->nd0p, from, count, p->bin2);
	tzpl::dsp::portToBlock((f32* const*)p->ins[3].chans, p->nd0, p->nd0p, from, count, p->bin3);
}

static inline void u_multiFilter_g_scatter(u_multiFilter_g* p, i32 from, i32 count) {
	tzpl::dsp::blockToPort(p->bout0, p->nd0, p->nd0p, (f32* const*)p->outs[0].chans, from, count);
}

tzpl_SErr u_multiFilter_g_init(u_multiFilter_g* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in0 = p->bin0; (void)in0;
	f32* in1 = p->bin1; (void)in1;
	f32* in2 = p->bin2; (void)in2;
	f32* in3 = p->bin3; (void)in3;

	// LOOP  1 [] Init 1
	p->v4 = (f32)(p->sd); // 2 Rate

	memset(p->pgv2, 0xff, sizeof(u32) * (size_t)p->nd0);
	memset(p->pgv3, 0xff, sizeof(u32) * (size_t)p->nd0);
	memset(p->pgv1, 0xff, sizeof(u32) * (size_t)p->nd0);
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_multiFilter_g_uninit(u_multiFilter_g* p) {
	return tzpl_errNone;
}

tzpl_SErr u_multiFilter_g_reset(u_multiFilter_g* p) {
	u_multiFilter_g_uninit(p);
	u_multiFilter_g_init(p);
	return tzpl_errNone;
}

void u_multiFilter_g_process(u_multiFilter_g* p, i32 off, i32 n) {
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
	u8 pgd3 = 0;
	for (int c = 0; c < p->nd0; ++c) {
		bool k = p->ins[3].isConst[c];
		u32 v = p->ins[3].version[c];
		u8 d = !k ? 2 : (v != p->pgv3[c] ? 1 : 0);
		if (d > pgd3) pgd3 = d;
		p->pgv3[c] = k ? v : 0xffffffffu;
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
	u8 pg1 = std::max<u8>({p->pg_first, pgd3});
	u8 pg2 = std::max<u8>({p->pg_first, pgd1});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	i32 pgS2 = pg2 == 2;
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, off, n, p->bin0);
	if (p->pg_first || pgd1) tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd0, p->nd0p, off, n, p->bin1);
	if (p->pg_first || pgd2) tzpl::dsp::portToBlock((f32* const*)p->ins[2].chans, p->nd0, p->nd0p, off, n, p->bin2);
	tzpl::dsp::portToBlock((f32* const*)p->ins[3].chans, p->nd0, p->nd0p, off, n, p->bin3);
	if (pg0 == 2) {
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_bv10 = p->bk10;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in2 = r_in2 + (bi) * p->nd0p;
		f32* bv10 = r_bv10 + (bi) * pgS0 * p->nd0p;

		// LOOP  0 [1] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv10[i]) = ((f32x4)(2.0f) * sinpi(min((*(f32x4*)(&in2[i]) * (f32x4)(p->v4)), (f32x4)(0.24f)))); // 3 Rate
		}

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_bv10 = p->bk10;
		f32* in2 = r_in2 + (bi) * p->nd0p;
		f32* bv10 = r_bv10 + (bi) * pgS0 * p->nd0p;

		// LOOP  0 [1] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv10[i]) = ((f32x4)(2.0f) * sinpi(min((*(f32x4*)(&in2[i]) * (f32x4)(p->v4)), (f32x4)(0.24f)))); // 3 Rate
		}

	}
	if (pg2 == 2) {
	f32* __restrict r_in1 = p->bin1;
	i32* __restrict r_bv25 = p->bk25;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * p->nd0p;
		i32* bv25 = r_bv25 + (bi) * pgS2 * p->nd0p;

		// LOOP  4 [] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(i32x4*)(&bv25[i]) = convert<i32>(*(f32x4*)(&in1[i])); // 13 Rate
		}

		}
	} else if (pg2 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = p->bin1;
	i32* __restrict r_bv25 = p->bk25;
		f32* in1 = r_in1 + (bi) * p->nd0p;
		i32* bv25 = r_bv25 + (bi) * pgS2 * p->nd0p;

		// LOOP  4 [] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(i32x4*)(&bv25[i]) = convert<i32>(*(f32x4*)(&in1[i])); // 13 Rate
		}

	}
	{
	f32* __restrict r_in0 = p->bin0;
	f32* __restrict r_in3 = p->bin3;
	f32* __restrict r_out0 = p->bout0;
	f32* __restrict r_bv10 = p->bk10;
	i32* __restrict r_bv25 = p->bk25;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * p->nd0p;
		f32* in3 = r_in3 + (bi) * p->nd0p;
		f32* out0 = r_out0 + (bi) * p->nd0p;
		f32* bv10 = r_bv10 + (bi) * pgS0 * p->nd0p;
		i32* bv25 = r_bv25 + (bi) * pgS2 * p->nd0p;

		// LOOP  2 [0 3 4] Audio chans
		for (usize i = 0; i < (usize)p->nd0; ++i) {
			f32 v12 = p->d1[i]; // 4 FanOut
			f32 v14 = (p->d0[i] + (bv10[i] * v12)); // 5 FanOut
			p->d0[i] = v14; // 6
			f32 v18 = ((in0[i] - v14) - (in3[i] * v12)); // 9 FanOut
			f32 v21 = (v12 + (bv10[i] * v18)); // 10 FanOut
			p->d1[i] = v21; // 11
			out0[i] = sel(bv25[i], std::array<f32,4>{
				(f32)(v14),
				(f32)(v18),
				(f32)(v21),
				(f32)((v18 + v14))})
			; // 14 Sink outlet
		}

	}
	}
	u_multiFilter_g_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_multiFilter_g_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_multiFilter_g_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_multiFilter_g_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_multiFilter_g_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_multiFilter_g_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_multiFilter_g_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_multiFilter_g_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_multiFilter_g";
	def.funs = u_multiFilter_g_funs;
	def.num_ins = 4;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"typ", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 3.0, 0.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"freq", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 20000.0, 440.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"rq", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 2.0, 0.7071, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}


static tzpl_SErr u_multiFilter_g_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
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
	tzpl_ArgDefList list = {1, args, u_multiFilter_g_shapes, (tzpl_SynthData* (*)(int32_t, const int64_t*))u_multiFilter_g_allocArgs};
	return list;
}



} // namespace tzplv_u_multiFilter_g

namespace {
struct u_multiFilter_Variants {
	tzpl_SynthDef defs[2];
	u_multiFilter_Variants() {
		defs[0] = tzplv_u_multiFilter_0::load();
		defs[1] = tzplv_u_multiFilter_1::load();
	}
};
u_multiFilter_Variants const& u_multiFilter_variants() { static u_multiFilter_Variants v; return v; }
const int64_t u_multiFilter_variantArgs[2][1] = {
	{1},
	{2},
};
int u_multiFilter_findVariant(const int64_t* a) {
	for (int k = 0; k < 2; ++k) {
		bool same = true;
		for (int i = 0; i < 1; ++i) same = same && a[i] == u_multiFilter_variantArgs[k][i];
		if (same) return k;
	}
	return -1;
}
} // namespace

static tzpl_SErr u_multiFilter_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
	return tzplv_u_multiFilter_g::loadArgDefs().shapes(a, ins, outs);
}

static tzpl_SynthData* u_multiFilter_allocArgs(int32_t maxBlock, const int64_t* a) {
	int k = u_multiFilter_findVariant(a);
	if (k < 0) return tzplv_u_multiFilter_g::loadArgDefs().alloc(maxBlock, a);
	tzpl_SynthDef const& d = u_multiFilter_variants().defs[k];
	tzpl_SynthData* p = d.funs.alloc(maxBlock);
	if (p) p->funs = d.funs;
	return p;
}

static tzpl_SynthDef load() {
	tzpl_SynthDef def = u_multiFilter_variants().defs[0];
	def.name = "u_multiFilter";
	return def;
}

static tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = {
		{"chans", 1},
	};
	tzpl_ArgDefList list = {1, args, u_multiFilter_shapes, u_multiFilter_allocArgs};
	return list;
}

extern "C" const tzpl_StaticPlugin tzplp_u_multiFilter = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	loadArgDefs,
};
