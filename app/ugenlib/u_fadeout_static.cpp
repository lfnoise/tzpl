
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

// ---- variant 0: u_fadeout(1)
namespace tzplv_u_fadeout_0 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_fadeout_v0_funs;

typedef struct u_fadeout_v0 {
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
	f64* bk26;
	f64* bk27;

	// delays
	f64 d0;

	u64 d0_mask;
	// parameter groups: cached source versions
	u32 pgv1[1];
	u32 pgv2[1];
	u8 pg_first;

} u_fadeout_v0;

u_fadeout_v0* u_fadeout_v0_alloc(int32_t maxBlock) {
	u_fadeout_v0* p = (u_fadeout_v0*)calloc(1, sizeof(u_fadeout_v0));
	p->funs = u_fadeout_v0_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bk26 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->bk27 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	return p;
}

tzpl_SErr u_fadeout_v0_free(u_fadeout_v0* p) {
	tzpl_SErr u_fadeout_v0_uninit(u_fadeout_v0* p);
	u_fadeout_v0_uninit(p);
	free(p->bk26);
	free(p->bk27);
	free(p);
	return tzpl_errNone;
}

static inline void u_fadeout_v0_gather(u_fadeout_v0* p, i32 from, i32 count) {
}

static inline void u_fadeout_v0_scatter(u_fadeout_v0* p, i32 from, i32 count) {
}

tzpl_SErr u_fadeout_v0_init(u_fadeout_v0* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z0[1] = {}; f32* in0 = z0; (void)in0;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;
	static f32 z2[1] = {}; f32* in2 = z2; (void)in2;

	// LOOP  3 [] Init 1
	p->v3 = (f32)(p->fs); // 4 Rate

	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_fadeout_v0_uninit(u_fadeout_v0* p) {
	return tzpl_errNone;
}

tzpl_SErr u_fadeout_v0_reset(u_fadeout_v0* p) {
	u_fadeout_v0_uninit(p);
	u_fadeout_v0_init(p);
	return tzpl_errNone;
}

void u_fadeout_v0_process(u_fadeout_v0* p, i32 off, i32 n) {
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
	u8 pg2 = std::max<u8>({p->pg_first, pgd1, pgd2});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	i32 pgS2 = pg2 == 2;
	if (pg1 == 2) {
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f64* __restrict r_bv26 = p->bk26;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in2 = r_in2 + (bi) * 1;
		f64& bv26 = r_bv26[(bi) * pgS1];

		// LOOP  1 [3] Block 1
		bv26 = f64((1.0f / (in2[0] * p->v3))); // 5 Rate

		}
	} else if (pg1 == 1) {
		i32 bi = off;
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f64* __restrict r_bv26 = p->bk26;
		f32* in2 = r_in2 + (bi) * 1;
		f64& bv26 = r_bv26[(bi) * pgS1];

		// LOOP  1 [3] Block 1
		bv26 = f64((1.0f / (in2[0] * p->v3))); // 5 Rate

	}
	if (pg2 == 2) {
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f64* __restrict r_bv27 = p->bk27;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f32* in2 = r_in2 + (bi) * 1;
		f64& bv27 = r_bv27[(bi) * pgS2];

		// LOOP  2 [0 1] Block 1
		bv27 = f64((1.0f + (in1[0] / in2[0]))); // 3 Rate

		}
	} else if (pg2 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f64* __restrict r_bv27 = p->bk27;
		f32* in1 = r_in1 + (bi) * 1;
		f32* in2 = r_in2 + (bi) * 1;
		f64& bv27 = r_bv27[(bi) * pgS2];

		// LOOP  2 [0 1] Block 1
		bv27 = f64((1.0f + (in1[0] / in2[0]))); // 3 Rate

	}
	{
	f64 l_d0 = p->d0;
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_out0 = (f32*)p->outs[0].chans[0];
	f64* __restrict r_bv26 = p->bk26;
	f64* __restrict r_bv27 = p->bk27;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32* out0 = r_out0 + (bi) * 1;
		f64& bv26 = r_bv26[(bi) * pgS1];
		f64& bv27 = r_bv27[(bi) * pgS2];

		// LOOP  4 [1 2] Audio 1
		f64 v13 = f64(std::min(bv27, (bv26 + l_d0))); // 6 FanOut
		l_d0 = v13; // 7
		f32 v20 = f32(std::min(std::max((bv27 - v13), 0.0), 1.0)); // 8 FanOut
		out0[0] = (((v20 * v20) * v20) * in0[0]); // 10 Sink outlet

	}
	p->d0 = l_d0;
	}
	u_fadeout_v0_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_fadeout_v0_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_fadeout_v0_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_fadeout_v0_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_fadeout_v0_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_fadeout_v0_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_fadeout_v0_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_fadeout_v0_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_fadeout_v0";
	def.funs = u_fadeout_v0_funs;
	def.num_ins = 3;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"sustainTime", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.001, 10.0, 0.1, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"fadeoutTime", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.001, 10.0, 0.1, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_fadeout_0

