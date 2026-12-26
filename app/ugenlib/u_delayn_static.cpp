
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

// ---- variant 0: u_delayn(1)
namespace tzplv_u_delayn_0 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_delayn_v0_funs;

typedef struct u_delayn_v0 {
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

	// delays
	f32 *d0;

	u64 d0_wrpos;
	u64 d0_mask;
} u_delayn_v0;

u_delayn_v0* u_delayn_v0_alloc(int32_t maxBlock) {
	u_delayn_v0* p = (u_delayn_v0*)calloc(1, sizeof(u_delayn_v0));
	p->funs = u_delayn_v0_funs;
	if (maxBlock < 1) maxBlock = 1;
	return p;
}

tzpl_SErr u_delayn_v0_free(u_delayn_v0* p) {
	tzpl_SErr u_delayn_v0_uninit(u_delayn_v0* p);
	u_delayn_v0_uninit(p);
	free(p);
	return tzpl_errNone;
}

static inline void u_delayn_v0_gather(u_delayn_v0* p, i32 from, i32 count) {
}

static inline void u_delayn_v0_scatter(u_delayn_v0* p, i32 from, i32 count) {
}

tzpl_SErr u_delayn_v0_init(u_delayn_v0* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z0[1] = {}; f32* in0 = z0; (void)in0;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;
	static f32 z2[1] = {}; f32* in2 = z2; (void)in2;

	// LOOP  0 [] Init 1
	f32 v3 = (f32)(p->fs); // 2 FanOut
	p->v8 = (f32(((f32 const*)p->ins[1].chans[0])[0]) * v3); // 4 Rate

	p->d0_wrpos = 0;
	u64 d0_size = nextPowerOfTwo(4+u64(ceil((f32(((f32 const*)p->ins[2].chans[0])[0]) * (f32)(p->fs))))+u64(p->maxBlock));
	p->d0_mask = d0_size - 1;
	p->d0 = (f32*)calloc(d0_size, sizeof(f32));
	return tzpl_errNone;
}

tzpl_SErr u_delayn_v0_uninit(u_delayn_v0* p) {
	free(p->d0); p->d0 = nullptr;
	return tzpl_errNone;
}

tzpl_SErr u_delayn_v0_reset(u_delayn_v0* p) {
	u_delayn_v0_uninit(p);
	u_delayn_v0_init(p);
	return tzpl_errNone;
}

void u_delayn_v0_process(u_delayn_v0* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	{
	auto const l_v8 = p->v8;
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_out0 = (f32*)p->outs[0].chans[0];
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32* out0 = r_out0 + (bi) * 1;

		// LOOP  1 [0] Audio 1
		out0[0] = tzpl_delay_none_z(p->d0, p->d0_wrpos, p->d0_mask, l_v8); // 8 Sink outlet
		p->d0[p->d0_wrpos & p->d0_mask] = in0[0]; // 7

		++p->d0_wrpos;
	}
	}
	u_delayn_v0_scatter(p, off, n);
}

tzpl_SynthFuns u_delayn_v0_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_delayn_v0_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_delayn_v0_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_delayn_v0_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_delayn_v0_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_delayn_v0_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_delayn_v0_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_delayn_v0";
	def.funs = u_delayn_v0_funs;
	def.num_ins = 3;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"in", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"delayTime", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_initRate}, 1, {0.0, 10.0, 0.2, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"maxDelayTime", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_initRate}, 1, {0.0, 10.0, 0.2, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_delayn_0

// ---- variant 1: u_delayn(2)
namespace tzplv_u_delayn_1 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_delayn_v1_funs;

typedef struct u_delayn_v1 {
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
	f32 v8[2];

	// delays
	f32 *d0[2];

	u64 d0_wrpos;
	u64 d0_mask;
} u_delayn_v1;

u_delayn_v1* u_delayn_v1_alloc(int32_t maxBlock) {
	u_delayn_v1* p = (u_delayn_v1*)calloc(1, sizeof(u_delayn_v1));
	p->funs = u_delayn_v1_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bin1 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bin2 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	return p;
}

tzpl_SErr u_delayn_v1_free(u_delayn_v1* p) {
	tzpl_SErr u_delayn_v1_uninit(u_delayn_v1* p);
	u_delayn_v1_uninit(p);
	free(p->bin1);
	free(p->bin2);
	free(p);
	return tzpl_errNone;
}

static inline void u_delayn_v1_gather(u_delayn_v1* p, i32 from, i32 count) {
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[1].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin1[i * 4 + c] = src[i];
	}
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[2].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin2[i * 4 + c] = src[i];
	}
}

