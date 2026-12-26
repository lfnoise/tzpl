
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

// ---- variant 0: u_phasor(1)
namespace tzplv_u_phasor_0 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_phasor_v0_funs;

typedef struct u_phasor_v0 {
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
	f64 v4;

	// block buffers (maxBlock rows)
	f64* rc0_x;
	f64* rc0_a;
	f64* rc0_b;
	f64* rc0_w;
	f64* bk5;
	f64* bt1;

	// delays
	f64 d0;

	u64 d0_mask;
	// parameter groups: cached source versions
	u32 pgv0[1];
	u8 pg_first;

} u_phasor_v0;

u_phasor_v0* u_phasor_v0_alloc(int32_t maxBlock) {
	u_phasor_v0* p = (u_phasor_v0*)calloc(1, sizeof(u_phasor_v0));
	p->funs = u_phasor_v0_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bk5 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->bt1 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc0_x = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc0_a = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc0_b = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc0_w = (f64*)calloc((size_t)maxBlock * 1 + 1, sizeof(f64));
	return p;
}

tzpl_SErr u_phasor_v0_free(u_phasor_v0* p) {
	tzpl_SErr u_phasor_v0_uninit(u_phasor_v0* p);
	u_phasor_v0_uninit(p);
	free(p->bk5);
	free(p->bt1);
	free(p->rc0_x);
	free(p->rc0_a);
	free(p->rc0_b);
	free(p->rc0_w);
	free(p);
	return tzpl_errNone;
}

static inline void u_phasor_v0_gather(u_phasor_v0* p, i32 from, i32 count) {
}

static inline void u_phasor_v0_scatter(u_phasor_v0* p, i32 from, i32 count) {
}

tzpl_SErr u_phasor_v0_init(u_phasor_v0* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z0[1] = {}; f32* in0 = z0; (void)in0;

	// LOOP  2 [] Init 1
	p->v4 = f64((f32)(p->sd)); // 3 Rate

	memset(p->pgv0, 0xff, sizeof(p->pgv0));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_phasor_v0_uninit(u_phasor_v0* p) {
	return tzpl_errNone;
}

tzpl_SErr u_phasor_v0_reset(u_phasor_v0* p) {
	u_phasor_v0_uninit(p);
	u_phasor_v0_init(p);
	return tzpl_errNone;
}

void u_phasor_v0_process(u_phasor_v0* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	// parameter groups: 0 cached, 1 compute once, 2 every sample
	u8 pgd0 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[0].isConst[c];
		u32 v = p->ins[0].version[c];
		u8 d = !k ? 2 : (v != p->pgv0[c] ? 1 : 0);
		if (d > pgd0) pgd0 = d;
		p->pgv0[c] = k ? v : 0xffffffffu;
	}
	u8 pg0 = std::max<u8>({p->pg_first, pgd0});
	i32 pgS0 = pg0 == 2;
	if (pg0 == 2) {
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f64* __restrict r_bv5 = p->bk5;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f64& bv5 = r_bv5[(bi) * pgS0];

		// LOOP  1 [2] Block 1
		bv5 = (f64(in0[0]) * p->v4); // 4 Rate

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f64* __restrict r_bv5 = p->bk5;
		f32* in0 = r_in0 + (bi) * 1;
		f64& bv5 = r_bv5[(bi) * pgS0];

		// LOOP  1 [2] Block 1
		bv5 = (f64(in0[0]) * p->v4); // 4 Rate

	}
	{ // recurrence 0: block form (scan+wrap)
	f64* __restrict r_x = p->rc0_x;
	f64* __restrict r_a = p->rc0_a;
	f64* __restrict r_b = p->rc0_b;
	f64* __restrict r_w = p->rc0_w + 1;
	{
	f64* __restrict r_bv5 = p->bk5;
	for (i32 bi = off; bi < off + n; ++bi) {
		f64& bv5 = r_bv5[(bi) * pgS0];
		r_x[bi] = bv5;
	}
	}
	f64 s = p->d0;
	r_w[off - 1] = s;
	tzpl::dsp::scanSumWrapBlock(r_x + off, r_w + off, n, s);
	{
	f64* __restrict r_bv5 = p->bk5;
	f64* __restrict r_v1 = p->bt1;
	for (i32 bi = off; bi < off + n; ++bi) {
		f64& bv5 = r_bv5[(bi) * pgS0];
		f64& v1 = r_v1[bi];
		f64 rv = r_w[bi - 1];

		// LOOP  0 [1] Audio 1
		v1 = rv; // 1 FanOut
		f64 v6 = (v1 + bv5); // 5 FanOut

	}
	}
	p->d0 = s;
	}
	{
	f32* __restrict r_out0 = (f32*)p->outs[0].chans[0];
	f64* __restrict r_v1 = p->bt1;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* out0 = r_out0 + (bi) * 1;
		f64& v1 = r_v1[bi];

		// LOOP  3 [0] Audio 1
		out0[0] = f32(v1); // 7 Sink outlet

	}
	}
	u_phasor_v0_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_phasor_v0_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_phasor_v0_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_phasor_v0_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_phasor_v0_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_phasor_v0_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_phasor_v0_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_phasor_v0_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_phasor_v0";
	def.funs = u_phasor_v0_funs;
	def.num_ins = 1;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"fm", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 20000.0, 440.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_phasor_0