// ---- variant 1: u_fadeout(2)
namespace tzplv_u_fadeout_1 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_fadeout_v1_funs;

typedef struct u_fadeout_v1 {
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
	f64* bk26;
	f64* bk27;

	// delays
	f64 d0[2];

	u64 d0_mask;
	// parameter groups: cached source versions
	u32 pgv1[2];
	u32 pgv2[2];
	u8 pg_first;

} u_fadeout_v1;

u_fadeout_v1* u_fadeout_v1_alloc(int32_t maxBlock) {
	u_fadeout_v1* p = (u_fadeout_v1*)calloc(1, sizeof(u_fadeout_v1));
	p->funs = u_fadeout_v1_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bin1 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bin2 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk26 = (f64*)calloc((size_t)maxBlock * 4, sizeof(f64));
	p->bk27 = (f64*)calloc((size_t)maxBlock * 4, sizeof(f64));
	return p;
}

tzpl_SErr u_fadeout_v1_free(u_fadeout_v1* p) {
	tzpl_SErr u_fadeout_v1_uninit(u_fadeout_v1* p);
	u_fadeout_v1_uninit(p);
	free(p->bin1);
	free(p->bin2);
	free(p->bk26);
	free(p->bk27);
	free(p);
	return tzpl_errNone;
}

static inline void u_fadeout_v1_gather(u_fadeout_v1* p, i32 from, i32 count) {
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[1].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin1[i * 4 + c] = src[i];
	}
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[2].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin2[i * 4 + c] = src[i];
	}
}

static inline void u_fadeout_v1_scatter(u_fadeout_v1* p, i32 from, i32 count) {
}

