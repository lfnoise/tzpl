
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

// ---- variant 0: u_backwardIntegrator(1)
namespace tzplv_u_backwardIntegrator_0 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_backwardIntegrator_v0_funs;

typedef struct u_backwardIntegrator_v0 {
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
	f32 v2;

	// block buffers (maxBlock rows)
	f32* rc0_x;
	f32* rc0_a;
	f32* rc0_b;
	f32* rc0_w;
	f32* bt4;

	// delays
	f32 d0;

	u64 d0_mask;
} u_backwardIntegrator_v0;

u_backwardIntegrator_v0* u_backwardIntegrator_v0_alloc(int32_t maxBlock) {
	u_backwardIntegrator_v0* p = (u_backwardIntegrator_v0*)calloc(1, sizeof(u_backwardIntegrator_v0));
	p->funs = u_backwardIntegrator_v0_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bt4 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_x = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_a = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_b = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_w = (f32*)calloc((size_t)maxBlock * 1 + 1, sizeof(f32));
	return p;
}

tzpl_SErr u_backwardIntegrator_v0_free(u_backwardIntegrator_v0* p) {
	tzpl_SErr u_backwardIntegrator_v0_uninit(u_backwardIntegrator_v0* p);
	u_backwardIntegrator_v0_uninit(p);
	free(p->bt4);
	free(p->rc0_x);
	free(p->rc0_a);
	free(p->rc0_b);
	free(p->rc0_w);
	free(p);
	return tzpl_errNone;
}

static inline void u_backwardIntegrator_v0_gather(u_backwardIntegrator_v0* p, i32 from, i32 count) {
}

static inline void u_backwardIntegrator_v0_scatter(u_backwardIntegrator_v0* p, i32 from, i32 count) {
}

tzpl_SErr u_backwardIntegrator_v0_init(u_backwardIntegrator_v0* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z0[1] = {}; f32* in0 = z0; (void)in0;

	// LOOP  1 [] Init 1
	p->v2 = (f32)(p->sd); // 2 Rate

	return tzpl_errNone;
}

tzpl_SErr u_backwardIntegrator_v0_uninit(u_backwardIntegrator_v0* p) {
	return tzpl_errNone;
}

tzpl_SErr u_backwardIntegrator_v0_reset(u_backwardIntegrator_v0* p) {
	u_backwardIntegrator_v0_uninit(p);
	u_backwardIntegrator_v0_init(p);
	return tzpl_errNone;
}

void u_backwardIntegrator_v0_process(u_backwardIntegrator_v0* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	{
	for (i32 bi = off; bi < off + n; ++bi) {

		// LOOP  0 [] Audio 1
	}
	}
	{ // recurrence 0: block form (scan+)
	f32* __restrict r_x = p->rc0_x;
	f32* __restrict r_a = p->rc0_a;
	f32* __restrict r_b = p->rc0_b;
	f32* __restrict r_w = p->rc0_w + 1;
	{
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		r_x[bi] = (in0[0] * p->v2);
	}
	}
	f32 s = p->d0;
	r_w[off - 1] = s;
	tzpl::dsp::scanSumBlock(r_x + off, r_w + off, n, s);
	{
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_v4 = p->bt4;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32& v4 = r_v4[bi];
		f32 rv = r_w[bi - 1];

		// LOOP  2 [0 1] Audio 1
		v4 = (rv + (in0[0] * p->v2)); // 3 FanOut

	}
	}
	p->d0 = s;
	}
	{
	f32* __restrict r_out0 = (f32*)p->outs[0].chans[0];
	f32* __restrict r_v4 = p->bt4;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* out0 = r_out0 + (bi) * 1;
		f32& v4 = r_v4[bi];

		// LOOP  3 [2] Audio 1
		out0[0] = v4; // 5 Sink outlet

	}
	}
	u_backwardIntegrator_v0_scatter(p, off, n);
}

tzpl_SynthFuns u_backwardIntegrator_v0_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_backwardIntegrator_v0_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_backwardIntegrator_v0_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_backwardIntegrator_v0_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_backwardIntegrator_v0_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_backwardIntegrator_v0_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_backwardIntegrator_v0_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_backwardIntegrator_v0";
	def.funs = u_backwardIntegrator_v0_funs;
	def.num_ins = 1;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_backwardIntegrator_0

// ---- variant 1: u_backwardIntegrator(2)
namespace tzplv_u_backwardIntegrator_1 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_backwardIntegrator_v1_funs;

typedef struct u_backwardIntegrator_v1 {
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
	f32 v2;

	// delays
	f32 d0[2];

	u64 d0_mask;
} u_backwardIntegrator_v1;