// ---- variant 1: u_phasor(2)
namespace tzplv_u_phasor_1 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_phasor_v1_funs;

typedef struct u_phasor_v1 {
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

	// instance variables
	f64 v4;

	// block buffers (maxBlock rows)
	f64* bk5;

	// delays
	f64 d0[2];

	u64 d0_mask;
	// parameter groups: cached source versions
	u32 pgv0[2];
	u8 pg_first;

} u_phasor_v1;

u_phasor_v1* u_phasor_v1_alloc(int32_t maxBlock) {
	u_phasor_v1* p = (u_phasor_v1*)calloc(1, sizeof(u_phasor_v1));
	p->funs = u_phasor_v1_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bin0 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk5 = (f64*)calloc((size_t)maxBlock * 4, sizeof(f64));
	return p;
}

tzpl_SErr u_phasor_v1_free(u_phasor_v1* p) {
	tzpl_SErr u_phasor_v1_uninit(u_phasor_v1* p);
	u_phasor_v1_uninit(p);
	free(p->bin0);
	free(p->bk5);
	free(p);
	return tzpl_errNone;
}

static inline void u_phasor_v1_gather(u_phasor_v1* p, i32 from, i32 count) {
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[0].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin0[i * 4 + c] = src[i];
	}
}

static inline void u_phasor_v1_scatter(u_phasor_v1* p, i32 from, i32 count) {
}

tzpl_SErr u_phasor_v1_init(u_phasor_v1* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in0 = p->bin0; (void)in0;

	// LOOP  2 [] Init 1
	p->v4 = f64((f32)(p->sd)); // 3 Rate

	memset(p->pgv0, 0xff, sizeof(p->pgv0));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_phasor_v1_uninit(u_phasor_v1* p) {
	return tzpl_errNone;
}

tzpl_SErr u_phasor_v1_reset(u_phasor_v1* p) {
	u_phasor_v1_uninit(p);
	u_phasor_v1_init(p);
	return tzpl_errNone;
}

void u_phasor_v1_process(u_phasor_v1* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	// parameter groups: 0 cached, 1 compute once, 2 every sample
	u8 pgd0 = 0;
	for (int c = 0; c < 2; ++c) {
		bool k = p->ins[0].isConst[c];
		u32 v = p->ins[0].version[c];
		u8 d = !k ? 2 : (v != p->pgv0[c] ? 1 : 0);
		if (d > pgd0) pgd0 = d;
		p->pgv0[c] = k ? v : 0xffffffffu;
	}
	u8 pg0 = std::max<u8>({p->pg_first, pgd0});
	i32 pgS0 = pg0 == 2;
	if (p->pg_first || pgd0) for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[0].chans[c];
		for (i32 i = off; i < off + n; ++i) p->bin0[i * 4 + c] = src[i];
	}
	if (pg0 == 2) {
	f32* __restrict r_in0 = p->bin0;
	f64* __restrict r_bv5 = p->bk5;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 4;
		f64* bv5 = r_bv5 + (bi) * pgS0 * 4;

		// LOOP  1 [2] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv5[i] = (f64(in0[i]) * p->v4); // 4 Rate
		}

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in0 = p->bin0;
	f64* __restrict r_bv5 = p->bk5;
		f32* in0 = r_in0 + (bi) * 4;
		f64* bv5 = r_bv5 + (bi) * pgS0 * 4;

		// LOOP  1 [2] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv5[i] = (f64(in0[i]) * p->v4); // 4 Rate
		}

	}
	{
	alignas(32) f64 l_d0[2]; std::memcpy(l_d0, p->d0, sizeof l_d0);
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f64* __restrict r_bv5 = p->bk5;
	for (i32 bi = off; bi < off + n; ++bi) {
		f64* bv5 = r_bv5 + (bi) * pgS0 * 4;

		// LOOP  0 [1] Audio 2
		for (usize i = 0; i < 2; ++i) {
			f64 v1 = l_d0[i]; // 1 FanOut
			f64 v6 = (v1 + bv5[i]); // 5 FanOut
			l_d0[i] = (v6 - std::floor(v6)); // 6
			r_out0[i][bi] = f32(v1); // 7 Sink outlet
		}

	}
	std::memcpy(p->d0, l_d0, sizeof l_d0);
	}
	u_phasor_v1_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_phasor_v1_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_phasor_v1_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_phasor_v1_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_phasor_v1_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_phasor_v1_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_phasor_v1_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_phasor_v1_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_phasor_v1";
	def.funs = u_phasor_v1_funs;
	def.num_ins = 1;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"fm", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 20000.0, 440.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_phasor_1