tzpl_SErr u_fadeout_v1_init(u_fadeout_v1* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in1 = p->bin1; (void)in1;
	f32* in2 = p->bin2; (void)in2;

	// LOOP  3 [] Init 1
	p->v3 = (f32)(p->fs); // 4 Rate

	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_fadeout_v1_uninit(u_fadeout_v1* p) {
	return tzpl_errNone;
}

tzpl_SErr u_fadeout_v1_reset(u_fadeout_v1* p) {
	u_fadeout_v1_uninit(p);
	u_fadeout_v1_init(p);
	return tzpl_errNone;
}

void u_fadeout_v1_process(u_fadeout_v1* p, i32 off, i32 n) {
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
	u8 pg2 = std::max<u8>({p->pg_first, pgd1, pgd2});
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
	if (pg1 == 2) {
	f32* __restrict r_in2 = p->bin2;
	f64* __restrict r_bv26 = p->bk26;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in2 = r_in2 + (bi) * 4;
		f64* bv26 = r_bv26 + (bi) * pgS1 * 4;

		// LOOP  1 [3] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv26[i] = f64((1.0f / (in2[i] * p->v3))); // 5 Rate
		}

		}
	} else if (pg1 == 1) {
		i32 bi = off;
	f32* __restrict r_in2 = p->bin2;
	f64* __restrict r_bv26 = p->bk26;
		f32* in2 = r_in2 + (bi) * 4;
		f64* bv26 = r_bv26 + (bi) * pgS1 * 4;

		// LOOP  1 [3] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv26[i] = f64((1.0f / (in2[i] * p->v3))); // 5 Rate
		}

	}
	if (pg2 == 2) {
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_in2 = p->bin2;
	f64* __restrict r_bv27 = p->bk27;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 4;
		f32* in2 = r_in2 + (bi) * 4;
		f64* bv27 = r_bv27 + (bi) * pgS2 * 4;

		// LOOP  2 [0 1] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv27[i] = f64((1.0f + (in1[i] / in2[i]))); // 3 Rate
		}

		}
	} else if (pg2 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_in2 = p->bin2;
	f64* __restrict r_bv27 = p->bk27;
		f32* in1 = r_in1 + (bi) * 4;
		f32* in2 = r_in2 + (bi) * 4;
		f64* bv27 = r_bv27 + (bi) * pgS2 * 4;

		// LOOP  2 [0 1] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv27[i] = f64((1.0f + (in1[i] / in2[i]))); // 3 Rate
		}

	}
	{
	alignas(32) f64 l_d0[2]; std::memcpy(l_d0, p->d0, sizeof l_d0);
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f64* __restrict r_bv26 = p->bk26;
	f64* __restrict r_bv27 = p->bk27;
	for (i32 bi = off; bi < off + n; ++bi) {
		f64* bv26 = r_bv26 + (bi) * pgS1 * 4;
		f64* bv27 = r_bv27 + (bi) * pgS2 * 4;

		// LOOP  4 [1 2] Audio 2
		for (usize i = 0; i < 2; ++i) {
			f64 v13 = f64(std::min(bv27[i], (bv26[i] + l_d0[i]))); // 6 FanOut
			l_d0[i] = v13; // 7
			f32 v20 = f32(std::min(std::max((bv27[i] - v13), 0.0), 1.0)); // 8 FanOut
			r_out0[i][bi] = (((v20 * v20) * v20) * r_in0[i][bi]); // 10 Sink outlet
		}

	}
	std::memcpy(p->d0, l_d0, sizeof l_d0);
	}
	u_fadeout_v1_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_fadeout_v1_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_fadeout_v1_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_fadeout_v1_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_fadeout_v1_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_fadeout_v1_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_fadeout_v1_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_fadeout_v1_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_fadeout_v1";
	def.funs = u_fadeout_v1_funs;
	def.num_ins = 3;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"sustainTime", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.001, 10.0, 0.1, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"fadeoutTime", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.001, 10.0, 0.1, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_fadeout_1

// ---- the general body: any other arguments
namespace tzplv_u_fadeout_g {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_fadeout_g_funs;

typedef struct u_fadeout_g {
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
	f64* bk26;
	f64* bk27;

	// delays
	f64* d0;

	u64 d0_mask;
	// parameter groups: cached source versions
	u32* pgv1;
	u32* pgv2;
	u8 pg_first;

	// sizes that depend on the arguments, and each rounded up to 4
	i32 nd0, nd0p; // chans

} u_fadeout_g;

static void u_fadeout_g_release(u_fadeout_g* p) {
	free(p->bin0);
	free(p->bin1);
	free(p->bin2);
	free(p->bout0);
	free(p->bk26);
	free(p->bk27);
	free(p->d0);
	free(p->pgv1);
	free(p->pgv2);
	free(p);
}

u_fadeout_g* u_fadeout_g_allocArgs(int32_t maxBlock, const int64_t* a) {
	u_fadeout_g* p = (u_fadeout_g*)calloc(1, sizeof(u_fadeout_g));
	if (!p) return nullptr;
	p->funs = u_fadeout_g_funs;
	p->nd0 = (i32)(a[0]); p->nd0p = (p->nd0 + 3) & ~3; // chans
	if (maxBlock < 1) maxBlock = 1;
	bool ok = true;
	ok &= (p->bin0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin1 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin2 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bout0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk26 = (f64*)calloc((size_t)maxBlock * p->nd0p, sizeof(f64))) != nullptr;
	ok &= (p->bk27 = (f64*)calloc((size_t)maxBlock * p->nd0p, sizeof(f64))) != nullptr;
	ok &= (p->d0 = (decltype(p->d0))voice_calloc((size_t)(p->nd0p), sizeof(*p->d0))) != nullptr;
	ok &= (p->pgv1 = (decltype(p->pgv1))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv1))) != nullptr;
	ok &= (p->pgv2 = (decltype(p->pgv2))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv2))) != nullptr;
	if (!ok) { u_fadeout_g_release(p); return nullptr; }
	return p;
}