u_backwardIntegrator_v1* u_backwardIntegrator_v1_alloc(int32_t maxBlock) {
	u_backwardIntegrator_v1* p = (u_backwardIntegrator_v1*)calloc(1, sizeof(u_backwardIntegrator_v1));
	p->funs = u_backwardIntegrator_v1_funs;
	if (maxBlock < 1) maxBlock = 1;
	return p;
}

tzpl_SErr u_backwardIntegrator_v1_free(u_backwardIntegrator_v1* p) {
	tzpl_SErr u_backwardIntegrator_v1_uninit(u_backwardIntegrator_v1* p);
	u_backwardIntegrator_v1_uninit(p);
	free(p);
	return tzpl_errNone;
}

static inline void u_backwardIntegrator_v1_gather(u_backwardIntegrator_v1* p, i32 from, i32 count) {
}

static inline void u_backwardIntegrator_v1_scatter(u_backwardIntegrator_v1* p, i32 from, i32 count) {
}

tzpl_SErr u_backwardIntegrator_v1_init(u_backwardIntegrator_v1* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;

	// LOOP  1 [] Init 1
	p->v2 = (f32)(p->sd); // 2 Rate

	return tzpl_errNone;
}

tzpl_SErr u_backwardIntegrator_v1_uninit(u_backwardIntegrator_v1* p) {
	return tzpl_errNone;
}

tzpl_SErr u_backwardIntegrator_v1_reset(u_backwardIntegrator_v1* p) {
	u_backwardIntegrator_v1_uninit(p);
	u_backwardIntegrator_v1_init(p);
	return tzpl_errNone;
}

void u_backwardIntegrator_v1_process(u_backwardIntegrator_v1* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	{
	alignas(32) f32 l_d0[2]; std::memcpy(l_d0, p->d0, sizeof l_d0);
	auto const l_v2 = p->v2;
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	for (i32 bi = off; bi < off + n; ++bi) {

		// LOOP  0 [1] Audio 2
		for (usize i = 0; i < 2; ++i) {
			f32 v4 = (l_d0[i] + (r_in0[i][bi] * l_v2)); // 3 FanOut
			l_d0[i] = v4; // 4
			r_out0[i][bi] = v4; // 5 Sink outlet
		}

	}
	std::memcpy(p->d0, l_d0, sizeof l_d0);
	}
	u_backwardIntegrator_v1_scatter(p, off, n);
}

tzpl_SynthFuns u_backwardIntegrator_v1_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_backwardIntegrator_v1_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_backwardIntegrator_v1_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_backwardIntegrator_v1_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_backwardIntegrator_v1_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_backwardIntegrator_v1_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_backwardIntegrator_v1_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_backwardIntegrator_v1";
	def.funs = u_backwardIntegrator_v1_funs;
	def.num_ins = 1;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_backwardIntegrator_1

// ---- the general body: any other arguments
namespace tzplv_u_backwardIntegrator_g {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_backwardIntegrator_g_funs;

typedef struct u_backwardIntegrator_g {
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
	f32 v2;

	// delays
	f32* d0;

	u64 d0_mask;
	// sizes that depend on the arguments, and each rounded up to 4
	i32 nd0, nd0p; // chans

} u_backwardIntegrator_g;

static void u_backwardIntegrator_g_release(u_backwardIntegrator_g* p) {
	free(p->bin0);
	free(p->bout0);
	free(p->d0);
	free(p);
}

u_backwardIntegrator_g* u_backwardIntegrator_g_allocArgs(int32_t maxBlock, const int64_t* a) {
	u_backwardIntegrator_g* p = (u_backwardIntegrator_g*)calloc(1, sizeof(u_backwardIntegrator_g));
	if (!p) return nullptr;
	p->funs = u_backwardIntegrator_g_funs;
	p->nd0 = (i32)(a[0]); p->nd0p = (p->nd0 + 3) & ~3; // chans
	if (maxBlock < 1) maxBlock = 1;
	bool ok = true;
	ok &= (p->bin0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bout0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->d0 = (decltype(p->d0))voice_calloc((size_t)(p->nd0p), sizeof(*p->d0))) != nullptr;
	if (!ok) { u_backwardIntegrator_g_release(p); return nullptr; }
	return p;
}

u_backwardIntegrator_g* u_backwardIntegrator_g_alloc(int32_t maxBlock) {
	const int64_t a[1] = {1};
	return u_backwardIntegrator_g_allocArgs(maxBlock, a);
}

tzpl_SErr u_backwardIntegrator_g_free(u_backwardIntegrator_g* p) {
	tzpl_SErr u_backwardIntegrator_g_uninit(u_backwardIntegrator_g* p);
	u_backwardIntegrator_g_uninit(p);
	u_backwardIntegrator_g_release(p);
	return tzpl_errNone;
}

static inline void u_backwardIntegrator_g_gather(u_backwardIntegrator_g* p, i32 from, i32 count) {
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, from, count, p->bin0);
}

