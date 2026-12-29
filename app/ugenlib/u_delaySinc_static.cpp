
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

// ---- variant 0: u_delaySinc(1)
namespace tzplv_u_delaySinc_0 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_delaySinc_v0_funs;

typedef struct u_delaySinc_v0 {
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
	f32* bk8;

	// delays
	f32 *d0;

	u64 d0_wrpos;
	u64 d0_mask;
	// parameter groups: cached source versions
	u32 pgv1[1];
	u8 pg_first;

} u_delaySinc_v0;

u_delaySinc_v0* u_delaySinc_v0_alloc(int32_t maxBlock) {
	u_delaySinc_v0* p = (u_delaySinc_v0*)calloc(1, sizeof(u_delaySinc_v0));
	p->funs = u_delaySinc_v0_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bk8 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	return p;
}

tzpl_SErr u_delaySinc_v0_free(u_delaySinc_v0* p) {
	tzpl_SErr u_delaySinc_v0_uninit(u_delaySinc_v0* p);
	u_delaySinc_v0_uninit(p);
	free(p->bk8);
	free(p);
	return tzpl_errNone;
}

static inline void u_delaySinc_v0_gather(u_delaySinc_v0* p, i32 from, i32 count) {
}

static inline void u_delaySinc_v0_scatter(u_delaySinc_v0* p, i32 from, i32 count) {
}

tzpl_SErr u_delaySinc_v0_init(u_delaySinc_v0* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z0[1] = {}; f32* in0 = z0; (void)in0;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;
	static f32 z2[1] = {}; f32* in2 = z2; (void)in2;

	// LOOP  0 [] Init 1
	p->v3 = (f32)(p->fs); // 2 Rate

	p->d0_wrpos = 0;
	u64 d0_size = nextPowerOfTwo(4+u64(ceil((f32(((f32 const*)p->ins[2].chans[0])[0]) * (f32)(p->fs))))+u64(p->maxBlock));
	p->d0_mask = d0_size - 1;
	p->d0 = (f32*)calloc(d0_size, sizeof(f32));
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_delaySinc_v0_uninit(u_delaySinc_v0* p) {
	free(p->d0); p->d0 = nullptr;
	return tzpl_errNone;
}

tzpl_SErr u_delaySinc_v0_reset(u_delaySinc_v0* p) {
	u_delaySinc_v0_uninit(p);
	u_delaySinc_v0_init(p);
	return tzpl_errNone;
}

void u_delaySinc_v0_process(u_delaySinc_v0* p, i32 off, i32 n) {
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
	f32* __restrict r_bv8 = p->bk8;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv8 = r_bv8[(bi) * pgS0];

		// LOOP  1 [0] Block 1
		bv8 = (in1[0] * p->v3); // 4 Rate

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv8 = p->bk8;
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv8 = r_bv8[(bi) * pgS0];

		// LOOP  1 [0] Block 1
		bv8 = (in1[0] * p->v3); // 4 Rate

	}
	{
	{
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_out0 = (f32*)p->outs[0].chans[0];
	f32* __restrict r_bv8 = p->bk8;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32* out0 = r_out0 + (bi) * 1;
		f32& bv8 = r_bv8[(bi) * pgS0];

		// LOOP  2 [1] Audio 1
		out0[0] = tzpl_delay_sinc_z(p->d0, p->d0_wrpos, p->d0_mask, bv8); // 8 Sink outlet
		p->d0[p->d0_wrpos & p->d0_mask] = in0[0]; // 7

		++p->d0_wrpos;
	}
	}
	}
	u_delaySinc_v0_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_delaySinc_v0_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_delaySinc_v0_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_delaySinc_v0_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_delaySinc_v0_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_delaySinc_v0_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_delaySinc_v0_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_delaySinc_v0_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_delaySinc_v0";
	def.funs = u_delaySinc_v0_funs;
	def.num_ins = 3;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"in", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"delayTime", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 10.0, 0.2, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"maxDelayTime", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_initRate}, 1, {0.0, 10.0, 0.2, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_delaySinc_0

// ---- variant 1: u_delaySinc(2)
namespace tzplv_u_delaySinc_1 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_delaySinc_v1_funs;

typedef struct u_delaySinc_v1 {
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
	f32* bk8;

	// delays
	f32 *d0[2];

	u64 d0_wrpos;
	u64 d0_mask;
	// parameter groups: cached source versions
	u32 pgv1[2];
	u8 pg_first;

} u_delaySinc_v1;

u_delaySinc_v1* u_delaySinc_v1_alloc(int32_t maxBlock) {
	u_delaySinc_v1* p = (u_delaySinc_v1*)calloc(1, sizeof(u_delaySinc_v1));
	p->funs = u_delaySinc_v1_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bin1 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bin2 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk8 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	return p;
}

tzpl_SErr u_delaySinc_v1_free(u_delaySinc_v1* p) {
	tzpl_SErr u_delaySinc_v1_uninit(u_delaySinc_v1* p);
	u_delaySinc_v1_uninit(p);
	free(p->bin1);
	free(p->bin2);
	free(p->bk8);
	free(p);
	return tzpl_errNone;
}

static inline void u_delaySinc_v1_gather(u_delaySinc_v1* p, i32 from, i32 count) {
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[1].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin1[i * 4 + c] = src[i];
	}
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[2].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin2[i * 4 + c] = src[i];
	}
}