u_fadeout_g* u_fadeout_g_alloc(int32_t maxBlock) {
	const int64_t a[1] = {1};
	return u_fadeout_g_allocArgs(maxBlock, a);
}

tzpl_SErr u_fadeout_g_free(u_fadeout_g* p) {
	tzpl_SErr u_fadeout_g_uninit(u_fadeout_g* p);
	u_fadeout_g_uninit(p);
	u_fadeout_g_release(p);
	return tzpl_errNone;
}

static inline void u_fadeout_g_gather(u_fadeout_g* p, i32 from, i32 count) {
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, from, count, p->bin0);
	tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd0, p->nd0p, from, count, p->bin1);
	tzpl::dsp::portToBlock((f32* const*)p->ins[2].chans, p->nd0, p->nd0p, from, count, p->bin2);
}

static inline void u_fadeout_g_scatter(u_fadeout_g* p, i32 from, i32 count) {
	tzpl::dsp::blockToPort(p->bout0, p->nd0, p->nd0p, (f32* const*)p->outs[0].chans, from, count);
}

tzpl_SErr u_fadeout_g_init(u_fadeout_g* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in0 = p->bin0; (void)in0;
	f32* in1 = p->bin1; (void)in1;
	f32* in2 = p->bin2; (void)in2;

	// LOOP  3 [] Init 1
	p->v3 = (f32)(p->fs); // 4 Rate

	memset(p->pgv1, 0xff, sizeof(u32) * (size_t)p->nd0);
	memset(p->pgv2, 0xff, sizeof(u32) * (size_t)p->nd0);
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_fadeout_g_uninit(u_fadeout_g* p) {
	return tzpl_errNone;
}

tzpl_SErr u_fadeout_g_reset(u_fadeout_g* p) {
	u_fadeout_g_uninit(p);
	u_fadeout_g_init(p);
	return tzpl_errNone;
}

void u_fadeout_g_process(u_fadeout_g* p, i32 off, i32 n) {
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
	u8 pg0 = std::max<u8>({p->pg_first, pgd1});
	u8 pg1 = std::max<u8>({p->pg_first, pgd2});
	u8 pg2 = std::max<u8>({p->pg_first, pgd1, pgd2});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	i32 pgS2 = pg2 == 2;
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, off, n, p->bin0);
	if (p->pg_first || pgd1) tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd0, p->nd0p, off, n, p->bin1);
	if (p->pg_first || pgd2) tzpl::dsp::portToBlock((f32* const*)p->ins[2].chans, p->nd0, p->nd0p, off, n, p->bin2);
	if (pg1 == 2) {
	f32* __restrict r_in2 = p->bin2;
	f64* __restrict r_bv26 = p->bk26;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in2 = r_in2 + (bi) * p->nd0p;
		f64* bv26 = r_bv26 + (bi) * pgS1 * p->nd0p;

		// LOOP  1 [3] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f64x4*)(&bv26[i]) = convert<f64>(((f32x4)(1.0f) / (*(f32x4*)(&in2[i]) * (f32x4)(p->v3)))); // 5 Rate
		}

		}
	} else if (pg1 == 1) {
		i32 bi = off;
	f32* __restrict r_in2 = p->bin2;
	f64* __restrict r_bv26 = p->bk26;
		f32* in2 = r_in2 + (bi) * p->nd0p;
		f64* bv26 = r_bv26 + (bi) * pgS1 * p->nd0p;

		// LOOP  1 [3] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f64x4*)(&bv26[i]) = convert<f64>(((f32x4)(1.0f) / (*(f32x4*)(&in2[i]) * (f32x4)(p->v3)))); // 5 Rate
		}

	}
	if (pg2 == 2) {
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_in2 = p->bin2;
	f64* __restrict r_bv27 = p->bk27;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * p->nd0p;
		f32* in2 = r_in2 + (bi) * p->nd0p;
		f64* bv27 = r_bv27 + (bi) * pgS2 * p->nd0p;

		// LOOP  2 [0 1] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f64x4*)(&bv27[i]) = convert<f64>(((f32x4)(1.0f) + (*(f32x4*)(&in1[i]) / *(f32x4*)(&in2[i])))); // 3 Rate
		}

		}
	} else if (pg2 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_in2 = p->bin2;
	f64* __restrict r_bv27 = p->bk27;
		f32* in1 = r_in1 + (bi) * p->nd0p;
		f32* in2 = r_in2 + (bi) * p->nd0p;
		f64* bv27 = r_bv27 + (bi) * pgS2 * p->nd0p;

		// LOOP  2 [0 1] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f64x4*)(&bv27[i]) = convert<f64>(((f32x4)(1.0f) + (*(f32x4*)(&in1[i]) / *(f32x4*)(&in2[i])))); // 3 Rate
		}

	}
	{
	f32* __restrict r_in0 = p->bin0;
	f32* __restrict r_out0 = p->bout0;
	f64* __restrict r_bv26 = p->bk26;
	f64* __restrict r_bv27 = p->bk27;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * p->nd0p;
		f32* out0 = r_out0 + (bi) * p->nd0p;
		f64* bv26 = r_bv26 + (bi) * pgS1 * p->nd0p;
		f64* bv27 = r_bv27 + (bi) * pgS2 * p->nd0p;

		// LOOP  4 [1 2] Audio chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			f64x4 v13 = convert<f64>(min(*(f64x4*)(&bv27[i]), (*(f64x4*)(&bv26[i]) + *(f64x4*)(&p->d0[i])))); // 6 FanOut
			*(f64x4*)(&p->d0[i]) = v13; // 7 DelayWrite
			f32x4 v20 = convert<f32>(min(max((*(f64x4*)(&bv27[i]) - v13), (f64x4)(0.0)), (f64x4)(1.0))); // 8 FanOut
			*(f32x4*)&out0[i] = (((v20 * v20) * v20) * *(f32x4*)(&in0[i])); // 10 Sink outlet
		}

	}
	}
	u_fadeout_g_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_fadeout_g_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_fadeout_g_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_fadeout_g_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_fadeout_g_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_fadeout_g_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_fadeout_g_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_fadeout_g_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_fadeout_g";
	def.funs = u_fadeout_g_funs;
	def.num_ins = 3;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"sustainTime", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.001, 10.0, 0.1, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"fadeoutTime", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.001, 10.0, 0.1, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}


