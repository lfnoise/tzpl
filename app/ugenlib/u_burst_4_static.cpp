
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

// ---- variant 0: u_burst_4(1)
namespace tzplv_u_burst_4_0 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_burst_4_v0_funs;

typedef struct u_burst_4_v0 {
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
	f32 v8;

	// block buffers (maxBlock rows)
	f32* bk14;
	f32* bk34;
	f32* bk37;

	// delays
	f32 d0;
	f32 d1;

	u64 d0_mask;
	u64 d1_mask;
	// parameter groups: cached source versions
	u32 pgv1[1];
	u32 pgv2[1];
	u32 pgv3[1];
	u8 pg_first;

} u_burst_4_v0;

u_burst_4_v0* u_burst_4_v0_alloc(int32_t maxBlock) {
	u_burst_4_v0* p = (u_burst_4_v0*)calloc(1, sizeof(u_burst_4_v0));
	p->funs = u_burst_4_v0_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bk14 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk34 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk37 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	return p;
}

tzpl_SErr u_burst_4_v0_free(u_burst_4_v0* p) {
	tzpl_SErr u_burst_4_v0_uninit(u_burst_4_v0* p);
	u_burst_4_v0_uninit(p);
	free(p->bk14);
	free(p->bk34);
	free(p->bk37);
	free(p);
	return tzpl_errNone;
}

static inline void u_burst_4_v0_gather(u_burst_4_v0* p, i32 from, i32 count) {
}

static inline void u_burst_4_v0_scatter(u_burst_4_v0* p, i32 from, i32 count) {
}