static inline void u_delayn_v1_scatter(u_delayn_v1* p, i32 from, i32 count) {
}

tzpl_SErr u_delayn_v1_init(u_delayn_v1* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in1 = p->bin1; (void)in1;
	f32* in2 = p->bin2; (void)in2;

	// LOOP  0 [] Init 2
	for (usize i = 0; i < 2; ++i) {
	}


	// LOOP  1 [] Init 1
	f32 v3 = (f32)(p->fs); // 2 Broadcast


	// LOOP  2 [0 1] Init 2
	for (usize i = 0; i < 2; ++i) {
		p->v8[i] = (f32(((f32 const*)p->ins[1].chans[i])[0]) * v3); // 4 Rate
	}

	p->d0_wrpos = 0;
	f64 d0_max = 0;
	d0_max = std::max(d0_max, f64((f32(((f32 const*)p->ins[2].chans[0])[0]) * (f32)(p->fs))));
	d0_max = std::max(d0_max, f64((f32(((f32 const*)p->ins[2].chans[1])[0]) * (f32)(p->fs))));
	u64 d0_size = nextPowerOfTwo(4+u64(ceil(d0_max))+u64(p->maxBlock));
	p->d0_mask = d0_size - 1;
	p->d0[0] = (f32*)calloc(d0_size, sizeof(f32));
	p->d0[1] = (f32*)calloc(d0_size, sizeof(f32));
	return tzpl_errNone;
}

tzpl_SErr u_delayn_v1_uninit(u_delayn_v1* p) {
	free(p->d0[0]); p->d0[0] = nullptr;
	free(p->d0[1]); p->d0[1] = nullptr;
	return tzpl_errNone;
}

tzpl_SErr u_delayn_v1_reset(u_delayn_v1* p) {
	u_delayn_v1_uninit(p);
	u_delayn_v1_init(p);
	return tzpl_errNone;
}

void u_delayn_v1_process(u_delayn_v1* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[1].chans[c];
		for (i32 i = off; i < off + n; ++i) p->bin1[i * 4 + c] = src[i];
	}
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[2].chans[c];
		for (i32 i = off; i < off + n; ++i) p->bin2[i * 4 + c] = src[i];
	}
	{
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	for (i32 bi = off; bi < off + n; ++bi) {

		// LOOP  3 [2] Audio 2
		for (usize i = 0; i < 2; ++i) {
			r_out0[i][bi] = tzpl_delay_none_z(p->d0[i], p->d0_wrpos, p->d0_mask, p->v8[i]); // 8 Sink outlet
			p->d0[i][p->d0_wrpos & p->d0_mask] = r_in0[i][bi]; // 7
		}

		++p->d0_wrpos;
	}
	}
	u_delayn_v1_scatter(p, off, n);
}

