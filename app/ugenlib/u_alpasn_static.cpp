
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

// ---- variant 0: u_alpasn(1)
namespace tzplv_u_alpasn_0 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_alpasn_v0_funs;

typedef struct u_alpasn_v0 {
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
	f32 v15;

	// block buffers (maxBlock rows)
	f32* bk13;

	// delays
	f32 *d0;

	u64 d0_wrpos;
	u64 d0_mask;
	// parameter groups: cached source versions
	u32 pgv2[1];
	u8 pg_first;

} u_alpasn_v0;

u_alpasn_v0* u_alpasn_v0_alloc(int32_t maxBlock) {
	u_alpasn_v0* p = (u_alpasn_v0*)calloc(1, sizeof(u_alpasn_v0));
	p->funs = u_alpasn_v0_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bk13 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	return p;
}

tzpl_SErr u_alpasn_v0_free(u_alpasn_v0* p) {
	tzpl_SErr u_alpasn_v0_uninit(u_alpasn_v0* p);
	u_alpasn_v0_uninit(p);
	free(p->bk13);
	free(p);
	return tzpl_errNone;
}

static inline void u_alpasn_v0_gather(u_alpasn_v0* p, i32 from, i32 count) {
}

static inline void u_alpasn_v0_scatter(u_alpasn_v0* p, i32 from, i32 count) {
}

tzpl_SErr u_alpasn_v0_init(u_alpasn_v0* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z0[1] = {}; f32* in0 = z0; (void)in0;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;
	static f32 z2[1] = {}; f32* in2 = z2; (void)in2;

	// LOOP  0 [] Init 1
	p->v15 = (f32(((f32 const*)p->ins[1].chans[0])[0]) * (f32)(p->fs)); // 2 Rate

	p->d0_wrpos = 0;
	u64 d0_size = nextPowerOfTwo(4+u64(ceil((f32(((f32 const*)p->ins[1].chans[0])[0]) * (f32)(p->fs))))+u64(p->maxBlock));
	p->d0_mask = d0_size - 1;
	p->d0 = (f32*)calloc(d0_size, sizeof(f32));
	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_alpasn_v0_uninit(u_alpasn_v0* p) {
	free(p->d0); p->d0 = nullptr;
	return tzpl_errNone;
}

tzpl_SErr u_alpasn_v0_reset(u_alpasn_v0* p) {
	u_alpasn_v0_uninit(p);
	u_alpasn_v0_init(p);
	return tzpl_errNone;
}

void u_alpasn_v0_process(u_alpasn_v0* p, i32 off, i32 n) {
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
	u8 pg0 = std::max<u8>({p->pg_first, pgd2});
	i32 pgS0 = pg0 == 2;
	if (pg0 == 2) {
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_bv13 = p->bk13;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f32* in2 = r_in2 + (bi) * 1;
		f32& bv13 = r_bv13[(bi) * pgS0];

		// LOOP  2 [0] Block 1
		bv13 = std::pow(0.001f, (in1[0] / in2[0])); // 6 Rate

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_bv13 = p->bk13;
		f32* in1 = r_in1 + (bi) * 1;
		f32* in2 = r_in2 + (bi) * 1;
		f32& bv13 = r_bv13[(bi) * pgS0];

		// LOOP  2 [0] Block 1
		bv13 = std::pow(0.001f, (in1[0] / in2[0])); // 6 Rate

	}
	{
	auto const l_v15 = p->v15;
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_out0 = (f32*)p->outs[0].chans[0];
	f32* __restrict r_bv13 = p->bk13;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32* out0 = r_out0 + (bi) * 1;
		f32& bv13 = r_bv13[(bi) * pgS0];

		// LOOP  1 [0 2] Audio 1
		f32 v19 = tzpl_delay_none_z(p->d0, p->d0_wrpos, p->d0_mask, l_v15); // 3 FanOut
		f32 v21 = ((v19 * bv13) + in0[0]); // 8 FanOut
		p->d0[p->d0_wrpos & p->d0_mask] = v21; // 9
		out0[0] = (v19 - (bv13 * v21)); // 10 Sink outlet

		++p->d0_wrpos;
	}
	}
	u_alpasn_v0_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_alpasn_v0_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_alpasn_v0_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_alpasn_v0_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_alpasn_v0_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_alpasn_v0_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_alpasn_v0_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_alpasn_v0_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_alpasn_v0";
	def.funs = u_alpasn_v0_funs;
	def.num_ins = 3;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"in", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"delayTime", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_initRate}, 1, {0.0, 10.0, 0.2, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"decayTime", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {-30.0, 30.0, 1.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_alpasn_0

// ---- variant 1: u_alpasn(2)
namespace tzplv_u_alpasn_1 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_alpasn_v1_funs;

typedef struct u_alpasn_v1 {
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
	f32 v15[2];

	// block buffers (maxBlock rows)
	f32* bk13;

	// delays
	f32 *d0[2];

	u64 d0_wrpos;
	u64 d0_mask;
	// parameter groups: cached source versions
	u32 pgv2[2];
	u8 pg_first;

} u_alpasn_v1;

u_alpasn_v1* u_alpasn_v1_alloc(int32_t maxBlock) {
	u_alpasn_v1* p = (u_alpasn_v1*)calloc(1, sizeof(u_alpasn_v1));
	p->funs = u_alpasn_v1_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bin1 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bin2 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk13 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	return p;
}

tzpl_SErr u_alpasn_v1_free(u_alpasn_v1* p) {
	tzpl_SErr u_alpasn_v1_uninit(u_alpasn_v1* p);
	u_alpasn_v1_uninit(p);
	free(p->bin1);
	free(p->bin2);
	free(p->bk13);
	free(p);
	return tzpl_errNone;
}

static inline void u_alpasn_v1_gather(u_alpasn_v1* p, i32 from, i32 count) {
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[1].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin1[i * 4 + c] = src[i];
	}
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[2].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin2[i * 4 + c] = src[i];
	}
}