tzpl_SErr u_burst_4_v0_init(u_burst_4_v0* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z0[1] = {}; f32* in0 = z0; (void)in0;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;
	static f32 z2[1] = {}; f32* in2 = z2; (void)in2;
	static f32 z3[1] = {}; f32* in3 = z3; (void)in3;

	// LOOP  1 [] Init 1
	p->v8 = (1.0f / (f32)(p->fs)); // 2 Rate

	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	memset(p->pgv3, 0xff, sizeof(p->pgv3));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_burst_4_v0_uninit(u_burst_4_v0* p) {
	return tzpl_errNone;
}

tzpl_SErr u_burst_4_v0_reset(u_burst_4_v0* p) {
	u_burst_4_v0_uninit(p);
	u_burst_4_v0_init(p);
	return tzpl_errNone;
}

void u_burst_4_v0_process(u_burst_4_v0* p, i32 off, i32 n) {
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
	u8 pgd3 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[3].isConst[c];
		u32 v = p->ins[3].version[c];
		u8 d = !k ? 2 : (v != p->pgv3[c] ? 1 : 0);
		if (d > pgd3) pgd3 = d;
		p->pgv3[c] = k ? v : 0xffffffffu;
	}
	u8 pg0 = std::max<u8>({p->pg_first, pgd1});
	u8 pg1 = std::max<u8>({p->pg_first, pgd2});
	u8 pg2 = std::max<u8>({p->pg_first, pgd3});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	i32 pgS2 = pg2 == 2;
	if (pg0 == 2) {
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv14 = p->bk14;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv14 = r_bv14[(bi) * pgS0];

		// LOOP  2 [1] Block 1
		bv14 = -(p->v8 / in1[0]); // 4 Rate

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv14 = p->bk14;
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv14 = r_bv14[(bi) * pgS0];

		// LOOP  2 [1] Block 1
		bv14 = -(p->v8 / in1[0]); // 4 Rate

	}
	if (pg2 == 2) {
	f32* __restrict r_in3 = (f32*)p->ins[3].chans[0];
	f32* __restrict r_bv34 = p->bk34;
	f32* __restrict r_bv37 = p->bk37;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in3 = r_in3 + (bi) * 1;
		f32& bv34 = r_bv34[(bi) * pgS2];
		f32& bv37 = r_bv37[(bi) * pgS2];

		// LOOP  4 [] Block 1
		bv34 = (in3[0] * 2.0f); // 10 Rate
		bv37 = -in3[0]; // 11 Rate

		}
	} else if (pg2 == 1) {
		i32 bi = off;
	f32* __restrict r_in3 = (f32*)p->ins[3].chans[0];
	f32* __restrict r_bv34 = p->bk34;
	f32* __restrict r_bv37 = p->bk37;
		f32* in3 = r_in3 + (bi) * 1;
		f32& bv34 = r_bv34[(bi) * pgS2];
		f32& bv37 = r_bv37[(bi) * pgS2];

		// LOOP  4 [] Block 1
		bv34 = (in3[0] * 2.0f); // 10 Rate
		bv37 = -in3[0]; // 11 Rate

	}
	{
	f32 l_d0 = p->d0;
	f32 l_d1 = p->d1;
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_in3 = (f32*)p->ins[3].chans[0];
	f32* __restrict r_out0 = (f32*)p->outs[0].chans[0];
	f32* __restrict r_bv14 = p->bk14;
	f32* __restrict r_bv34 = p->bk34;
	f32* __restrict r_bv37 = p->bk37;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32* in2 = r_in2 + (bi) * 1;
		f32* in3 = r_in3 + (bi) * 1;
		f32* out0 = r_out0 + (bi) * 1;
		f32& bv14 = r_bv14[(bi) * pgS0];
		f32& bv34 = r_bv34[(bi) * pgS2];
		f32& bv37 = r_bv37[(bi) * pgS2];

		// LOOP  0 [2 3 4] Audio 1
		f32 v19 = ((in0[0] > 0.0f) ? 1.0f : std::max(0.0f, (bv14 + l_d0))); // 5 FanOut
		l_d0 = v19; // 6
		f32 v25 = ((v19 != 0.0f) * (1.0f - v19)); // 9 FanOut
		f32 v43 = (in2[0] * ((in3[0] * v25) / ((((bv34 * v25) + bv37) - v25) + 1.0f))); // 12 FanOut
		f32 v45 = (v43 - std::floor(v43)); // 13 FanOut
		out0[0] = (std::abs((v45 - l_d1)) > 0.5f); // 15 Sink outlet
		l_d1 = v45; // 14

	}
	p->d0 = l_d0;
	p->d1 = l_d1;
	}
	u_burst_4_v0_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_burst_4_v0_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_burst_4_v0_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_burst_4_v0_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_burst_4_v0_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_burst_4_v0_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_burst_4_v0_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_burst_4_v0_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_burst_4_v0";
	def.funs = u_burst_4_v0_funs;
	def.num_ins = 4;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"trig", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"dur", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.001, 10.0, 0.1, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"n", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {1.0, 64.0, 4.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"w", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.5, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_burst_4_0

// ---- variant 1: u_burst_4(2)
namespace tzplv_u_burst_4_1 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_burst_4_v1_funs;

typedef struct u_burst_4_v1 {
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
	f32* bin3;

	// instance variables
	f32 v8;

	// block buffers (maxBlock rows)
	f32* bk14;
	f32* bk34;
	f32* bk37;

	// delays
	f32 d0[2];
	f32 d1[2];

	u64 d0_mask;
	u64 d1_mask;
	// parameter groups: cached source versions
	u32 pgv1[2];
	u32 pgv2[2];
	u32 pgv3[2];
	u8 pg_first;

} u_burst_4_v1;

u_burst_4_v1* u_burst_4_v1_alloc(int32_t maxBlock) {
	u_burst_4_v1* p = (u_burst_4_v1*)calloc(1, sizeof(u_burst_4_v1));
	p->funs = u_burst_4_v1_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bin1 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bin3 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk14 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk34 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk37 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	return p;
}

tzpl_SErr u_burst_4_v1_free(u_burst_4_v1* p) {
	tzpl_SErr u_burst_4_v1_uninit(u_burst_4_v1* p);
	u_burst_4_v1_uninit(p);
	free(p->bin1);
	free(p->bin3);
	free(p->bk14);
	free(p->bk34);
	free(p->bk37);
	free(p);
	return tzpl_errNone;
}

static inline void u_burst_4_v1_gather(u_burst_4_v1* p, i32 from, i32 count) {
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[1].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin1[i * 4 + c] = src[i];
	}
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[3].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin3[i * 4 + c] = src[i];
	}
}

static inline void u_burst_4_v1_scatter(u_burst_4_v1* p, i32 from, i32 count) {
}