static inline void u_delaySinc_v1_scatter(u_delaySinc_v1* p, i32 from, i32 count) {
}

tzpl_SErr u_delaySinc_v1_init(u_delaySinc_v1* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in1 = p->bin1; (void)in1;
	f32* in2 = p->bin2; (void)in2;

	// LOOP  0 [] Init 2
	for (usize i = 0; i < 2; ++i) {
	}


	// LOOP  1 [] Init 1
	p->v3 = (f32)(p->fs); // 2 Rate


	// LOOP  3 [0 1] Init 2
	for (usize i = 0; i < 2; ++i) {
	}

	p->d0_wrpos = 0;
	f64 d0_max = 0;
	d0_max = std::max(d0_max, f64((f32(((f32 const*)p->ins[2].chans[0])[0]) * (f32)(p->fs))));
	d0_max = std::max(d0_max, f64((f32(((f32 const*)p->ins[2].chans[1])[0]) * (f32)(p->fs))));
	u64 d0_size = nextPowerOfTwo(4+u64(ceil(d0_max))+u64(p->maxBlock));
	p->d0_mask = d0_size - 1;
	p->d0[0] = (f32*)calloc(d0_size, sizeof(f32));
	p->d0[1] = (f32*)calloc(d0_size, sizeof(f32));
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_delaySinc_v1_uninit(u_delaySinc_v1* p) {
	free(p->d0[0]); p->d0[0] = nullptr;
	free(p->d0[1]); p->d0[1] = nullptr;
	return tzpl_errNone;
}

tzpl_SErr u_delaySinc_v1_reset(u_delaySinc_v1* p) {
	u_delaySinc_v1_uninit(p);
	u_delaySinc_v1_init(p);
	return tzpl_errNone;
}

void u_delaySinc_v1_process(u_delaySinc_v1* p, i32 off, i32 n) {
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
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[2].chans[c];
		for (i32 i = off; i < off + n; ++i) p->bin2[i * 4 + c] = src[i];
	}
	if (pg0 == 2) {
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv8 = p->bk8;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 4;
		f32* bv8 = r_bv8 + (bi) * pgS0 * 4;

		// LOOP  2 [1] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv8[i] = (in1[i] * p->v3); // 4 Rate
		}

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv8 = p->bk8;
		f32* in1 = r_in1 + (bi) * 4;
		f32* bv8 = r_bv8 + (bi) * pgS0 * 4;

		// LOOP  2 [1] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv8[i] = (in1[i] * p->v3); // 4 Rate
		}

	}
	{
	{
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f32* __restrict r_bv8 = p->bk8;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* bv8 = r_bv8 + (bi) * pgS0 * 4;

		// LOOP  4 [2] Audio 2
		for (usize i = 0; i < 2; ++i) {
			r_out0[i][bi] = tzpl_delay_sinc_z(p->d0[i], p->d0_wrpos, p->d0_mask, bv8[i]); // 8 Sink outlet
			p->d0[i][p->d0_wrpos & p->d0_mask] = r_in0[i][bi]; // 7
		}

		++p->d0_wrpos;
	}
	}
	}
	u_delaySinc_v1_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_delaySinc_v1_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_delaySinc_v1_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_delaySinc_v1_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_delaySinc_v1_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_delaySinc_v1_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_delaySinc_v1_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_delaySinc_v1_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_delaySinc_v1";
	def.funs = u_delaySinc_v1_funs;
	def.num_ins = 3;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"in", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"delayTime", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 10.0, 0.2, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"maxDelayTime", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_initRate}, 1, {0.0, 10.0, 0.2, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_delaySinc_1

// ---- the general body: any other arguments
namespace tzplv_u_delaySinc_g {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_delaySinc_g_funs;

typedef struct u_delaySinc_g {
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

	// delays
	f32** d0;

	u64 d0_wrpos;
	u64 d0_mask;
	// parameter groups: cached source versions
	u32* pgv1;
	u8 pg_first;

	// sizes that depend on the arguments, and each rounded up to 4
	i32 nd0, nd0p; // chans

} u_delaySinc_g;

static void u_delaySinc_g_release(u_delaySinc_g* p) {
	free(p->bin0);
	free(p->bin1);
	free(p->bin2);
	free(p->bout0);
	free(p->bk8);
	free(p->d0);
	free(p->pgv1);
	free(p);
}

u_delaySinc_g* u_delaySinc_g_allocArgs(int32_t maxBlock, const int64_t* a) {
	u_delaySinc_g* p = (u_delaySinc_g*)calloc(1, sizeof(u_delaySinc_g));
	if (!p) return nullptr;
	p->funs = u_delaySinc_g_funs;
	p->nd0 = (i32)(a[0]); p->nd0p = (p->nd0 + 3) & ~3; // chans
	if (maxBlock < 1) maxBlock = 1;
	bool ok = true;
	ok &= (p->bin0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin1 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin2 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bout0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk8 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->d0 = (decltype(p->d0))voice_calloc((size_t)(p->nd0p), sizeof(*p->d0))) != nullptr;
	ok &= (p->pgv1 = (decltype(p->pgv1))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv1))) != nullptr;
	if (!ok) { u_delaySinc_g_release(p); return nullptr; }
	return p;
}