// ---- the general body: any other arguments
namespace tzplv_u_phasor_g {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_phasor_g_funs;

typedef struct u_phasor_g {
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
	f32* bout0;

	// instance variables
	f64 v4;

	// block buffers (maxBlock rows)
	f64* bk5;

	// delays
	f64* d0;

	u64 d0_mask;
	// parameter groups: cached source versions
	u32* pgv0;
	u8 pg_first;

	// sizes that depend on the arguments, and each rounded up to 4
	i32 nd0, nd0p; // chans

} u_phasor_g;

static void u_phasor_g_release(u_phasor_g* p) {
	free(p->bin0);
	free(p->bout0);
	free(p->bk5);
	free(p->d0);
	free(p->pgv0);
	free(p);
}

u_phasor_g* u_phasor_g_allocArgs(int32_t maxBlock, const int64_t* a) {
	u_phasor_g* p = (u_phasor_g*)calloc(1, sizeof(u_phasor_g));
	if (!p) return nullptr;
	p->funs = u_phasor_g_funs;
	p->nd0 = (i32)(a[0]); p->nd0p = (p->nd0 + 3) & ~3; // chans
	if (maxBlock < 1) maxBlock = 1;
	bool ok = true;
	ok &= (p->bin0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bout0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk5 = (f64*)calloc((size_t)maxBlock * p->nd0p, sizeof(f64))) != nullptr;
	ok &= (p->d0 = (decltype(p->d0))voice_calloc((size_t)(p->nd0p), sizeof(*p->d0))) != nullptr;
	ok &= (p->pgv0 = (decltype(p->pgv0))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv0))) != nullptr;
	if (!ok) { u_phasor_g_release(p); return nullptr; }
	return p;
}

u_phasor_g* u_phasor_g_alloc(int32_t maxBlock) {
	const int64_t a[1] = {1};
	return u_phasor_g_allocArgs(maxBlock, a);
}

tzpl_SErr u_phasor_g_free(u_phasor_g* p) {
	tzpl_SErr u_phasor_g_uninit(u_phasor_g* p);
	u_phasor_g_uninit(p);
	u_phasor_g_release(p);
	return tzpl_errNone;
}

static inline void u_phasor_g_gather(u_phasor_g* p, i32 from, i32 count) {
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, from, count, p->bin0);
}

static inline void u_phasor_g_scatter(u_phasor_g* p, i32 from, i32 count) {
	tzpl::dsp::blockToPort(p->bout0, p->nd0, p->nd0p, (f32* const*)p->outs[0].chans, from, count);
}