tzpl_SErr u_burst_4_v1_init(u_burst_4_v1* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in1 = p->bin1; (void)in1;
	f32* in3 = p->bin3; (void)in3;

	// LOOP  1 [] Init 1
	p->v8 = (1.0f / (f32)(p->fs)); // 2 Rate

	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	memset(p->pgv3, 0xff, sizeof(p->pgv3));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_burst_4_v1_uninit(u_burst_4_v1* p) {
	return tzpl_errNone;
}

tzpl_SErr u_burst_4_v1_reset(u_burst_4_v1* p) {
	u_burst_4_v1_uninit(p);
	u_burst_4_v1_init(p);
	return tzpl_errNone;
}

void u_burst_4_v1_process(u_burst_4_v1* p, i32 off, i32 n) {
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
	u8 pgd3 = 0;
	for (int c = 0; c < 2; ++c) {
		bool k = p->ins[3].isConst[c];
		u32 v = p->ins[3].version[c];
		u8 d = !k ? 2 : (v != p->pgv3[c] ? 1 : 0);
		if (d > pgd3) pgd3 = d;
		p->pgv3[c] = k ? v : 0xffffffffu;
	}
	u8 pg0 = std::max<u8>({p->pg_first, pgd1});
	u8 pg1 = std::max<u8>({p->pg_first, pgd2});
	u8 pg2 = std::max<u8>({p->pg_first, pgd3});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	i32 pgS2 = pg2 == 2;
	if (p->pg_first || pgd1) for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[1].chans[c];
		for (i32 i = off; i < off + n; ++i) p->bin1[i * 4 + c] = src[i];
	}
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[3].chans[c];
		for (i32 i = off; i < off + n; ++i) p->bin3[i * 4 + c] = src[i];
	}
	if (pg0 == 2) {
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv14 = p->bk14;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 4;
		f32* bv14 = r_bv14 + (bi) * pgS0 * 4;

		// LOOP  2 [1] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv14[i] = -(p->v8 / in1[i]); // 4 Rate
		}

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv14 = p->bk14;
		f32* in1 = r_in1 + (bi) * 4;
		f32* bv14 = r_bv14 + (bi) * pgS0 * 4;

		// LOOP  2 [1] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv14[i] = -(p->v8 / in1[i]); // 4 Rate
		}

	}
	if (pg2 == 2) {
	f32* __restrict r_in3 = p->bin3;
	f32* __restrict r_bv34 = p->bk34;
	f32* __restrict r_bv37 = p->bk37;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in3 = r_in3 + (bi) * 4;
		f32* bv34 = r_bv34 + (bi) * pgS2 * 4;
		f32* bv37 = r_bv37 + (bi) * pgS2 * 4;

		// LOOP  4 [] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv34[i] = (in3[i] * 2.0f); // 10 Rate
			bv37[i] = -in3[i]; // 11 Rate
		}

		}
	} else if (pg2 == 1) {
		i32 bi = off;
	f32* __restrict r_in3 = p->bin3;
	f32* __restrict r_bv34 = p->bk34;
	f32* __restrict r_bv37 = p->bk37;
		f32* in3 = r_in3 + (bi) * 4;
		f32* bv34 = r_bv34 + (bi) * pgS2 * 4;
		f32* bv37 = r_bv37 + (bi) * pgS2 * 4;

		// LOOP  4 [] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv34[i] = (in3[i] * 2.0f); // 10 Rate
			bv37[i] = -in3[i]; // 11 Rate
		}

	}
	{
	alignas(32) f32 l_d0[2]; std::memcpy(l_d0, p->d0, sizeof l_d0);
	alignas(32) f32 l_d1[2]; std::memcpy(l_d1, p->d1, sizeof l_d1);
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* const* __restrict r_in2 = (f32* const*)p->ins[2].chans;
	f32* __restrict r_in3 = p->bin3;
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f32* __restrict r_bv14 = p->bk14;
	f32* __restrict r_bv34 = p->bk34;
	f32* __restrict r_bv37 = p->bk37;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in3 = r_in3 + (bi) * 4;
		f32* bv14 = r_bv14 + (bi) * pgS0 * 4;
		f32* bv34 = r_bv34 + (bi) * pgS2 * 4;
		f32* bv37 = r_bv37 + (bi) * pgS2 * 4;

		// LOOP  0 [2 3 4] Audio 2
		for (usize i = 0; i < 2; ++i) {
			f32 v19 = ((r_in0[i][bi] > 0.0f) ? 1.0f : std::max(0.0f, (bv14[i] + l_d0[i]))); // 5 FanOut
			l_d0[i] = v19; // 6
			f32 v25 = ((v19 != 0.0f) * (1.0f - v19)); // 9 FanOut
			f32 v43 = (r_in2[i][bi] * ((in3[i] * v25) / ((((bv34[i] * v25) + bv37[i]) - v25) + 1.0f))); // 12 FanOut
			f32 v45 = (v43 - std::floor(v43)); // 13 FanOut
			r_out0[i][bi] = (std::abs((v45 - l_d1[i])) > 0.5f); // 15 Sink outlet
			l_d1[i] = v45; // 14
		}

	}
	std::memcpy(p->d0, l_d0, sizeof l_d0);
	std::memcpy(p->d1, l_d1, sizeof l_d1);
	}
	u_burst_4_v1_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_burst_4_v1_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_burst_4_v1_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_burst_4_v1_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_burst_4_v1_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_burst_4_v1_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_burst_4_v1_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_burst_4_v1_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_burst_4_v1";
	def.funs = u_burst_4_v1_funs;
	def.num_ins = 4;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"trig", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"dur", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.001, 10.0, 0.1, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"n", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {1.0, 64.0, 4.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"w", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.5, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_burst_4_1

// ---- the general body: any other arguments
namespace tzplv_u_burst_4_g {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_burst_4_g_funs;

typedef struct u_burst_4_g {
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
	f32 v8;

	// block buffers (maxBlock rows)
	f32* bk14;
	f32* bk34;
	f32* bk37;

	// delays
	f32* d0;
	f32* d1;

	u64 d0_mask;
	u64 d1_mask;
	// parameter groups: cached source versions
	u32* pgv1;
	u32* pgv2;
	u32* pgv3;
	u8 pg_first;

	// sizes that depend on the arguments, and each rounded up to 4
	i32 nd0, nd0p; // chans

} u_burst_4_g;

static void u_burst_4_g_release(u_burst_4_g* p) {
	free(p->bin0);
	free(p->bin1);
	free(p->bin2);
	free(p->bin3);
	free(p->bout0);
	free(p->bk14);
	free(p->bk34);
	free(p->bk37);
	free(p->d0);
	free(p->d1);
	free(p->pgv1);
	free(p->pgv2);
	free(p->pgv3);
	free(p);
}

u_burst_4_g* u_burst_4_g_allocArgs(int32_t maxBlock, const int64_t* a) {
	u_burst_4_g* p = (u_burst_4_g*)calloc(1, sizeof(u_burst_4_g));
	if (!p) return nullptr;
	p->funs = u_burst_4_g_funs;
	p->nd0 = (i32)(a[0]); p->nd0p = (p->nd0 + 3) & ~3; // chans
	if (maxBlock < 1) maxBlock = 1;
	bool ok = true;
	ok &= (p->bin0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin1 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin2 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin3 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bout0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk14 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk34 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk37 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->d0 = (decltype(p->d0))voice_calloc((size_t)(p->nd0p), sizeof(*p->d0))) != nullptr;
	ok &= (p->d1 = (decltype(p->d1))voice_calloc((size_t)(p->nd0p), sizeof(*p->d1))) != nullptr;
	ok &= (p->pgv1 = (decltype(p->pgv1))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv1))) != nullptr;
	ok &= (p->pgv2 = (decltype(p->pgv2))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv2))) != nullptr;
	ok &= (p->pgv3 = (decltype(p->pgv3))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv3))) != nullptr;
	if (!ok) { u_burst_4_g_release(p); return nullptr; }
	return p;
}

