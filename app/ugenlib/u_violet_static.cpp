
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

// ---- variant 0: u_violet(1)
namespace tzplv_u_violet_0 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_violet_v0_funs;

typedef struct u_violet_v0 {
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
	RandState1 rgen0;

	// delays
	f32 d0;

	u64 d0_mask;
} u_violet_v0;

u_violet_v0* u_violet_v0_alloc(int32_t maxBlock) {
	u_violet_v0* p = (u_violet_v0*)calloc(1, sizeof(u_violet_v0));
	p->funs = u_violet_v0_funs;
	if (maxBlock < 1) maxBlock = 1;
	return p;
}

tzpl_SErr u_violet_v0_free(u_violet_v0* p) {
	tzpl_SErr u_violet_v0_uninit(u_violet_v0* p);
	u_violet_v0_uninit(p);
	free(p);
	return tzpl_errNone;
}

static inline void u_violet_v0_gather(u_violet_v0* p, i32 from, i32 count) {
}

static inline void u_violet_v0_scatter(u_violet_v0* p, i32 from, i32 count) {
}

tzpl_SErr u_violet_v0_init(u_violet_v0* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	arc4seedrand(p->rgen0);
	return tzpl_errNone;
}

tzpl_SErr u_violet_v0_uninit(u_violet_v0* p) {
	return tzpl_errNone;
}

tzpl_SErr u_violet_v0_reset(u_violet_v0* p) {
	u_violet_v0_uninit(p);
	u_violet_v0_init(p);
	return tzpl_errNone;
}

void u_violet_v0_process(u_violet_v0* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	{
	f32 l_d0 = p->d0;
	f32* __restrict r_out0 = (f32*)p->outs[0].chans[0];
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* out0 = r_out0 + (bi) * 1;

		// LOOP  0 [] Audio 1
		f32 v0 = birandf(p->rgen0); // 1 FanOut
		out0[0] = (0.5f * (v0 - l_d0)); // 3 Sink outlet
		l_d0 = v0; // 2

	}
	p->d0 = l_d0;
	}
	u_violet_v0_scatter(p, off, n);
}

tzpl_SynthFuns u_violet_v0_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_violet_v0_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_violet_v0_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_violet_v0_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_violet_v0_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_violet_v0_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_violet_v0_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_violet_v0";
	def.funs = u_violet_v0_funs;
	def.num_ins = 0;
	def.num_outs = 1;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_violet_0

// ---- variant 1: u_violet(2)
namespace tzplv_u_violet_1 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_violet_v1_funs;

typedef struct u_violet_v1 {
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
	RandState1 rgen0;

	// delays
	f32 d0[2];

	u64 d0_mask;
} u_violet_v1;

u_violet_v1* u_violet_v1_alloc(int32_t maxBlock) {
	u_violet_v1* p = (u_violet_v1*)calloc(1, sizeof(u_violet_v1));
	p->funs = u_violet_v1_funs;
	if (maxBlock < 1) maxBlock = 1;
	return p;
}

tzpl_SErr u_violet_v1_free(u_violet_v1* p) {
	tzpl_SErr u_violet_v1_uninit(u_violet_v1* p);
	u_violet_v1_uninit(p);
	free(p);
	return tzpl_errNone;
}

static inline void u_violet_v1_gather(u_violet_v1* p, i32 from, i32 count) {
}

static inline void u_violet_v1_scatter(u_violet_v1* p, i32 from, i32 count) {
}

tzpl_SErr u_violet_v1_init(u_violet_v1* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	arc4seedrand(p->rgen0);
	return tzpl_errNone;
}

tzpl_SErr u_violet_v1_uninit(u_violet_v1* p) {
	return tzpl_errNone;
}

tzpl_SErr u_violet_v1_reset(u_violet_v1* p) {
	u_violet_v1_uninit(p);
	u_violet_v1_init(p);
	return tzpl_errNone;
}

void u_violet_v1_process(u_violet_v1* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	{
	alignas(32) f32 l_d0[2]; std::memcpy(l_d0, p->d0, sizeof l_d0);
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	for (i32 bi = off; bi < off + n; ++bi) {

		// LOOP  0 [] Audio 2
		for (usize i = 0; i < 2; ++i) {
			f32 v0 = birandf(p->rgen0); // 1 FanOut
			r_out0[i][bi] = (0.5f * (v0 - l_d0[i])); // 3 Sink outlet
			l_d0[i] = v0; // 2
		}

	}
	std::memcpy(p->d0, l_d0, sizeof l_d0);
	}
	u_violet_v1_scatter(p, off, n);
}

tzpl_SynthFuns u_violet_v1_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_violet_v1_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_violet_v1_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_violet_v1_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_violet_v1_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_violet_v1_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_violet_v1_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_violet_v1";
	def.funs = u_violet_v1_funs;
	def.num_ins = 0;
	def.num_outs = 1;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_violet_1