static inline void u_backwardIntegrator_g_scatter(u_backwardIntegrator_g* p, i32 from, i32 count) {
	tzpl::dsp::blockToPort(p->bout0, p->nd0, p->nd0p, (f32* const*)p->outs[0].chans, from, count);
}

tzpl_SErr u_backwardIntegrator_g_init(u_backwardIntegrator_g* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in0 = p->bin0; (void)in0;

	// LOOP  1 [] Init 1
	p->v2 = (f32)(p->sd); // 2 Rate

	return tzpl_errNone;
}

tzpl_SErr u_backwardIntegrator_g_uninit(u_backwardIntegrator_g* p) {
	return tzpl_errNone;
}

tzpl_SErr u_backwardIntegrator_g_reset(u_backwardIntegrator_g* p) {
	u_backwardIntegrator_g_uninit(p);
	u_backwardIntegrator_g_init(p);
	return tzpl_errNone;
}

void u_backwardIntegrator_g_process(u_backwardIntegrator_g* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, off, n, p->bin0);
	{
	auto const l_v2 = p->v2;
	f32* __restrict r_in0 = p->bin0;
	f32* __restrict r_out0 = p->bout0;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * p->nd0p;
		f32* out0 = r_out0 + (bi) * p->nd0p;

		// LOOP  0 [1] Audio chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			f32x4 v4 = (*(f32x4*)(&p->d0[i]) + (*(f32x4*)(&in0[i]) * (f32x4)(l_v2))); // 3 FanOut
			*(f32x4*)(&p->d0[i]) = v4; // 4 DelayWrite
			*(f32x4*)&out0[i] = v4; // 5 Sink outlet
		}

	}
	}
	u_backwardIntegrator_g_scatter(p, off, n);
}

tzpl_SynthFuns u_backwardIntegrator_g_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_backwardIntegrator_g_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_backwardIntegrator_g_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_backwardIntegrator_g_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_backwardIntegrator_g_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_backwardIntegrator_g_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_backwardIntegrator_g_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_backwardIntegrator_g";
	def.funs = u_backwardIntegrator_g_funs;
	def.num_ins = 1;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}


static tzpl_SErr u_backwardIntegrator_g_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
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
	tzpl_ArgDefList list = {1, args, u_backwardIntegrator_g_shapes, (tzpl_SynthData* (*)(int32_t, const int64_t*))u_backwardIntegrator_g_allocArgs};
	return list;
}



} // namespace tzplv_u_backwardIntegrator_g

namespace {
struct u_backwardIntegrator_Variants {
	tzpl_SynthDef defs[2];
	u_backwardIntegrator_Variants() {
		defs[0] = tzplv_u_backwardIntegrator_0::load();
		defs[1] = tzplv_u_backwardIntegrator_1::load();
	}
};
u_backwardIntegrator_Variants const& u_backwardIntegrator_variants() { static u_backwardIntegrator_Variants v; return v; }
const int64_t u_backwardIntegrator_variantArgs[2][1] = {
	{1},
	{2},
};
int u_backwardIntegrator_findVariant(const int64_t* a) {
	for (int k = 0; k < 2; ++k) {
		bool same = true;
		for (int i = 0; i < 1; ++i) same = same && a[i] == u_backwardIntegrator_variantArgs[k][i];
		if (same) return k;
	}
	return -1;
}
} // namespace

static tzpl_SErr u_backwardIntegrator_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
	return tzplv_u_backwardIntegrator_g::loadArgDefs().shapes(a, ins, outs);
}

static tzpl_SynthData* u_backwardIntegrator_allocArgs(int32_t maxBlock, const int64_t* a) {
	int k = u_backwardIntegrator_findVariant(a);
	if (k < 0) return tzplv_u_backwardIntegrator_g::loadArgDefs().alloc(maxBlock, a);
	tzpl_SynthDef const& d = u_backwardIntegrator_variants().defs[k];
	tzpl_SynthData* p = d.funs.alloc(maxBlock);
	if (p) p->funs = d.funs;
	return p;
}

static tzpl_SynthDef load() {
	tzpl_SynthDef def = u_backwardIntegrator_variants().defs[0];
	def.name = "u_backwardIntegrator";
	return def;
}

static tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = {
		{"chans", 1},
	};
	tzpl_ArgDefList list = {1, args, u_backwardIntegrator_shapes, u_backwardIntegrator_allocArgs};
	return list;
}

extern "C" const tzpl_StaticPlugin tzplp_u_backwardIntegrator = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	loadArgDefs,
};