u_burst_4_g* u_burst_4_g_alloc(int32_t maxBlock) {
	const int64_t a[1] = {1};
	return u_burst_4_g_allocArgs(maxBlock, a);
}

tzpl_SErr u_burst_4_g_free(u_burst_4_g* p) {
	tzpl_SErr u_burst_4_g_uninit(u_burst_4_g* p);
	u_burst_4_g_uninit(p);
	u_burst_4_g_release(p);
	return tzpl_errNone;
}

static inline void u_burst_4_g_gather(u_burst_4_g* p, i32 from, i32 count) {
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, from, count, p->bin0);
	tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd0, p->nd0p, from, count, p->bin1);
	tzpl::dsp::portToBlock((f32* const*)p->ins[2].chans, p->nd0, p->nd0p, from, count, p->bin2);
	tzpl::dsp::portToBlock((f32* const*)p->ins[3].chans, p->nd0, p->nd0p, from, count, p->bin3);
}

static inline void u_burst_4_g_scatter(u_burst_4_g* p, i32 from, i32 count) {
	tzpl::dsp::blockToPort(p->bout0, p->nd0, p->nd0p, (f32* const*)p->outs[0].chans, from, count);
}

tzpl_SErr u_burst_4_g_init(u_burst_4_g* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in0 = p->bin0; (void)in0;
	f32* in1 = p->bin1; (void)in1;
	f32* in2 = p->bin2; (void)in2;
	f32* in3 = p->bin3; (void)in3;

	// LOOP  1 [] Init 1
	p->v8 = (1.0f / (f32)(p->fs)); // 2 Rate

	memset(p->pgv1, 0xff, sizeof(u32) * (size_t)p->nd0);
	memset(p->pgv2, 0xff, sizeof(u32) * (size_t)p->nd0);
	memset(p->pgv3, 0xff, sizeof(u32) * (size_t)p->nd0);
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_burst_4_g_uninit(u_burst_4_g* p) {
	return tzpl_errNone;
}

tzpl_SErr u_burst_4_g_reset(u_burst_4_g* p) {
	u_burst_4_g_uninit(p);
	u_burst_4_g_init(p);
	return tzpl_errNone;
}

void u_burst_4_g_process(u_burst_4_g* p, i32 off, i32 n) {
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
	u8 pg0 = std::max<u8>({p->pg_first, pgd1});
	u8 pg1 = std::max<u8>({p->pg_first, pgd2});
	u8 pg2 = std::max<u8>({p->pg_first, pgd3});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	i32 pgS2 = pg2 == 2;
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, off, n, p->bin0);
	if (p->pg_first || pgd1) tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd0, p->nd0p, off, n, p->bin1);
	tzpl::dsp::portToBlock((f32* const*)p->ins[2].chans, p->nd0, p->nd0p, off, n, p->bin2);
	tzpl::dsp::portToBlock((f32* const*)p->ins[3].chans, p->nd0, p->nd0p, off, n, p->bin3);
	if (pg0 == 2) {
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv14 = p->bk14;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * p->nd0p;
		f32* bv14 = r_bv14 + (bi) * pgS0 * p->nd0p;

		// LOOP  2 [1] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv14[i]) = -((f32x4)(p->v8) / *(f32x4*)(&in1[i])); // 4 Rate
		}

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv14 = p->bk14;
		f32* in1 = r_in1 + (bi) * p->nd0p;
		f32* bv14 = r_bv14 + (bi) * pgS0 * p->nd0p;

		// LOOP  2 [1] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv14[i]) = -((f32x4)(p->v8) / *(f32x4*)(&in1[i])); // 4 Rate
		}

	}
	if (pg2 == 2) {
	f32* __restrict r_in3 = p->bin3;
	f32* __restrict r_bv34 = p->bk34;
	f32* __restrict r_bv37 = p->bk37;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in3 = r_in3 + (bi) * p->nd0p;
		f32* bv34 = r_bv34 + (bi) * pgS2 * p->nd0p;
		f32* bv37 = r_bv37 + (bi) * pgS2 * p->nd0p;

		// LOOP  4 [] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv34[i]) = (*(f32x4*)(&in3[i]) * (f32x4)(2.0f)); // 10 Rate
			*(f32x4*)(&bv37[i]) = -*(f32x4*)(&in3[i]); // 11 Rate
		}

		}
	} else if (pg2 == 1) {
		i32 bi = off;
	f32* __restrict r_in3 = p->bin3;
	f32* __restrict r_bv34 = p->bk34;
	f32* __restrict r_bv37 = p->bk37;
		f32* in3 = r_in3 + (bi) * p->nd0p;
		f32* bv34 = r_bv34 + (bi) * pgS2 * p->nd0p;
		f32* bv37 = r_bv37 + (bi) * pgS2 * p->nd0p;

		// LOOP  4 [] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv34[i]) = (*(f32x4*)(&in3[i]) * (f32x4)(2.0f)); // 10 Rate
			*(f32x4*)(&bv37[i]) = -*(f32x4*)(&in3[i]); // 11 Rate
		}

	}
	{
	f32* __restrict r_in0 = p->bin0;
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_in3 = p->bin3;
	f32* __restrict r_out0 = p->bout0;
	f32* __restrict r_bv14 = p->bk14;
	f32* __restrict r_bv34 = p->bk34;
	f32* __restrict r_bv37 = p->bk37;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * p->nd0p;
		f32* in2 = r_in2 + (bi) * p->nd0p;
		f32* in3 = r_in3 + (bi) * p->nd0p;
		f32* out0 = r_out0 + (bi) * p->nd0p;
		f32* bv14 = r_bv14 + (bi) * pgS0 * p->nd0p;
		f32* bv34 = r_bv34 + (bi) * pgS2 * p->nd0p;
		f32* bv37 = r_bv37 + (bi) * pgS2 * p->nd0p;

		// LOOP  0 [2 3 4] Audio chans
		for (usize i = 0; i < (usize)p->nd0; ++i) {
			f32 v19 = ((in0[i] > 0.0f) ? 1.0f : std::max(0.0f, (bv14[i] + p->d0[i]))); // 5 FanOut
			p->d0[i] = v19; // 6
			f32 v25 = ((v19 != 0.0f) * (1.0f - v19)); // 9 FanOut
			f32 v43 = (in2[i] * ((in3[i] * v25) / ((((bv34[i] * v25) + bv37[i]) - v25) + 1.0f))); // 12 FanOut
			f32 v45 = (v43 - std::floor(v43)); // 13 FanOut
			out0[i] = (std::abs((v45 - p->d1[i])) > 0.5f); // 15 Sink outlet
			p->d1[i] = v45; // 14
		}

	}
	}
	u_burst_4_g_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_burst_4_g_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_burst_4_g_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_burst_4_g_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_burst_4_g_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_burst_4_g_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_burst_4_g_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_burst_4_g_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_burst_4_g";
	def.funs = u_burst_4_g_funs;
	def.num_ins = 4;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"trig", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"dur", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.001, 10.0, 0.1, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"n", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {1.0, 64.0, 4.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"w", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.5, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}