tzpl_SynthFuns u_delayn_v1_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_delayn_v1_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_delayn_v1_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_delayn_v1_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_delayn_v1_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_delayn_v1_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_delayn_v1_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_delayn_v1";
	def.funs = u_delayn_v1_funs;
	def.num_ins = 3;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"in", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"delayTime", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_initRate}, 1, {0.0, 10.0, 0.2, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"maxDelayTime", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_initRate}, 1, {0.0, 10.0, 0.2, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_delayn_1

// ---- the general body: any other arguments
namespace tzplv_u_delayn_g {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_delayn_g_funs;

typedef struct u_delayn_g {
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
	f32* v8;

	// delays
	f32** d0;

	u64 d0_wrpos;
	u64 d0_mask;
	// sizes that depend on the arguments, and each rounded up to 4
	i32 nd0, nd0p; // chans

} u_delayn_g;

static void u_delayn_g_release(u_delayn_g* p) {
	free(p->bin0);
	free(p->bin1);
	free(p->bin2);
	free(p->bout0);
	free(p->v8);
	free(p->d0);
	free(p);
}

u_delayn_g* u_delayn_g_allocArgs(int32_t maxBlock, const int64_t* a) {
	u_delayn_g* p = (u_delayn_g*)calloc(1, sizeof(u_delayn_g));
	if (!p) return nullptr;
	p->funs = u_delayn_g_funs;
	p->nd0 = (i32)(a[0]); p->nd0p = (p->nd0 + 3) & ~3; // chans
	if (maxBlock < 1) maxBlock = 1;
	bool ok = true;
	ok &= (p->bin0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin1 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin2 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bout0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->v8 = (decltype(p->v8))voice_calloc((size_t)(p->nd0p), sizeof(*p->v8))) != nullptr;
	ok &= (p->d0 = (decltype(p->d0))voice_calloc((size_t)(p->nd0p), sizeof(*p->d0))) != nullptr;
	if (!ok) { u_delayn_g_release(p); return nullptr; }
	return p;
}

u_delayn_g* u_delayn_g_alloc(int32_t maxBlock) {
	const int64_t a[1] = {1};
	return u_delayn_g_allocArgs(maxBlock, a);
}

tzpl_SErr u_delayn_g_free(u_delayn_g* p) {
	tzpl_SErr u_delayn_g_uninit(u_delayn_g* p);
	u_delayn_g_uninit(p);
	u_delayn_g_release(p);
	return tzpl_errNone;
}

static inline void u_delayn_g_gather(u_delayn_g* p, i32 from, i32 count) {
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, from, count, p->bin0);
	tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd0, p->nd0p, from, count, p->bin1);
	tzpl::dsp::portToBlock((f32* const*)p->ins[2].chans, p->nd0, p->nd0p, from, count, p->bin2);
}

static inline void u_delayn_g_scatter(u_delayn_g* p, i32 from, i32 count) {
	tzpl::dsp::blockToPort(p->bout0, p->nd0, p->nd0p, (f32* const*)p->outs[0].chans, from, count);
}

tzpl_SErr u_delayn_g_init(u_delayn_g* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in0 = p->bin0; (void)in0;
	f32* in1 = p->bin1; (void)in1;
	f32* in2 = p->bin2; (void)in2;

	// LOOP  1 [] Init 1
	f32 v3 = (f32)(p->fs); // 2 Broadcast


	// LOOP  2 [0 1] Init chans
	// SIMD 4x (padded)
	for (usize i = 0; i < (usize)p->nd0p; i += 4) {
		*(f32x4*)(&p->v8[i]) = (f32(((f32 const*)p->ins[1].chans[i])[0]) * (f32x4)(v3)); // 4 Rate
	}

	p->d0_wrpos = 0;
	f64 d0_max = 0;
	for (usize c = 0; c < (usize)p->nd0; ++c) d0_max = std::max(d0_max, f64((f32(((f32 const*)p->ins[2].chans[c])[0]) * (f32)(p->fs))));
	u64 d0_size = nextPowerOfTwo(4+u64(ceil(d0_max))+u64(p->maxBlock));
	p->d0_mask = d0_size - 1;
	for (int c = 0; c < p->nd0p; ++c) p->d0[c] = c <= p->nd0 ? (f32*)calloc(d0_size, sizeof(f32)) : p->d0[p->nd0];
	return tzpl_errNone;
}

tzpl_SErr u_delayn_g_uninit(u_delayn_g* p) {
	for (int c = 0; c < p->nd0p; ++c) { if (c <= p->nd0) free(p->d0[c]); p->d0[c] = nullptr; }
	return tzpl_errNone;
}

tzpl_SErr u_delayn_g_reset(u_delayn_g* p) {
	u_delayn_g_uninit(p);
	u_delayn_g_init(p);
	return tzpl_errNone;
}