static inline void u_alpasn_v1_scatter(u_alpasn_v1* p, i32 from, i32 count) {
}

tzpl_SErr u_alpasn_v1_init(u_alpasn_v1* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in1 = p->bin1; (void)in1;
	f32* in2 = p->bin2; (void)in2;

	// LOOP  0 [] Init 2
	for (usize i = 0; i < 2; ++i) {
	}


	// LOOP  1 [] Init 1
	f32 v14 = (f32)(p->fs); // 2 Broadcast


	// LOOP  2 [0 1] Init 2
	for (usize i = 0; i < 2; ++i) {
		p->v15[i] = (f32(((f32 const*)p->ins[1].chans[i])[0]) * v14); // 3 Rate
	}

	p->d0_wrpos = 0;
	f64 d0_max = 0;
	d0_max = std::max(d0_max, f64((f32(((f32 const*)p->ins[1].chans[0])[0]) * (f32)(p->fs))));
	d0_max = std::max(d0_max, f64((f32(((f32 const*)p->ins[1].chans[1])[0]) * (f32)(p->fs))));
	u64 d0_size = nextPowerOfTwo(4+u64(ceil(d0_max))+u64(p->maxBlock));
	p->d0_mask = d0_size - 1;
	p->d0[0] = (f32*)calloc(d0_size, sizeof(f32));
	p->d0[1] = (f32*)calloc(d0_size, sizeof(f32));
	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_alpasn_v1_uninit(u_alpasn_v1* p) {
	free(p->d0[0]); p->d0[0] = nullptr;
	free(p->d0[1]); p->d0[1] = nullptr;
	return tzpl_errNone;
}

tzpl_SErr u_alpasn_v1_reset(u_alpasn_v1* p) {
	u_alpasn_v1_uninit(p);
	u_alpasn_v1_init(p);
	return tzpl_errNone;
}

void u_alpasn_v1_process(u_alpasn_v1* p, i32 off, i32 n) {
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
	u8 pg0 = std::max<u8>({p->pg_first, pgd2});
	i32 pgS0 = pg0 == 2;
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[1].chans[c];
		for (i32 i = off; i < off + n; ++i) p->bin1[i * 4 + c] = src[i];
	}
	if (p->pg_first || pgd2) for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[2].chans[c];
		for (i32 i = off; i < off + n; ++i) p->bin2[i * 4 + c] = src[i];
	}
	if (pg0 == 2) {
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_bv13 = p->bk13;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 4;
		f32* in2 = r_in2 + (bi) * 4;
		f32* bv13 = r_bv13 + (bi) * pgS0 * 4;

		// LOOP  4 [0] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv13[i] = std::pow(0.001f, (in1[i] / in2[i])); // 7 Rate
		}

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_bv13 = p->bk13;
		f32* in1 = r_in1 + (bi) * 4;
		f32* in2 = r_in2 + (bi) * 4;
		f32* bv13 = r_bv13 + (bi) * pgS0 * 4;

		// LOOP  4 [0] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv13[i] = std::pow(0.001f, (in1[i] / in2[i])); // 7 Rate
		}

	}
	{
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f32* __restrict r_bv13 = p->bk13;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* bv13 = r_bv13 + (bi) * pgS0 * 4;

		// LOOP  3 [2 4] Audio 2
		for (usize i = 0; i < 2; ++i) {
			f32 v19 = tzpl_delay_none_z(p->d0[i], p->d0_wrpos, p->d0_mask, p->v15[i]); // 4 FanOut
			f32 v21 = ((v19 * bv13[i]) + r_in0[i][bi]); // 9 FanOut
			p->d0[i][p->d0_wrpos & p->d0_mask] = v21; // 10
			r_out0[i][bi] = (v19 - (bv13[i] * v21)); // 11 Sink outlet
		}

		++p->d0_wrpos;
	}
	}
	u_alpasn_v1_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_alpasn_v1_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_alpasn_v1_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_alpasn_v1_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_alpasn_v1_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_alpasn_v1_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_alpasn_v1_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_alpasn_v1_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_alpasn_v1";
	def.funs = u_alpasn_v1_funs;
	def.num_ins = 3;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"in", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"delayTime", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_initRate}, 1, {0.0, 10.0, 0.2, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"decayTime", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {-30.0, 30.0, 1.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_alpasn_1

// ---- the general body: any other arguments
namespace tzplv_u_alpasn_g {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_alpasn_g_funs;

typedef struct u_alpasn_g {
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
	f32* v15;

	// block buffers (maxBlock rows)
	f32* bk13;

	// delays
	f32** d0;

	u64 d0_wrpos;
	u64 d0_mask;
	// parameter groups: cached source versions
	u32* pgv2;
	u8 pg_first;

	// sizes that depend on the arguments, and each rounded up to 4
	i32 nd0, nd0p; // chans

} u_alpasn_g;

static void u_alpasn_g_release(u_alpasn_g* p) {
	free(p->bin0);
	free(p->bin1);
	free(p->bin2);
	free(p->bout0);
	free(p->bk13);
	free(p->v15);
	free(p->d0);
	free(p->pgv2);
	free(p);
}

u_alpasn_g* u_alpasn_g_allocArgs(int32_t maxBlock, const int64_t* a) {
	u_alpasn_g* p = (u_alpasn_g*)calloc(1, sizeof(u_alpasn_g));
	if (!p) return nullptr;
	p->funs = u_alpasn_g_funs;
	p->nd0 = (i32)(a[0]); p->nd0p = (p->nd0 + 3) & ~3; // chans
	if (maxBlock < 1) maxBlock = 1;
	bool ok = true;
	ok &= (p->bin0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin1 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin2 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bout0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk13 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->v15 = (decltype(p->v15))voice_calloc((size_t)(p->nd0p), sizeof(*p->v15))) != nullptr;
	ok &= (p->d0 = (decltype(p->d0))voice_calloc((size_t)(p->nd0p), sizeof(*p->d0))) != nullptr;
	ok &= (p->pgv2 = (decltype(p->pgv2))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv2))) != nullptr;
	if (!ok) { u_alpasn_g_release(p); return nullptr; }
	return p;
}

u_alpasn_g* u_alpasn_g_alloc(int32_t maxBlock) {
	const int64_t a[1] = {1};
	return u_alpasn_g_allocArgs(maxBlock, a);
}

tzpl_SErr u_alpasn_g_free(u_alpasn_g* p) {
	tzpl_SErr u_alpasn_g_uninit(u_alpasn_g* p);
	u_alpasn_g_uninit(p);
	u_alpasn_g_release(p);
	return tzpl_errNone;
}

static inline void u_alpasn_g_gather(u_alpasn_g* p, i32 from, i32 count) {
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, from, count, p->bin0);
	tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd0, p->nd0p, from, count, p->bin1);
	tzpl::dsp::portToBlock((f32* const*)p->ins[2].chans, p->nd0, p->nd0p, from, count, p->bin2);
}

