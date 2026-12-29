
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

// ---- variant 0: u_diffuser(1)
namespace tzplv_u_diffuser_0 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_diffuser_v0_funs;

typedef struct u_diffuser_v0 {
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
	f32 v10;
	f32 v28;
	f32 v46;
	f32 v64;

	// delays
	f32 *d0;
	f32 *d1;
	f32 *d2;
	f32 *d3;

	u64 d0_wrpos;
	u64 d0_mask;
	u64 d1_wrpos;
	u64 d1_mask;
	u64 d2_wrpos;
	u64 d2_mask;
	u64 d3_wrpos;
	u64 d3_mask;
	// parameter groups: cached source versions
	u32 pgv1[1];
	u8 pg_first;

} u_diffuser_v0;

u_diffuser_v0* u_diffuser_v0_alloc(int32_t maxBlock) {
	u_diffuser_v0* p = (u_diffuser_v0*)calloc(1, sizeof(u_diffuser_v0));
	p->funs = u_diffuser_v0_funs;
	if (maxBlock < 1) maxBlock = 1;
	return p;
}

tzpl_SErr u_diffuser_v0_free(u_diffuser_v0* p) {
	tzpl_SErr u_diffuser_v0_uninit(u_diffuser_v0* p);
	u_diffuser_v0_uninit(p);
	free(p);
	return tzpl_errNone;
}

static inline void u_diffuser_v0_gather(u_diffuser_v0* p, i32 from, i32 count) {
}

static inline void u_diffuser_v0_scatter(u_diffuser_v0* p, i32 from, i32 count) {
}