tzpl_SErr u_phasor_g_init(u_phasor_g* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in0 = p->bin0; (void)in0;

	// LOOP  2 [] Init 1
	p->v4 = f64((f32)(p->sd)); // 3 Rate

	memset(p->pgv0, 0xff, sizeof(u32) * (size_t)p->nd0);
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_phasor_g_uninit(u_phasor_g* p) {
	return tzpl_errNone;
}

tzpl_SErr u_phasor_g_reset(u_phasor_g* p) {
	u_phasor_g_uninit(p);
	u_phasor_g_init(p);
	return tzpl_errNone;
}

void u_phasor_g_process(u_phasor_g* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	// parameter groups: 0 cached, 1 compute once, 2 every sample
	u8 pgd0 = 0;
	for (int c = 0; c < p->nd0; ++c) {
		bool k = p->ins[0].isConst[c];
		u32 v = p->ins[0].version[c];
		u8 d = !k ? 2 : (v != p->pgv0[c] ? 1 : 0);
		if (d > pgd0) pgd0 = d;
		p->pgv0[c] = k ? v : 0xffffffffu;
	}
	u8 pg0 = std::max<u8>({p->pg_first, pgd0});
	i32 pgS0 = pg0 == 2;
	if (p->pg_first || pgd0) tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, off, n, p->bin0);
	if (pg0 == 2) {
	f32* __restrict r_in0 = p->bin0;
	f64* __restrict r_bv5 = p->bk5;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * p->nd0p;
		f64* bv5 = r_bv5 + (bi) * pgS0 * p->nd0p;

		// LOOP  1 [2] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f64x4*)(&bv5[i]) = (convert<f64>(*(f32x4*)(&in0[i])) * (f64x4)(p->v4)); // 4 Rate
		}

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in0 = p->bin0;
	f64* __restrict r_bv5 = p->bk5;
		f32* in0 = r_in0 + (bi) * p->nd0p;
		f64* bv5 = r_bv5 + (bi) * pgS0 * p->nd0p;

		// LOOP  1 [2] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f64x4*)(&bv5[i]) = (convert<f64>(*(f32x4*)(&in0[i])) * (f64x4)(p->v4)); // 4 Rate
		}

	}
	{
	f32* __restrict r_out0 = p->bout0;
	f64* __restrict r_bv5 = p->bk5;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* out0 = r_out0 + (bi) * p->nd0p;
		f64* bv5 = r_bv5 + (bi) * pgS0 * p->nd0p;

		// LOOP  0 [1] Audio chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			f64x4 v1 = *(f64x4*)(&p->d0[i]); // 1 FanOut
			f64x4 v6 = (v1 + *(f64x4*)(&bv5[i])); // 5 FanOut
			*(f64x4*)(&p->d0[i]) = (v6 - floor(v6)); // 6 DelayWrite
			*(f32x4*)&out0[i] = convert<f32>(v1); // 7 Sink outlet
		}

	}
	}
	u_phasor_g_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_phasor_g_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_phasor_g_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_phasor_g_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_phasor_g_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_phasor_g_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_phasor_g_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_phasor_g_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_phasor_g";
	def.funs = u_phasor_g_funs;
	def.num_ins = 1;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"fm", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 20000.0, 440.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}


static tzpl_SErr u_phasor_g_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
	(void)ins; (void)outs;
	if (a[0] > 65536) return tzpl_errResourceLimit;
	ins[0].dims[0] = (uint32_t)(1);
	ins[0].dims[1] = (uint32_t)(1);
	ins[0].dims[2] = (uint32_t)(1);
	ins[0].dims[3] = (uint32_t)(a[0]);
	ins[0].rank = 1;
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
	tzpl_ArgDefList list = {1, args, u_phasor_g_shapes, (tzpl_SynthData* (*)(int32_t, const int64_t*))u_phasor_g_allocArgs};
	return list;
}



} // namespace tzplv_u_phasor_g

namespace {
struct u_phasor_Variants {
	tzpl_SynthDef defs[2];
	u_phasor_Variants() {
		defs[0] = tzplv_u_phasor_0::load();
		defs[1] = tzplv_u_phasor_1::load();
	}
};
u_phasor_Variants const& u_phasor_variants() { static u_phasor_Variants v; return v; }
const int64_t u_phasor_variantArgs[2][1] = {
	{1},
	{2},
};
int u_phasor_findVariant(const int64_t* a) {
	for (int k = 0; k < 2; ++k) {
		bool same = true;
		for (int i = 0; i < 1; ++i) same = same && a[i] == u_phasor_variantArgs[k][i];
		if (same) return k;
	}
	return -1;
}
} // namespace

static tzpl_SErr u_phasor_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
	return tzplv_u_phasor_g::loadArgDefs().shapes(a, ins, outs);
}

static tzpl_SynthData* u_phasor_allocArgs(int32_t maxBlock, const int64_t* a) {
	int k = u_phasor_findVariant(a);
	if (k < 0) return tzplv_u_phasor_g::loadArgDefs().alloc(maxBlock, a);
	tzpl_SynthDef const& d = u_phasor_variants().defs[k];
	tzpl_SynthData* p = d.funs.alloc(maxBlock);
	if (p) p->funs = d.funs;
	return p;
}

static tzpl_SynthDef load() {
	tzpl_SynthDef def = u_phasor_variants().defs[0];
	def.name = "u_phasor";
	return def;
}

static tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = {
		{"chans", 1},
	};
	tzpl_ArgDefList list = {1, args, u_phasor_shapes, u_phasor_allocArgs};
	return list;
}

extern "C" const tzpl_StaticPlugin tzplp_u_phasor = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	loadArgDefs,
};