static tzpl_SErr u_fadeout_g_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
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
	tzpl_ArgDefList list = {1, args, u_fadeout_g_shapes, (tzpl_SynthData* (*)(int32_t, const int64_t*))u_fadeout_g_allocArgs};
	return list;
}



} // namespace tzplv_u_fadeout_g

namespace {
struct u_fadeout_Variants {
	tzpl_SynthDef defs[2];
	u_fadeout_Variants() {
		defs[0] = tzplv_u_fadeout_0::load();
		defs[1] = tzplv_u_fadeout_1::load();
	}
};
u_fadeout_Variants const& u_fadeout_variants() { static u_fadeout_Variants v; return v; }
const int64_t u_fadeout_variantArgs[2][1] = {
	{1},
	{2},
};
int u_fadeout_findVariant(const int64_t* a) {
	for (int k = 0; k < 2; ++k) {
		bool same = true;
		for (int i = 0; i < 1; ++i) same = same && a[i] == u_fadeout_variantArgs[k][i];
		if (same) return k;
	}
	return -1;
}
} // namespace

static tzpl_SErr u_fadeout_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
	return tzplv_u_fadeout_g::loadArgDefs().shapes(a, ins, outs);
}

static tzpl_SynthData* u_fadeout_allocArgs(int32_t maxBlock, const int64_t* a) {
	int k = u_fadeout_findVariant(a);
	if (k < 0) return tzplv_u_fadeout_g::loadArgDefs().alloc(maxBlock, a);
	tzpl_SynthDef const& d = u_fadeout_variants().defs[k];
	tzpl_SynthData* p = d.funs.alloc(maxBlock);
	if (p) p->funs = d.funs;
	return p;
}

static tzpl_SynthDef load() {
	tzpl_SynthDef def = u_fadeout_variants().defs[0];
	def.name = "u_fadeout";
	return def;
}

static tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = {
		{"chans", 1},
	};
	tzpl_ArgDefList list = {1, args, u_fadeout_shapes, u_fadeout_allocArgs};
	return list;
}

extern "C" const tzpl_StaticPlugin tzplp_u_fadeout = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	loadArgDefs,
};