u_delaySinc_g* u_delaySinc_g_alloc(int32_t maxBlock) {
	const int64_t a[1] = {1};
	return u_delaySinc_g_allocArgs(maxBlock, a);
}

tzpl_SErr u_delaySinc_g_free(u_delaySinc_g* p) {
	tzpl_SErr u_delaySinc_g_uninit(u_delaySinc_g* p);
	u_delaySinc_g_uninit(p);
	u_delaySinc_g_release(p);
	return tzpl_errNone;
}

static inline void u_delaySinc_g_gather(u_delaySinc_g* p, i32 from, i32 count) {
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, from, count, p->bin0);
	tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd0, p->nd0p, from, count, p->bin1);
	tzpl::dsp::portToBlock((f32* const*)p->ins[2].chans, p->nd0, p->nd0p, from, count, p->bin2);
}

static inline void u_delaySinc_g_scatter(u_delaySinc_g* p, i32 from, i32 count) {
	tzpl::dsp::blockToPort(p->bout0, p->nd0, p->nd0p, (f32* const*)p->outs[0].chans, from, count);
}

tzpl_SErr u_delaySinc_g_init(u_delaySinc_g* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in0 = p->bin0; (void)in0;
	f32* in1 = p->bin1; (void)in1;
	f32* in2 = p->bin2; (void)in2;

	// LOOP  1 [] Init 1
	p->v3 = (f32)(p->fs); // 2 Rate

	p->d0_wrpos = 0;
	f64 d0_max = 0;
	for (usize c = 0; c < (usize)p->nd0; ++c) d0_max = std::max(d0_max, f64((f32(((f32 const*)p->ins[2].chans[c])[0]) * (f32)(p->fs))));
	u64 d0_size = nextPowerOfTwo(4+u64(ceil(d0_max))+u64(p->maxBlock));
	p->d0_mask = d0_size - 1;
	for (int c = 0; c < p->nd0p; ++c) p->d0[c] = c <= p->nd0 ? (f32*)calloc(d0_size, sizeof(f32)) : p->d0[p->nd0];
	memset(p->pgv1, 0xff, sizeof(u32) * (size_t)p->nd0);
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_delaySinc_g_uninit(u_delaySinc_g* p) {
	for (int c = 0; c < p->nd0p; ++c) { if (c <= p->nd0) free(p->d0[c]); p->d0[c] = nullptr; }
	return tzpl_errNone;
}

tzpl_SErr u_delaySinc_g_reset(u_delaySinc_g* p) {
	u_delaySinc_g_uninit(p);
	u_delaySinc_g_init(p);
	return tzpl_errNone;
}

void u_delaySinc_g_process(u_delaySinc_g* p, i32 off, i32 n) {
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
	tzpl::dsp::portToBlock((f32* const*)p->ins[2].chans, p->nd0, p->nd0p, off, n, p->bin2);
	if (pg0 == 2) {
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv8 = p->bk8;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * p->nd0p;
		f32* bv8 = r_bv8 + (bi) * pgS0 * p->nd0p;

		// LOOP  2 [1] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv8[i]) = (*(f32x4*)(&in1[i]) * (f32x4)(p->v3)); // 4 Rate
		}

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv8 = p->bk8;
		f32* in1 = r_in1 + (bi) * p->nd0p;
		f32* bv8 = r_bv8 + (bi) * pgS0 * p->nd0p;

		// LOOP  2 [1] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv8[i]) = (*(f32x4*)(&in1[i]) * (f32x4)(p->v3)); // 4 Rate
		}

	}
	{
	{
	f32* __restrict r_in0 = p->bin0;
	f32* __restrict r_out0 = p->bout0;
	f32* __restrict r_bv8 = p->bk8;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * p->nd0p;
		f32* out0 = r_out0 + (bi) * p->nd0p;
		f32* bv8 = r_bv8 + (bi) * pgS0 * p->nd0p;

		// LOOP  4 [2] Audio chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)&out0[i] = [&]() -> f32x4 { auto _off = *(f32x4*)(&bv8[i]); _off[0] = tzpl_delay_time(_off[0]); u64 _di0 = u64(_off[0]); _off[1] = tzpl_delay_time(_off[1]); u64 _di1 = u64(_off[1]); _off[2] = tzpl_delay_time(_off[2]); u64 _di2 = u64(_off[2]); _off[3] = tzpl_delay_time(_off[3]); u64 _di3 = u64(_off[3]); f32x4 _s0 = f32x4{p->d0[i][(p->d0_wrpos - _di0 + 3) & p->d0_mask], p->d0[i + 1][(p->d0_wrpos - _di1 + 3) & p->d0_mask], p->d0[i + 2][(p->d0_wrpos - _di2 + 3) & p->d0_mask], p->d0[i + 3][(p->d0_wrpos - _di3 + 3) & p->d0_mask]}; f32x4 _s1 = f32x4{p->d0[i][(p->d0_wrpos - _di0 + 2) & p->d0_mask], p->d0[i + 1][(p->d0_wrpos - _di1 + 2) & p->d0_mask], p->d0[i + 2][(p->d0_wrpos - _di2 + 2) & p->d0_mask], p->d0[i + 3][(p->d0_wrpos - _di3 + 2) & p->d0_mask]}; f32x4 _s2 = f32x4{p->d0[i][(p->d0_wrpos - _di0 + 1) & p->d0_mask], p->d0[i + 1][(p->d0_wrpos - _di1 + 1) & p->d0_mask], p->d0[i + 2][(p->d0_wrpos - _di2 + 1) & p->d0_mask], p->d0[i + 3][(p->d0_wrpos - _di3 + 1) & p->d0_mask]}; f32x4 _s3 = f32x4{p->d0[i][(p->d0_wrpos - _di0) & p->d0_mask], p->d0[i + 1][(p->d0_wrpos - _di1) & p->d0_mask], p->d0[i + 2][(p->d0_wrpos - _di2) & p->d0_mask], p->d0[i + 3][(p->d0_wrpos - _di3) & p->d0_mask]}; f32x4 _s4 = f32x4{p->d0[i][(p->d0_wrpos - _di0 - 1) & p->d0_mask], p->d0[i + 1][(p->d0_wrpos - _di1 - 1) & p->d0_mask], p->d0[i + 2][(p->d0_wrpos - _di2 - 1) & p->d0_mask], p->d0[i + 3][(p->d0_wrpos - _di3 - 1) & p->d0_mask]}; f32x4 _s5 = f32x4{p->d0[i][(p->d0_wrpos - _di0 - 2) & p->d0_mask], p->d0[i + 1][(p->d0_wrpos - _di1 - 2) & p->d0_mask], p->d0[i + 2][(p->d0_wrpos - _di2 - 2) & p->d0_mask], p->d0[i + 3][(p->d0_wrpos - _di3 - 2) & p->d0_mask]}; f32x4 _s6 = f32x4{p->d0[i][(p->d0_wrpos - _di0 - 3) & p->d0_mask], p->d0[i + 1][(p->d0_wrpos - _di1 - 3) & p->d0_mask], p->d0[i + 2][(p->d0_wrpos - _di2 - 3) & p->d0_mask], p->d0[i + 3][(p->d0_wrpos - _di3 - 3) & p->d0_mask]}; f32x4 _s7 = f32x4{p->d0[i][(p->d0_wrpos - _di0 - 4) & p->d0_mask], p->d0[i + 1][(p->d0_wrpos - _di1 - 4) & p->d0_mask], p->d0[i + 2][(p->d0_wrpos - _di2 - 4) & p->d0_mask], p->d0[i + 3][(p->d0_wrpos - _di3 - 4) & p->d0_mask]}; f32x4 _frac = _off - trunc(_off); auto _sc0 = tzpl_sinc_coeffs(double(f32(_off[0]) - f32(_di0))); auto _sc1 = tzpl_sinc_coeffs(double(f32(_off[1]) - f32(_di1))); auto _sc2 = tzpl_sinc_coeffs(double(f32(_off[2]) - f32(_di2))); auto _sc3 = tzpl_sinc_coeffs(double(f32(_off[3]) - f32(_di3))); f32x4 _c0 = f32x4{f32(_sc0.c[0]), f32(_sc1.c[0]), f32(_sc2.c[0]), f32(_sc3.c[0])}; f32x4 _c1 = f32x4{f32(_sc0.c[1]), f32(_sc1.c[1]), f32(_sc2.c[1]), f32(_sc3.c[1])}; f32x4 _c2 = f32x4{f32(_sc0.c[2]), f32(_sc1.c[2]), f32(_sc2.c[2]), f32(_sc3.c[2])}; f32x4 _c3 = f32x4{f32(_sc0.c[3]), f32(_sc1.c[3]), f32(_sc2.c[3]), f32(_sc3.c[3])}; f32x4 _c4 = f32x4{f32(_sc0.c[4]), f32(_sc1.c[4]), f32(_sc2.c[4]), f32(_sc3.c[4])}; f32x4 _c5 = f32x4{f32(_sc0.c[5]), f32(_sc1.c[5]), f32(_sc2.c[5]), f32(_sc3.c[5])}; f32x4 _c6 = f32x4{f32(_sc0.c[6]), f32(_sc1.c[6]), f32(_sc2.c[6]), f32(_sc3.c[6])}; f32x4 _c7 = f32x4{f32(_sc0.c[7]), f32(_sc1.c[7]), f32(_sc2.c[7]), f32(_sc3.c[7])}; f32x4 _r = tzpl_interp_sinc(_s0, _s1, _s2, _s3, _s4, _s5, _s6, _s7, _c0, _c1, _c2, _c3, _c4, _c5, _c6, _c7); if (p->d0_wrpos < _di0 + 4) _r[0] = 0; if (p->d0_wrpos < _di1 + 4) _r[1] = 0; if (p->d0_wrpos < _di2 + 4) _r[2] = 0; if (p->d0_wrpos < _di3 + 4) _r[3] = 0; return _r; }(); // 8 Sink outlet
			f32x4 _dw0 = *(f32x4*)(&in0[i]); // 7 DelayWrite
			p->d0[i + 0][p->d0_wrpos & p->d0_mask] = _dw0[0];
			p->d0[i + 1][p->d0_wrpos & p->d0_mask] = _dw0[1];
			p->d0[i + 2][p->d0_wrpos & p->d0_mask] = _dw0[2];
			p->d0[i + 3][p->d0_wrpos & p->d0_mask] = _dw0[3];
		}

		++p->d0_wrpos;
	}
	}
	}
	u_delaySinc_g_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_delaySinc_g_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_delaySinc_g_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_delaySinc_g_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_delaySinc_g_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_delaySinc_g_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_delaySinc_g_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_delaySinc_g_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_delaySinc_g";
	def.funs = u_delaySinc_g_funs;
	def.num_ins = 3;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"in", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"delayTime", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 10.0, 0.2, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"maxDelayTime", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_initRate}, 1, {0.0, 10.0, 0.2, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}