static inline void u_alpasn_g_scatter(u_alpasn_g* p, i32 from, i32 count) {
	tzpl::dsp::blockToPort(p->bout0, p->nd0, p->nd0p, (f32* const*)p->outs[0].chans, from, count);
}

tzpl_SErr u_alpasn_g_init(u_alpasn_g* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in0 = p->bin0; (void)in0;
	f32* in1 = p->bin1; (void)in1;
	f32* in2 = p->bin2; (void)in2;

	// LOOP  1 [] Init 1
	f32 v14 = (f32)(p->fs); // 2 Broadcast


	// LOOP  2 [0 1] Init chans
	// SIMD 4x (padded)
	for (usize i = 0; i < (usize)p->nd0p; i += 4) {
		*(f32x4*)(&p->v15[i]) = (f32(((f32 const*)p->ins[1].chans[i])[0]) * (f32x4)(v14)); // 3 Rate
	}

	p->d0_wrpos = 0;
	f64 d0_max = 0;
	for (usize c = 0; c < (usize)p->nd0; ++c) d0_max = std::max(d0_max, f64((f32(((f32 const*)p->ins[1].chans[c])[0]) * (f32)(p->fs))));
	u64 d0_size = nextPowerOfTwo(4+u64(ceil(d0_max))+u64(p->maxBlock));
	p->d0_mask = d0_size - 1;
	for (int c = 0; c < p->nd0p; ++c) p->d0[c] = c <= p->nd0 ? (f32*)calloc(d0_size, sizeof(f32)) : p->d0[p->nd0];
	memset(p->pgv2, 0xff, sizeof(u32) * (size_t)p->nd0);
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_alpasn_g_uninit(u_alpasn_g* p) {
	for (int c = 0; c < p->nd0p; ++c) { if (c <= p->nd0) free(p->d0[c]); p->d0[c] = nullptr; }
	return tzpl_errNone;
}

tzpl_SErr u_alpasn_g_reset(u_alpasn_g* p) {
	u_alpasn_g_uninit(p);
	u_alpasn_g_init(p);
	return tzpl_errNone;
}

void u_alpasn_g_process(u_alpasn_g* p, i32 off, i32 n) {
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
	u8 pg0 = std::max<u8>({p->pg_first, pgd2});
	i32 pgS0 = pg0 == 2;
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, off, n, p->bin0);
	tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd0, p->nd0p, off, n, p->bin1);
	if (p->pg_first || pgd2) tzpl::dsp::portToBlock((f32* const*)p->ins[2].chans, p->nd0, p->nd0p, off, n, p->bin2);
	if (pg0 == 2) {
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_bv13 = p->bk13;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * p->nd0p;
		f32* in2 = r_in2 + (bi) * p->nd0p;
		f32* bv13 = r_bv13 + (bi) * pgS0 * p->nd0p;

		// LOOP  4 [0] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv13[i]) = pow((f32x4)(0.001f), (*(f32x4*)(&in1[i]) / *(f32x4*)(&in2[i]))); // 7 Rate
		}

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_bv13 = p->bk13;
		f32* in1 = r_in1 + (bi) * p->nd0p;
		f32* in2 = r_in2 + (bi) * p->nd0p;
		f32* bv13 = r_bv13 + (bi) * pgS0 * p->nd0p;

		// LOOP  4 [0] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv13[i]) = pow((f32x4)(0.001f), (*(f32x4*)(&in1[i]) / *(f32x4*)(&in2[i]))); // 7 Rate
		}

	}
	{
	f32* __restrict r_in0 = p->bin0;
	f32* __restrict r_out0 = p->bout0;
	f32* __restrict r_bv13 = p->bk13;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * p->nd0p;
		f32* out0 = r_out0 + (bi) * p->nd0p;
		f32* bv13 = r_bv13 + (bi) * pgS0 * p->nd0p;

		// LOOP  3 [2 4] Audio chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			f32x4 v19 = f32x4{tzpl_delay_none_z(p->d0[i], p->d0_wrpos, p->d0_mask, (*(f32x4*)(&p->v15[i]))[0]), tzpl_delay_none_z(p->d0[i + 1], p->d0_wrpos, p->d0_mask, (*(f32x4*)(&p->v15[i]))[1]), tzpl_delay_none_z(p->d0[i + 2], p->d0_wrpos, p->d0_mask, (*(f32x4*)(&p->v15[i]))[2]), tzpl_delay_none_z(p->d0[i + 3], p->d0_wrpos, p->d0_mask, (*(f32x4*)(&p->v15[i]))[3])}; // 4 FanOut
			f32x4 v21 = ((v19 * *(f32x4*)(&bv13[i])) + *(f32x4*)(&in0[i])); // 9 FanOut
			f32x4 _dw0 = v21; // 10 DelayWrite
			p->d0[i + 0][p->d0_wrpos & p->d0_mask] = _dw0[0];
			p->d0[i + 1][p->d0_wrpos & p->d0_mask] = _dw0[1];
			p->d0[i + 2][p->d0_wrpos & p->d0_mask] = _dw0[2];
			p->d0[i + 3][p->d0_wrpos & p->d0_mask] = _dw0[3];
			*(f32x4*)&out0[i] = (v19 - (*(f32x4*)(&bv13[i]) * v21)); // 11 Sink outlet
		}

		++p->d0_wrpos;
	}
	}
	u_alpasn_g_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_alpasn_g_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_alpasn_g_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_alpasn_g_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_alpasn_g_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_alpasn_g_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_alpasn_g_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_alpasn_g_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_alpasn_g";
	def.funs = u_alpasn_g_funs;
	def.num_ins = 3;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"in", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"delayTime", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_initRate}, 1, {0.0, 10.0, 0.2, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"decayTime", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {-30.0, 30.0, 1.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}


static tzpl_SErr u_alpasn_g_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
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
	tzpl_ArgDefList list = {1, args, u_alpasn_g_shapes, (tzpl_SynthData* (*)(int32_t, const int64_t*))u_alpasn_g_allocArgs};
	return list;
}



} // namespace tzplv_u_alpasn_g