tzpl_SErr u_diffuser_v0_init(u_diffuser_v0* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z0[1] = {}; f32* in0 = z0; (void)in0;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;

	// LOOP  0 [] Init 1
	f32 v9 = (f32)(p->fs); // 1 FanOut
	p->v10 = (0.0047f * v9); // 2 Rate
	p->v28 = (0.0071f * v9); // 8 Rate
	p->v46 = (0.0103f * v9); // 13 Rate
	p->v64 = (0.0137f * v9); // 18 Rate

	p->d0_wrpos = 0;
	u64 d0_size = nextPowerOfTwo(4+u64(ceil((0.0047f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d0_mask = d0_size - 1;
	p->d0 = (f32*)calloc(d0_size, sizeof(f32));
	p->d1_wrpos = 0;
	u64 d1_size = nextPowerOfTwo(4+u64(ceil((0.0071f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d1_mask = d1_size - 1;
	p->d1 = (f32*)calloc(d1_size, sizeof(f32));
	p->d2_wrpos = 0;
	u64 d2_size = nextPowerOfTwo(4+u64(ceil((0.0103f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d2_mask = d2_size - 1;
	p->d2 = (f32*)calloc(d2_size, sizeof(f32));
	p->d3_wrpos = 0;
	u64 d3_size = nextPowerOfTwo(4+u64(ceil((0.0137f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d3_mask = d3_size - 1;
	p->d3 = (f32*)calloc(d3_size, sizeof(f32));
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_diffuser_v0_uninit(u_diffuser_v0* p) {
	free(p->d0); p->d0 = nullptr;
	free(p->d1); p->d1 = nullptr;
	free(p->d2); p->d2 = nullptr;
	free(p->d3); p->d3 = nullptr;
	return tzpl_errNone;
}

tzpl_SErr u_diffuser_v0_reset(u_diffuser_v0* p) {
	u_diffuser_v0_uninit(p);
	u_diffuser_v0_init(p);
	return tzpl_errNone;
}

void u_diffuser_v0_process(u_diffuser_v0* p, i32 off, i32 n) {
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
	{
	auto const l_v10 = p->v10;
	auto const l_v28 = p->v28;
	auto const l_v46 = p->v46;
	auto const l_v64 = p->v64;
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_out0 = (f32*)p->outs[0].chans[0];
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32* in1 = r_in1 + (bi) * 1;
		f32* out0 = r_out0 + (bi) * 1;

		// LOOP  1 [0 2] Audio 1
		f32 v14 = tzpl_delay_none_z(p->d0, p->d0_wrpos, p->d0_mask, l_v10); // 3 FanOut
		f32 v16 = ((v14 * 0.625f) + in0[0]); // 6 FanOut
		p->d0[p->d0_wrpos & p->d0_mask] = v16; // 7
		f32 v32 = tzpl_delay_none_z(p->d1, p->d1_wrpos, p->d1_mask, l_v28); // 9 FanOut
		f32 v34 = ((v32 * 0.625f) + (v14 - (0.625f * v16))); // 11 FanOut
		p->d1[p->d1_wrpos & p->d1_mask] = v34; // 12
		f32 v50 = tzpl_delay_none_z(p->d2, p->d2_wrpos, p->d2_mask, l_v46); // 14 FanOut
		f32 v52 = ((v50 * 0.625f) + (v32 - (0.625f * v34))); // 16 FanOut
		p->d2[p->d2_wrpos & p->d2_mask] = v52; // 17
		f32 v68 = tzpl_delay_none_z(p->d3, p->d3_wrpos, p->d3_mask, l_v64); // 19 FanOut
		f32 v70 = ((v68 * 0.625f) + (v50 - (0.625f * v52))); // 21 FanOut
		p->d3[p->d3_wrpos & p->d3_mask] = v70; // 22
		out0[0] = (in0[0] + (in1[0] * ((v68 - (0.625f * v70)) - in0[0]))); // 24 Sink outlet

		++p->d0_wrpos;
		++p->d1_wrpos;
		++p->d2_wrpos;
		++p->d3_wrpos;
	}
	}
	u_diffuser_v0_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_diffuser_v0_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_diffuser_v0_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_diffuser_v0_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_diffuser_v0_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_diffuser_v0_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_diffuser_v0_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_diffuser_v0_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_diffuser_v0";
	def.funs = u_diffuser_v0_funs;
	def.num_ins = 2;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"m", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 1.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_diffuser_0

// ---- variant 1: u_diffuser(2)
namespace tzplv_u_diffuser_1 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_diffuser_v1_funs;

typedef struct u_diffuser_v1 {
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
	f32 v10;
	f32 v28;
	f32 v46;
	f32 v64;

	// delays
	f32 *d0[2];
	f32 *d1[2];
	f32 *d2[2];
	f32 *d3[2];

	u64 d0_wrpos;
	u64 d0_mask;
	u64 d1_wrpos;
	u64 d1_mask;
	u64 d2_wrpos;
	u64 d2_mask;
	u64 d3_wrpos;
	u64 d3_mask;
	// parameter groups: cached source versions
	u32 pgv1[2];
	u8 pg_first;

} u_diffuser_v1;

u_diffuser_v1* u_diffuser_v1_alloc(int32_t maxBlock) {
	u_diffuser_v1* p = (u_diffuser_v1*)calloc(1, sizeof(u_diffuser_v1));
	p->funs = u_diffuser_v1_funs;
	if (maxBlock < 1) maxBlock = 1;
	return p;
}

tzpl_SErr u_diffuser_v1_free(u_diffuser_v1* p) {
	tzpl_SErr u_diffuser_v1_uninit(u_diffuser_v1* p);
	u_diffuser_v1_uninit(p);
	free(p);
	return tzpl_errNone;
}

static inline void u_diffuser_v1_gather(u_diffuser_v1* p, i32 from, i32 count) {
}

static inline void u_diffuser_v1_scatter(u_diffuser_v1* p, i32 from, i32 count) {
}

tzpl_SErr u_diffuser_v1_init(u_diffuser_v1* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;

	// LOOP  0 [] Init 1
	f32 v9 = (f32)(p->fs); // 1 FanOut
	p->v10 = (0.0047f * v9); // 2 Rate
	p->v28 = (0.0071f * v9); // 8 Rate
	p->v46 = (0.0103f * v9); // 13 Rate
	p->v64 = (0.0137f * v9); // 18 Rate

	p->d0_wrpos = 0;
	u64 d0_size = nextPowerOfTwo(4+u64(ceil((0.0047f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d0_mask = d0_size - 1;
	p->d0[0] = (f32*)calloc(d0_size, sizeof(f32));
	p->d0[1] = (f32*)calloc(d0_size, sizeof(f32));
	p->d1_wrpos = 0;
	u64 d1_size = nextPowerOfTwo(4+u64(ceil((0.0071f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d1_mask = d1_size - 1;
	p->d1[0] = (f32*)calloc(d1_size, sizeof(f32));
	p->d1[1] = (f32*)calloc(d1_size, sizeof(f32));
	p->d2_wrpos = 0;
	u64 d2_size = nextPowerOfTwo(4+u64(ceil((0.0103f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d2_mask = d2_size - 1;
	p->d2[0] = (f32*)calloc(d2_size, sizeof(f32));
	p->d2[1] = (f32*)calloc(d2_size, sizeof(f32));
	p->d3_wrpos = 0;
	u64 d3_size = nextPowerOfTwo(4+u64(ceil((0.0137f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d3_mask = d3_size - 1;
	p->d3[0] = (f32*)calloc(d3_size, sizeof(f32));
	p->d3[1] = (f32*)calloc(d3_size, sizeof(f32));
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_diffuser_v1_uninit(u_diffuser_v1* p) {
	free(p->d0[0]); p->d0[0] = nullptr;
	free(p->d0[1]); p->d0[1] = nullptr;
	free(p->d1[0]); p->d1[0] = nullptr;
	free(p->d1[1]); p->d1[1] = nullptr;
	free(p->d2[0]); p->d2[0] = nullptr;
	free(p->d2[1]); p->d2[1] = nullptr;
	free(p->d3[0]); p->d3[0] = nullptr;
	free(p->d3[1]); p->d3[1] = nullptr;
	return tzpl_errNone;
}

tzpl_SErr u_diffuser_v1_reset(u_diffuser_v1* p) {
	u_diffuser_v1_uninit(p);
	u_diffuser_v1_init(p);
	return tzpl_errNone;
}

void u_diffuser_v1_process(u_diffuser_v1* p, i32 off, i32 n) {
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
	{
	auto const l_v10 = p->v10;
	auto const l_v28 = p->v28;
	auto const l_v46 = p->v46;
	auto const l_v64 = p->v64;
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* const* __restrict r_in1 = (f32* const*)p->ins[1].chans;
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	for (i32 bi = off; bi < off + n; ++bi) {

		// LOOP  1 [0 2] Audio 2
		for (usize i = 0; i < 2; ++i) {
			f32 v14 = tzpl_delay_none_z(p->d0[i], p->d0_wrpos, p->d0_mask, l_v10); // 3 FanOut
			f32 v16 = ((v14 * 0.625f) + r_in0[i][bi]); // 6 FanOut
			p->d0[i][p->d0_wrpos & p->d0_mask] = v16; // 7
			f32 v32 = tzpl_delay_none_z(p->d1[i], p->d1_wrpos, p->d1_mask, l_v28); // 9 FanOut
			f32 v34 = ((v32 * 0.625f) + (v14 - (0.625f * v16))); // 11 FanOut
			p->d1[i][p->d1_wrpos & p->d1_mask] = v34; // 12
			f32 v50 = tzpl_delay_none_z(p->d2[i], p->d2_wrpos, p->d2_mask, l_v46); // 14 FanOut
			f32 v52 = ((v50 * 0.625f) + (v32 - (0.625f * v34))); // 16 FanOut
			p->d2[i][p->d2_wrpos & p->d2_mask] = v52; // 17
			f32 v68 = tzpl_delay_none_z(p->d3[i], p->d3_wrpos, p->d3_mask, l_v64); // 19 FanOut
			f32 v70 = ((v68 * 0.625f) + (v50 - (0.625f * v52))); // 21 FanOut
			p->d3[i][p->d3_wrpos & p->d3_mask] = v70; // 22
			r_out0[i][bi] = (r_in0[i][bi] + (r_in1[i][bi] * ((v68 - (0.625f * v70)) - r_in0[i][bi]))); // 24 Sink outlet
		}

		++p->d0_wrpos;
		++p->d1_wrpos;
		++p->d2_wrpos;
		++p->d3_wrpos;
	}
	}
	u_diffuser_v1_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_diffuser_v1_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_diffuser_v1_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_diffuser_v1_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_diffuser_v1_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_diffuser_v1_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_diffuser_v1_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_diffuser_v1_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_diffuser_v1";
	def.funs = u_diffuser_v1_funs;
	def.num_ins = 2;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"m", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 1.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_diffuser_1

// ---- the general body: any other arguments
namespace tzplv_u_diffuser_g {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_diffuser_g_funs;

typedef struct u_diffuser_g {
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
	f32* bout0;

	// instance variables
	f32 v10;
	f32 v28;
	f32 v46;
	f32 v64;

	// delays
	f32** d0;
	f32** d1;
	f32** d2;
	f32** d3;

	u64 d0_wrpos;
	u64 d0_mask;
	u64 d1_wrpos;
	u64 d1_mask;
	u64 d2_wrpos;
	u64 d2_mask;
	u64 d3_wrpos;
	u64 d3_mask;
	// parameter groups: cached source versions
	u32* pgv1;
	u8 pg_first;

	// sizes that depend on the arguments, and each rounded up to 4
	i32 nd0, nd0p; // chans

} u_diffuser_g;

static void u_diffuser_g_release(u_diffuser_g* p) {
	free(p->bin0);
	free(p->bin1);
	free(p->bout0);
	free(p->d0);
	free(p->d1);
	free(p->d2);
	free(p->d3);
	free(p->pgv1);
	free(p);
}

u_diffuser_g* u_diffuser_g_allocArgs(int32_t maxBlock, const int64_t* a) {
	u_diffuser_g* p = (u_diffuser_g*)calloc(1, sizeof(u_diffuser_g));
	if (!p) return nullptr;
	p->funs = u_diffuser_g_funs;
	p->nd0 = (i32)(a[0]); p->nd0p = (p->nd0 + 3) & ~3; // chans
	if (maxBlock < 1) maxBlock = 1;
	bool ok = true;
	ok &= (p->bin0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin1 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bout0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->d0 = (decltype(p->d0))voice_calloc((size_t)(p->nd0p), sizeof(*p->d0))) != nullptr;
	ok &= (p->d1 = (decltype(p->d1))voice_calloc((size_t)(p->nd0p), sizeof(*p->d1))) != nullptr;
	ok &= (p->d2 = (decltype(p->d2))voice_calloc((size_t)(p->nd0p), sizeof(*p->d2))) != nullptr;
	ok &= (p->d3 = (decltype(p->d3))voice_calloc((size_t)(p->nd0p), sizeof(*p->d3))) != nullptr;
	ok &= (p->pgv1 = (decltype(p->pgv1))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv1))) != nullptr;
	if (!ok) { u_diffuser_g_release(p); return nullptr; }
	return p;
}

u_diffuser_g* u_diffuser_g_alloc(int32_t maxBlock) {
	const int64_t a[1] = {1};
	return u_diffuser_g_allocArgs(maxBlock, a);
}

tzpl_SErr u_diffuser_g_free(u_diffuser_g* p) {
	tzpl_SErr u_diffuser_g_uninit(u_diffuser_g* p);
	u_diffuser_g_uninit(p);
	u_diffuser_g_release(p);
	return tzpl_errNone;
}

static inline void u_diffuser_g_gather(u_diffuser_g* p, i32 from, i32 count) {
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, from, count, p->bin0);
	tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd0, p->nd0p, from, count, p->bin1);
}

static inline void u_diffuser_g_scatter(u_diffuser_g* p, i32 from, i32 count) {
	tzpl::dsp::blockToPort(p->bout0, p->nd0, p->nd0p, (f32* const*)p->outs[0].chans, from, count);
}

tzpl_SErr u_diffuser_g_init(u_diffuser_g* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in0 = p->bin0; (void)in0;
	f32* in1 = p->bin1; (void)in1;

	// LOOP  0 [] Init 1
	f32 v9 = (f32)(p->fs); // 1 FanOut
	p->v10 = (0.0047f * v9); // 2 Rate
	p->v28 = (0.0071f * v9); // 8 Rate
	p->v46 = (0.0103f * v9); // 13 Rate
	p->v64 = (0.0137f * v9); // 18 Rate

	p->d0_wrpos = 0;
	u64 d0_size = nextPowerOfTwo(4+u64(ceil((0.0047f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d0_mask = d0_size - 1;
	for (int c = 0; c < p->nd0p; ++c) p->d0[c] = c <= p->nd0 ? (f32*)calloc(d0_size, sizeof(f32)) : p->d0[p->nd0];
	p->d1_wrpos = 0;
	u64 d1_size = nextPowerOfTwo(4+u64(ceil((0.0071f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d1_mask = d1_size - 1;
	for (int c = 0; c < p->nd0p; ++c) p->d1[c] = c <= p->nd0 ? (f32*)calloc(d1_size, sizeof(f32)) : p->d1[p->nd0];
	p->d2_wrpos = 0;
	u64 d2_size = nextPowerOfTwo(4+u64(ceil((0.0103f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d2_mask = d2_size - 1;
	for (int c = 0; c < p->nd0p; ++c) p->d2[c] = c <= p->nd0 ? (f32*)calloc(d2_size, sizeof(f32)) : p->d2[p->nd0];
	p->d3_wrpos = 0;
	u64 d3_size = nextPowerOfTwo(4+u64(ceil((0.0137f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d3_mask = d3_size - 1;
	for (int c = 0; c < p->nd0p; ++c) p->d3[c] = c <= p->nd0 ? (f32*)calloc(d3_size, sizeof(f32)) : p->d3[p->nd0];
	memset(p->pgv1, 0xff, sizeof(u32) * (size_t)p->nd0);
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_diffuser_g_uninit(u_diffuser_g* p) {
	for (int c = 0; c < p->nd0p; ++c) { if (c <= p->nd0) free(p->d0[c]); p->d0[c] = nullptr; }
	for (int c = 0; c < p->nd0p; ++c) { if (c <= p->nd0) free(p->d1[c]); p->d1[c] = nullptr; }
	for (int c = 0; c < p->nd0p; ++c) { if (c <= p->nd0) free(p->d2[c]); p->d2[c] = nullptr; }
	for (int c = 0; c < p->nd0p; ++c) { if (c <= p->nd0) free(p->d3[c]); p->d3[c] = nullptr; }
	return tzpl_errNone;
}

tzpl_SErr u_diffuser_g_reset(u_diffuser_g* p) {
	u_diffuser_g_uninit(p);
	u_diffuser_g_init(p);
	return tzpl_errNone;
}

void u_diffuser_g_process(u_diffuser_g* p, i32 off, i32 n) {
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
	tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd0, p->nd0p, off, n, p->bin1);
	{
	auto const l_v10 = p->v10;
	auto const l_v28 = p->v28;
	auto const l_v46 = p->v46;
	auto const l_v64 = p->v64;
	f32* __restrict r_in0 = p->bin0;
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_out0 = p->bout0;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * p->nd0p;
		f32* in1 = r_in1 + (bi) * p->nd0p;
		f32* out0 = r_out0 + (bi) * p->nd0p;

		// LOOP  1 [0 2] Audio chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			f32x4 v14 = f32x4{tzpl_delay_none_z(p->d0[i], p->d0_wrpos, p->d0_mask, l_v10), tzpl_delay_none_z(p->d0[i + 1], p->d0_wrpos, p->d0_mask, l_v10), tzpl_delay_none_z(p->d0[i + 2], p->d0_wrpos, p->d0_mask, l_v10), tzpl_delay_none_z(p->d0[i + 3], p->d0_wrpos, p->d0_mask, l_v10)}; // 3 FanOut
			f32x4 v16 = ((v14 * (f32x4)(0.625f)) + *(f32x4*)(&in0[i])); // 6 FanOut
			f32x4 _dw0 = v16; // 7 DelayWrite
			p->d0[i + 0][p->d0_wrpos & p->d0_mask] = _dw0[0];
			p->d0[i + 1][p->d0_wrpos & p->d0_mask] = _dw0[1];
			p->d0[i + 2][p->d0_wrpos & p->d0_mask] = _dw0[2];
			p->d0[i + 3][p->d0_wrpos & p->d0_mask] = _dw0[3];
			f32x4 v32 = f32x4{tzpl_delay_none_z(p->d1[i], p->d1_wrpos, p->d1_mask, l_v28), tzpl_delay_none_z(p->d1[i + 1], p->d1_wrpos, p->d1_mask, l_v28), tzpl_delay_none_z(p->d1[i + 2], p->d1_wrpos, p->d1_mask, l_v28), tzpl_delay_none_z(p->d1[i + 3], p->d1_wrpos, p->d1_mask, l_v28)}; // 9 FanOut
			f32x4 v34 = ((v32 * (f32x4)(0.625f)) + (v14 - ((f32x4)(0.625f) * v16))); // 11 FanOut
			f32x4 _dw1 = v34; // 12 DelayWrite
			p->d1[i + 0][p->d1_wrpos & p->d1_mask] = _dw1[0];
			p->d1[i + 1][p->d1_wrpos & p->d1_mask] = _dw1[1];
			p->d1[i + 2][p->d1_wrpos & p->d1_mask] = _dw1[2];
			p->d1[i + 3][p->d1_wrpos & p->d1_mask] = _dw1[3];
			f32x4 v50 = f32x4{tzpl_delay_none_z(p->d2[i], p->d2_wrpos, p->d2_mask, l_v46), tzpl_delay_none_z(p->d2[i + 1], p->d2_wrpos, p->d2_mask, l_v46), tzpl_delay_none_z(p->d2[i + 2], p->d2_wrpos, p->d2_mask, l_v46), tzpl_delay_none_z(p->d2[i + 3], p->d2_wrpos, p->d2_mask, l_v46)}; // 14 FanOut
			f32x4 v52 = ((v50 * (f32x4)(0.625f)) + (v32 - ((f32x4)(0.625f) * v34))); // 16 FanOut
			f32x4 _dw2 = v52; // 17 DelayWrite
			p->d2[i + 0][p->d2_wrpos & p->d2_mask] = _dw2[0];
			p->d2[i + 1][p->d2_wrpos & p->d2_mask] = _dw2[1];
			p->d2[i + 2][p->d2_wrpos & p->d2_mask] = _dw2[2];
			p->d2[i + 3][p->d2_wrpos & p->d2_mask] = _dw2[3];
			f32x4 v68 = f32x4{tzpl_delay_none_z(p->d3[i], p->d3_wrpos, p->d3_mask, l_v64), tzpl_delay_none_z(p->d3[i + 1], p->d3_wrpos, p->d3_mask, l_v64), tzpl_delay_none_z(p->d3[i + 2], p->d3_wrpos, p->d3_mask, l_v64), tzpl_delay_none_z(p->d3[i + 3], p->d3_wrpos, p->d3_mask, l_v64)}; // 19 FanOut
			f32x4 v70 = ((v68 * (f32x4)(0.625f)) + (v50 - ((f32x4)(0.625f) * v52))); // 21 FanOut
			f32x4 _dw3 = v70; // 22 DelayWrite
			p->d3[i + 0][p->d3_wrpos & p->d3_mask] = _dw3[0];
			p->d3[i + 1][p->d3_wrpos & p->d3_mask] = _dw3[1];
			p->d3[i + 2][p->d3_wrpos & p->d3_mask] = _dw3[2];
			p->d3[i + 3][p->d3_wrpos & p->d3_mask] = _dw3[3];
			*(f32x4*)&out0[i] = (*(f32x4*)(&in0[i]) + (*(f32x4*)(&in1[i]) * ((v68 - ((f32x4)(0.625f) * v70)) - *(f32x4*)(&in0[i])))); // 24 Sink outlet
		}

		++p->d0_wrpos;
		++p->d1_wrpos;
		++p->d2_wrpos;
		++p->d3_wrpos;
	}
	}
	u_diffuser_g_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_diffuser_g_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_diffuser_g_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_diffuser_g_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_diffuser_g_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_diffuser_g_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_diffuser_g_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_diffuser_g_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_diffuser_g";
	def.funs = u_diffuser_g_funs;
	def.num_ins = 2;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"m", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 1.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}


static tzpl_SErr u_diffuser_g_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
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
	outs[0].dims[0] = (uint32_t)(1);
	outs[0].dims[1] = (uint32_t)(1);
	outs[0].dims[2] = (uint32_t)(1);
	outs[0].dims[3] = (uint32_t)(a[0]);
	outs[0].rank = 1;
	return tzpl_errNone;
}

tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = { {"chans", 1} };
	tzpl_ArgDefList list = {1, args, u_diffuser_g_shapes, (tzpl_SynthData* (*)(int32_t, const int64_t*))u_diffuser_g_allocArgs};
	return list;
}



} // namespace tzplv_u_diffuser_g

namespace {
struct u_diffuser_Variants {
	tzpl_SynthDef defs[2];
	u_diffuser_Variants() {
		defs[0] = tzplv_u_diffuser_0::load();
		defs[1] = tzplv_u_diffuser_1::load();
	}
};
u_diffuser_Variants const& u_diffuser_variants() { static u_diffuser_Variants v; return v; }
const int64_t u_diffuser_variantArgs[2][1] = {
	{1},
	{2},
};
int u_diffuser_findVariant(const int64_t* a) {
	for (int k = 0; k < 2; ++k) {
		bool same = true;
		for (int i = 0; i < 1; ++i) same = same && a[i] == u_diffuser_variantArgs[k][i];
		if (same) return k;
	}
	return -1;
}
} // namespace

static tzpl_SErr u_diffuser_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
	return tzplv_u_diffuser_g::loadArgDefs().shapes(a, ins, outs);
}

static tzpl_SynthData* u_diffuser_allocArgs(int32_t maxBlock, const int64_t* a) {
	int k = u_diffuser_findVariant(a);
	if (k < 0) return tzplv_u_diffuser_g::loadArgDefs().alloc(maxBlock, a);
	tzpl_SynthDef const& d = u_diffuser_variants().defs[k];
	tzpl_SynthData* p = d.funs.alloc(maxBlock);
	if (p) p->funs = d.funs;
	return p;
}

static tzpl_SynthDef load() {
	tzpl_SynthDef def = u_diffuser_variants().defs[0];
	def.name = "u_diffuser";
	return def;
}

static tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = {
		{"chans", 1},
	};
	tzpl_ArgDefList list = {1, args, u_diffuser_shapes, u_diffuser_allocArgs};
	return list;
}

extern "C" const tzpl_StaticPlugin tzplp_u_diffuser = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	loadArgDefs,
};