void u_delayn_g_process(u_delayn_g* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, off, n, p->bin0);
	tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd0, p->nd0p, off, n, p->bin1);
	tzpl::dsp::portToBlock((f32* const*)p->ins[2].chans, p->nd0, p->nd0p, off, n, p->bin2);
	{
	f32* __restrict r_in0 = p->bin0;
	f32* __restrict r_out0 = p->bout0;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * p->nd0p;
		f32* out0 = r_out0 + (bi) * p->nd0p;

		// LOOP  3 [2] Audio chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)&out0[i] = f32x4{tzpl_delay_none_z(p->d0[i], p->d0_wrpos, p->d0_mask, (*(f32x4*)(&p->v8[i]))[0]), tzpl_delay_none_z(p->d0[i + 1], p->d0_wrpos, p->d0_mask, (*(f32x4*)(&p->v8[i]))[1]), tzpl_delay_none_z(p->d0[i + 2], p->d0_wrpos, p->d0_mask, (*(f32x4*)(&p->v8[i]))[2]), tzpl_delay_none_z(p->d0[i + 3], p->d0_wrpos, p->d0_mask, (*(f32x4*)(&p->v8[i]))[3])}; // 8 Sink outlet
			f32x4 _dw0 = *(f32x4*)(&in0[i]); // 7 DelayWrite
			p->d0[i + 0][p->d0_wrpos & p->d0_mask] = _dw0[0];
			p->d0[i + 1][p->d0_wrpos & p->d0_mask] = _dw0[1];
			p->d0[i + 2][p->d0_wrpos & p->d0_mask] = _dw0[2];
			p->d0[i + 3][p->d0_wrpos & p->d0_mask] = _dw0[3];
		}

		++p->d0_wrpos;
	}
	}
	u_delayn_g_scatter(p, off, n);
}

tzpl_SynthFuns u_delayn_g_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_delayn_g_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_delayn_g_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_delayn_g_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_delayn_g_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_delayn_g_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_delayn_g_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_delayn_g";
	def.funs = u_delayn_g_funs;
	def.num_ins = 3;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"in", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"delayTime", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_initRate}, 1, {0.0, 10.0, 0.2, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"maxDelayTime", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_initRate}, 1, {0.0, 10.0, 0.2, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}


static tzpl_SErr u_delayn_g_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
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
	tzpl_ArgDefList list = {1, args, u_delayn_g_shapes, (tzpl_SynthData* (*)(int32_t, const int64_t*))u_delayn_g_allocArgs};
	return list;
}



} // namespace tzplv_u_delayn_g

namespace {
struct u_delayn_Variants {
	tzpl_SynthDef defs[2];
	u_delayn_Variants() {
		defs[0] = tzplv_u_delayn_0::load();
		defs[1] = tzplv_u_delayn_1::load();
	}
};
u_delayn_Variants const& u_delayn_variants() { static u_delayn_Variants v; return v; }
const int64_t u_delayn_variantArgs[2][1] = {
	{1},
	{2},
};
int u_delayn_findVariant(const int64_t* a) {
	for (int k = 0; k < 2; ++k) {
		bool same = true;
		for (int i = 0; i < 1; ++i) same = same && a[i] == u_delayn_variantArgs[k][i];
		if (same) return k;
	}
	return -1;
}
} // namespace

static tzpl_SErr u_delayn_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
	return tzplv_u_delayn_g::loadArgDefs().shapes(a, ins, outs);
}

static tzpl_SynthData* u_delayn_allocArgs(int32_t maxBlock, const int64_t* a) {
	int k = u_delayn_findVariant(a);
	if (k < 0) return tzplv_u_delayn_g::loadArgDefs().alloc(maxBlock, a);
	tzpl_SynthDef const& d = u_delayn_variants().defs[k];
	tzpl_SynthData* p = d.funs.alloc(maxBlock);
	if (p) p->funs = d.funs;
	return p;
}

static tzpl_SynthDef load() {
	tzpl_SynthDef def = u_delayn_variants().defs[0];
	def.name = "u_delayn";
	return def;
}

static tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = {
		{"chans", 1},
	};
	tzpl_ArgDefList list = {1, args, u_delayn_shapes, u_delayn_allocArgs};
	return list;
}

extern "C" const tzpl_StaticPlugin tzplp_u_delayn = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	loadArgDefs,
};