namespace {
struct u_alpasn_Variants {
	tzpl_SynthDef defs[2];
	u_alpasn_Variants() {
		defs[0] = tzplv_u_alpasn_0::load();
		defs[1] = tzplv_u_alpasn_1::load();
	}
};
u_alpasn_Variants const& u_alpasn_variants() { static u_alpasn_Variants v; return v; }
const int64_t u_alpasn_variantArgs[2][1] = {
	{1},
	{2},
};
int u_alpasn_findVariant(const int64_t* a) {
	for (int k = 0; k < 2; ++k) {
		bool same = true;
		for (int i = 0; i < 1; ++i) same = same && a[i] == u_alpasn_variantArgs[k][i];
		if (same) return k;
	}
	return -1;
}
} // namespace

static tzpl_SErr u_alpasn_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
	return tzplv_u_alpasn_g::loadArgDefs().shapes(a, ins, outs);
}

static tzpl_SynthData* u_alpasn_allocArgs(int32_t maxBlock, const int64_t* a) {
	int k = u_alpasn_findVariant(a);
	if (k < 0) return tzplv_u_alpasn_g::loadArgDefs().alloc(maxBlock, a);
	tzpl_SynthDef const& d = u_alpasn_variants().defs[k];
	tzpl_SynthData* p = d.funs.alloc(maxBlock);
	if (p) p->funs = d.funs;
	return p;
}

static tzpl_SynthDef load() {
	tzpl_SynthDef def = u_alpasn_variants().defs[0];
	def.name = "u_alpasn";
	return def;
}

static tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = {
		{"chans", 1},
	};
	tzpl_ArgDefList list = {1, args, u_alpasn_shapes, u_alpasn_allocArgs};
	return list;
}

extern "C" const tzpl_StaticPlugin tzplp_u_alpasn = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	loadArgDefs,
};