// ---- the general body: any other arguments
namespace tzplv_u_violet_g {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_violet_g_funs;

typedef struct u_violet_g {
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
	f32* bout0;

	// instance variables
	RandState1 rgen0;

	// delays
	f32* d0;

	u64 d0_mask;
	// sizes that depend on the arguments, and each rounded up to 4
	i32 nd0, nd0p; // chans

} u_violet_g;

static void u_violet_g_release(u_violet_g* p) {
	free(p->bout0);
	free(p->d0);
	free(p);
}

u_violet_g* u_violet_g_allocArgs(int32_t maxBlock, const int64_t* a) {
	u_violet_g* p = (u_violet_g*)calloc(1, sizeof(u_violet_g));
	if (!p) return nullptr;
	p->funs = u_violet_g_funs;
	p->nd0 = (i32)(a[0]); p->nd0p = (p->nd0 + 3) & ~3; // chans
	if (maxBlock < 1) maxBlock = 1;
	bool ok = true;
	ok &= (p->bout0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->d0 = (decltype(p->d0))voice_calloc((size_t)(p->nd0p), sizeof(*p->d0))) != nullptr;
	if (!ok) { u_violet_g_release(p); return nullptr; }
	return p;
}

u_violet_g* u_violet_g_alloc(int32_t maxBlock) {
	const int64_t a[1] = {1};
	return u_violet_g_allocArgs(maxBlock, a);
}

tzpl_SErr u_violet_g_free(u_violet_g* p) {
	tzpl_SErr u_violet_g_uninit(u_violet_g* p);
	u_violet_g_uninit(p);
	u_violet_g_release(p);
	return tzpl_errNone;
}

static inline void u_violet_g_gather(u_violet_g* p, i32 from, i32 count) {
}

static inline void u_violet_g_scatter(u_violet_g* p, i32 from, i32 count) {
	tzpl::dsp::blockToPort(p->bout0, p->nd0, p->nd0p, (f32* const*)p->outs[0].chans, from, count);
}

tzpl_SErr u_violet_g_init(u_violet_g* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	arc4seedrand(p->rgen0);
	return tzpl_errNone;
}

tzpl_SErr u_violet_g_uninit(u_violet_g* p) {
	return tzpl_errNone;
}

tzpl_SErr u_violet_g_reset(u_violet_g* p) {
	u_violet_g_uninit(p);
	u_violet_g_init(p);
	return tzpl_errNone;
}

void u_violet_g_process(u_violet_g* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	{
	f32* __restrict r_out0 = p->bout0;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* out0 = r_out0 + (bi) * p->nd0p;

		// LOOP  0 [] Audio chans
		for (usize i = 0; i < (usize)p->nd0; ++i) {
			f32 v0 = birandf(p->rgen0); // 1 FanOut
			out0[i] = (0.5f * (v0 - p->d0[i])); // 3 Sink outlet
			p->d0[i] = v0; // 2
		}

	}
	}
	u_violet_g_scatter(p, off, n);
}

tzpl_SynthFuns u_violet_g_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_violet_g_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_violet_g_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_violet_g_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_violet_g_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_violet_g_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_violet_g_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_violet_g";
	def.funs = u_violet_g_funs;
	def.num_ins = 0;
	def.num_outs = 1;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}


static tzpl_SErr u_violet_g_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
	(void)ins; (void)outs;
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
	tzpl_ArgDefList list = {1, args, u_violet_g_shapes, (tzpl_SynthData* (*)(int32_t, const int64_t*))u_violet_g_allocArgs};
	return list;
}



} // namespace tzplv_u_violet_g

namespace {
struct u_violet_Variants {
	tzpl_SynthDef defs[2];
	u_violet_Variants() {
		defs[0] = tzplv_u_violet_0::load();
		defs[1] = tzplv_u_violet_1::load();
	}
};
u_violet_Variants const& u_violet_variants() { static u_violet_Variants v; return v; }
const int64_t u_violet_variantArgs[2][1] = {
	{1},
	{2},
};
int u_violet_findVariant(const int64_t* a) {
	for (int k = 0; k < 2; ++k) {
		bool same = true;
		for (int i = 0; i < 1; ++i) same = same && a[i] == u_violet_variantArgs[k][i];
		if (same) return k;
	}
	return -1;
}
} // namespace

static tzpl_SErr u_violet_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
	return tzplv_u_violet_g::loadArgDefs().shapes(a, ins, outs);
}

static tzpl_SynthData* u_violet_allocArgs(int32_t maxBlock, const int64_t* a) {
	int k = u_violet_findVariant(a);
	if (k < 0) return tzplv_u_violet_g::loadArgDefs().alloc(maxBlock, a);
	tzpl_SynthDef const& d = u_violet_variants().defs[k];
	tzpl_SynthData* p = d.funs.alloc(maxBlock);
	if (p) p->funs = d.funs;
	return p;
}

static tzpl_SynthDef load() {
	tzpl_SynthDef def = u_violet_variants().defs[0];
	def.name = "u_violet";
	return def;
}

static tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = {
		{"chans", 1},
	};
	tzpl_ArgDefList list = {1, args, u_violet_shapes, u_violet_allocArgs};
	return list;
}

extern "C" const tzpl_StaticPlugin tzplp_u_violet = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	loadArgDefs,
};