static tzpl_SErr u_burst_4_g_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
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
	tzpl_ArgDefList list = {1, args, u_burst_4_g_shapes, (tzpl_SynthData* (*)(int32_t, const int64_t*))u_burst_4_g_allocArgs};
	return list;
}



} // namespace tzplv_u_burst_4_g

namespace {
struct u_burst_4_Variants {
	tzpl_SynthDef defs[2];
	u_burst_4_Variants() {
		defs[0] = tzplv_u_burst_4_0::load();
		defs[1] = tzplv_u_burst_4_1::load();
	}
};
u_burst_4_Variants const& u_burst_4_variants() { static u_burst_4_Variants v; return v; }
const int64_t u_burst_4_variantArgs[2][1] = {
	{1},
	{2},
};
int u_burst_4_findVariant(const int64_t* a) {
	for (int k = 0; k < 2; ++k) {
		bool same = true;
		for (int i = 0; i < 1; ++i) same = same && a[i] == u_burst_4_variantArgs[k][i];
		if (same) return k;
	}
	return -1;
}
} // namespace

static tzpl_SErr u_burst_4_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
	return tzplv_u_burst_4_g::loadArgDefs().shapes(a, ins, outs);
}

static tzpl_SynthData* u_burst_4_allocArgs(int32_t maxBlock, const int64_t* a) {
	int k = u_burst_4_findVariant(a);
	if (k < 0) return tzplv_u_burst_4_g::loadArgDefs().alloc(maxBlock, a);
	tzpl_SynthDef const& d = u_burst_4_variants().defs[k];
	tzpl_SynthData* p = d.funs.alloc(maxBlock);
	if (p) p->funs = d.funs;
	return p;
}

static tzpl_SynthDef load() {
	tzpl_SynthDef def = u_burst_4_variants().defs[0];
	def.name = "u_burst_4";
	return def;
}

static tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = {
		{"chans", 1},
	};
	tzpl_ArgDefList list = {1, args, u_burst_4_shapes, u_burst_4_allocArgs};
	return list;
}

extern "C" const tzpl_StaticPlugin tzplp_u_burst_4 = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	loadArgDefs,
};