static tzpl_SErr u_delaySinc_g_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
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
	tzpl_ArgDefList list = {1, args, u_delaySinc_g_shapes, (tzpl_SynthData* (*)(int32_t, const int64_t*))u_delaySinc_g_allocArgs};
	return list;
}



} // namespace tzplv_u_delaySinc_g

namespace {
struct u_delaySinc_Variants {
	tzpl_SynthDef defs[2];
	u_delaySinc_Variants() {
		defs[0] = tzplv_u_delaySinc_0::load();
		defs[1] = tzplv_u_delaySinc_1::load();
	}
};
u_delaySinc_Variants const& u_delaySinc_variants() { static u_delaySinc_Variants v; return v; }
const int64_t u_delaySinc_variantArgs[2][1] = {
	{1},
	{2},
};
int u_delaySinc_findVariant(const int64_t* a) {
	for (int k = 0; k < 2; ++k) {
		bool same = true;
		for (int i = 0; i < 1; ++i) same = same && a[i] == u_delaySinc_variantArgs[k][i];
		if (same) return k;
	}
	return -1;
}
} // namespace

static tzpl_SErr u_delaySinc_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
	return tzplv_u_delaySinc_g::loadArgDefs().shapes(a, ins, outs);
}

static tzpl_SynthData* u_delaySinc_allocArgs(int32_t maxBlock, const int64_t* a) {
	int k = u_delaySinc_findVariant(a);
	if (k < 0) return tzplv_u_delaySinc_g::loadArgDefs().alloc(maxBlock, a);
	tzpl_SynthDef const& d = u_delaySinc_variants().defs[k];
	tzpl_SynthData* p = d.funs.alloc(maxBlock);
	if (p) p->funs = d.funs;
	return p;
}

static tzpl_SynthDef load() {
	tzpl_SynthDef def = u_delaySinc_variants().defs[0];
	def.name = "u_delaySinc";
	return def;
}

static tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = {
		{"chans", 1},
	};
	tzpl_ArgDefList list = {1, args, u_delaySinc_shapes, u_delaySinc_allocArgs};
	return list;
}

extern "C" const tzpl_StaticPlugin tzplp_u_delaySinc = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	loadArgDefs,
};
