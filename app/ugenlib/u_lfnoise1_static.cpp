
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

// ---- variant 0: u_lfnoise1(1)
namespace tzplv_u_lfnoise1_0 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_lfnoise1_v0_funs;

typedef struct u_lfnoise1_v0 {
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
	RandState1 rgen1;
	f64 v4;

	// block buffers (maxBlock rows)
	f64* rc0_x;
	f64* rc0_a;
	f64* rc0_b;
	f64* rc0_w;
	i32* bk17;

	// delays
	f64 d0;
	f32 d1;
	f32 d2;
	f32 d3;

	u64 d0_mask;
	u64 d1_mask;
	u64 d2_mask;
	u64 d3_mask;
} u_lfnoise1_v0;

u_lfnoise1_v0* u_lfnoise1_v0_alloc(int32_t maxBlock) {
	u_lfnoise1_v0* p = (u_lfnoise1_v0*)calloc(1, sizeof(u_lfnoise1_v0));
	p->funs = u_lfnoise1_v0_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bk17 = (i32*)calloc((size_t)maxBlock * 1, sizeof(i32));
	p->rc0_x = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc0_a = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc0_b = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc0_w = (f64*)calloc((size_t)maxBlock * 1 + 1, sizeof(f64));
	return p;
}

tzpl_SErr u_lfnoise1_v0_free(u_lfnoise1_v0* p) {
	tzpl_SErr u_lfnoise1_v0_uninit(u_lfnoise1_v0* p);
	u_lfnoise1_v0_uninit(p);
	free(p->bk17);
	free(p->rc0_x);
	free(p->rc0_a);
	free(p->rc0_b);
	free(p->rc0_w);
	free(p);
	return tzpl_errNone;
}

static inline void u_lfnoise1_v0_gather(u_lfnoise1_v0* p, i32 from, i32 count) {
}

static inline void u_lfnoise1_v0_scatter(u_lfnoise1_v0* p, i32 from, i32 count) {
}

tzpl_SErr u_lfnoise1_v0_init(u_lfnoise1_v0* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z0[1] = {}; f32* in0 = z0; (void)in0;
	arc4seedrand(p->rgen0);
	arc4seedrand(p->rgen1);

	// LOOP  2 [] Init 1
	p->v4 = f64((f32)(p->sd)); // 3 Rate

	p->d2 = birandf(p->rgen0);
	p->d3 = birandf(p->rgen0);
	return tzpl_errNone;
}

tzpl_SErr u_lfnoise1_v0_uninit(u_lfnoise1_v0* p) {
	return tzpl_errNone;
}

tzpl_SErr u_lfnoise1_v0_reset(u_lfnoise1_v0* p) {
	u_lfnoise1_v0_uninit(p);
	u_lfnoise1_v0_init(p);
	return tzpl_errNone;
}

void u_lfnoise1_v0_process(u_lfnoise1_v0* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	{
	f64 l_d0 = p->d0;
	f32 l_d1 = p->d1;
	f32 l_d2 = p->d2;
	f32 l_d3 = p->d3;
	auto const l_v4 = p->v4;
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_out0 = (f32*)p->outs[0].chans[0];
	i32* __restrict r_bv17 = p->bk17;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32* out0 = r_out0 + (bi) * 1;
		i32& bv17 = r_bv17[(bi) * 1];

		// LOOP  0 [] Audio 1
		f64 v1 = l_d0; // 1 FanOut


		// LOOP  1 [0] Audio 1
		f32 v11 = f32(v1); // 6 FanOut
		f32 v13 = l_d1; // 7 FanOut
		l_d1 = v11; // 8
		f32 v38 = l_d2; // 9 FanOut
		bv17 = (std::abs((v11 - v13)) > 0.5f); // 13 Graph
		out0[0] = (v38 + ((l_d3 - v38) * v13)); // 21 Sink outlet


		// LOOP  3 [0 1 2] Audio 1
		f64 v6 = (v1 + (f64(in0[0]) * l_v4)); // 4 FanOut
		l_d0 = (v6 - std::floor(v6)); // 5


		// LOOP  6 [1] Audio 1
		i32 v22 = bv17; // 17 SeparateLoop


		// LOOP  8 [5 6 7] Audio 1
	f32 v35;

		if ((v22 > 0)) { // 35 ControlFlow  is_consumed_in_loop false

			// LOOP  5 [1] Audio 1
			f32 v25 = l_d3; // 11 FanOut
			l_d2 = (bv17 ? v25 : l_d2); // 14
			f32 v30 = (bv17 ? birandf(p->rgen1) : v25); // 15 Temp
			l_d3 = v30; // 16
			v35 = v30;

		} else {

			// LOOP  7 [] Audio 1
			v35 = 0.0f;

		}

	}
	p->d0 = l_d0;
	p->d1 = l_d1;
	p->d2 = l_d2;
	p->d3 = l_d3;
	}
	u_lfnoise1_v0_scatter(p, off, n);
}

tzpl_SynthFuns u_lfnoise1_v0_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_lfnoise1_v0_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_lfnoise1_v0_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_lfnoise1_v0_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_lfnoise1_v0_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_lfnoise1_v0_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_lfnoise1_v0_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_lfnoise1_v0";
	def.funs = u_lfnoise1_v0_funs;
	def.num_ins = 1;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"freq", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_lfnoise1_0

// ---- variant 1: u_lfnoise1(2)
namespace tzplv_u_lfnoise1_1 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_lfnoise1_v1_funs;

typedef struct u_lfnoise1_v1 {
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
	RandState1 rgen1;
	f64 v4;

	// block buffers (maxBlock rows)
	i32* bk17;

	// delays
	f64 d0[2];
	f32 d1[2];
	f32 d2[2];
	f32 d3[2];

	u64 d0_mask;
	u64 d1_mask;
	u64 d2_mask;
	u64 d3_mask;
} u_lfnoise1_v1;

u_lfnoise1_v1* u_lfnoise1_v1_alloc(int32_t maxBlock) {
	u_lfnoise1_v1* p = (u_lfnoise1_v1*)calloc(1, sizeof(u_lfnoise1_v1));
	p->funs = u_lfnoise1_v1_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bk17 = (i32*)calloc((size_t)maxBlock * 4, sizeof(i32));
	return p;
}

tzpl_SErr u_lfnoise1_v1_free(u_lfnoise1_v1* p) {
	tzpl_SErr u_lfnoise1_v1_uninit(u_lfnoise1_v1* p);
	u_lfnoise1_v1_uninit(p);
	free(p->bk17);
	free(p);
	return tzpl_errNone;
}

static inline void u_lfnoise1_v1_gather(u_lfnoise1_v1* p, i32 from, i32 count) {
}

static inline void u_lfnoise1_v1_scatter(u_lfnoise1_v1* p, i32 from, i32 count) {
}

tzpl_SErr u_lfnoise1_v1_init(u_lfnoise1_v1* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	arc4seedrand(p->rgen0);
	arc4seedrand(p->rgen1);

	// LOOP  1 [] Init 1
	p->v4 = f64((f32)(p->sd)); // 3 Rate

	p->d2[0] = birandf(p->rgen0);
	p->d2[1] = birandf(p->rgen0);
	p->d3[0] = birandf(p->rgen0);
	p->d3[1] = birandf(p->rgen0);
	return tzpl_errNone;
}

tzpl_SErr u_lfnoise1_v1_uninit(u_lfnoise1_v1* p) {
	return tzpl_errNone;
}

tzpl_SErr u_lfnoise1_v1_reset(u_lfnoise1_v1* p) {
	u_lfnoise1_v1_uninit(p);
	u_lfnoise1_v1_init(p);
	return tzpl_errNone;
}

void u_lfnoise1_v1_process(u_lfnoise1_v1* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	{
	alignas(32) f64 l_d0[2]; std::memcpy(l_d0, p->d0, sizeof l_d0);
	alignas(32) f32 l_d1[2]; std::memcpy(l_d1, p->d1, sizeof l_d1);
	alignas(32) f32 l_d2[2]; std::memcpy(l_d2, p->d2, sizeof l_d2);
	alignas(32) f32 l_d3[2]; std::memcpy(l_d3, p->d3, sizeof l_d3);
	auto const l_v4 = p->v4;
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	i32* __restrict r_bv17 = p->bk17;
	for (i32 bi = off; bi < off + n; ++bi) {
		i32* bv17 = r_bv17 + (bi) * 1 * 4;

		// LOOP  0 [1] Audio 2
		for (usize i = 0; i < 2; ++i) {
			f64 v1 = l_d0[i]; // 1 FanOut
			f64 v6 = (v1 + (f64(r_in0[i][bi]) * l_v4)); // 4 FanOut
			l_d0[i] = (v6 - std::floor(v6)); // 5
			f32 v11 = f32(v1); // 6 FanOut
			f32 v13 = l_d1[i]; // 7 FanOut
			l_d1[i] = v11; // 8
			f32 v38 = l_d2[i]; // 9 FanOut
			bv17[i] = (std::abs((v11 - v13)) > 0.5f); // 13 Graph
			r_out0[i][bi] = (v38 + ((l_d3[i] - v38) * v13)); // 22 Sink outlet
		}


		// LOOP  4 [0] Audio 1
		i32 v22 = reduce_rows<2, 1>(0, bv17, [](i32 z, i32 x){ return (z + x); }); // 17 SeparateLoop
		i32 v24 = (v22 > 0); // 18 Broadcast


		// LOOP  6 [3 4 5] Audio 2
	f32 v35[2];

		if (v24) { // 35 ControlFlow  is_consumed_in_loop false

			// LOOP  3 [0] Audio 2
			for (usize i = 0; i < 2; ++i) {
				f32 v25 = l_d3[i]; // 11 FanOut
				l_d2[i] = (bv17[i] ? v25 : l_d2[i]); // 14
				f32 v30 = (bv17[i] ? birandf(p->rgen1) : v25); // 15 Temp
				l_d3[i] = v30; // 16
				v35[i] = v30;
			}

		} else {

			// LOOP  5 [] Audio 2
			for (usize i = 0; i < 2; ++i) {
				v35[i] = 0.0f;
			}

		}

	}
	std::memcpy(p->d0, l_d0, sizeof l_d0);
	std::memcpy(p->d1, l_d1, sizeof l_d1);
	std::memcpy(p->d2, l_d2, sizeof l_d2);
	std::memcpy(p->d3, l_d3, sizeof l_d3);
	}
	u_lfnoise1_v1_scatter(p, off, n);
}

tzpl_SynthFuns u_lfnoise1_v1_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_lfnoise1_v1_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_lfnoise1_v1_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_lfnoise1_v1_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_lfnoise1_v1_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_lfnoise1_v1_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_lfnoise1_v1_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_lfnoise1_v1";
	def.funs = u_lfnoise1_v1_funs;
	def.num_ins = 1;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"freq", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_lfnoise1_1

// ---- the general body: any other arguments
namespace tzplv_u_lfnoise1_g {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_lfnoise1_g_funs;

typedef struct u_lfnoise1_g {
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
	RandState1 rgen0;
	RandState1 rgen1;
	f64 v4;

	// block buffers (maxBlock rows)
	i32* bk17;

	// delays
	f64* d0;
	f32* d1;
	f32* d2;
	f32* d3;

	u64 d0_mask;
	u64 d1_mask;
	u64 d2_mask;
	u64 d3_mask;
	// sizes that depend on the arguments, and each rounded up to 4
	i32 nd0, nd0p; // chans
	f32* s_v35;

} u_lfnoise1_g;

static void u_lfnoise1_g_release(u_lfnoise1_g* p) {
	free(p->bin0);
	free(p->bout0);
	free(p->bk17);
	free(p->d0);
	free(p->d1);
	free(p->d2);
	free(p->d3);
	free(p->s_v35);
	free(p);
}

u_lfnoise1_g* u_lfnoise1_g_allocArgs(int32_t maxBlock, const int64_t* a) {
	u_lfnoise1_g* p = (u_lfnoise1_g*)calloc(1, sizeof(u_lfnoise1_g));
	if (!p) return nullptr;
	p->funs = u_lfnoise1_g_funs;
	p->nd0 = (i32)(a[0]); p->nd0p = (p->nd0 + 3) & ~3; // chans
	if (maxBlock < 1) maxBlock = 1;
	bool ok = true;
	ok &= (p->bin0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bout0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk17 = (i32*)calloc((size_t)maxBlock * p->nd0p, sizeof(i32))) != nullptr;
	ok &= (p->d0 = (decltype(p->d0))voice_calloc((size_t)(p->nd0p), sizeof(*p->d0))) != nullptr;
	ok &= (p->d1 = (decltype(p->d1))voice_calloc((size_t)(p->nd0p), sizeof(*p->d1))) != nullptr;
	ok &= (p->d2 = (decltype(p->d2))voice_calloc((size_t)(p->nd0p), sizeof(*p->d2))) != nullptr;
	ok &= (p->d3 = (decltype(p->d3))voice_calloc((size_t)(p->nd0p), sizeof(*p->d3))) != nullptr;
	ok &= (p->s_v35 = (decltype(p->s_v35))voice_calloc((size_t)(p->nd0p), sizeof(*p->s_v35))) != nullptr;
	if (!ok) { u_lfnoise1_g_release(p); return nullptr; }
	return p;
}

u_lfnoise1_g* u_lfnoise1_g_alloc(int32_t maxBlock) {
	const int64_t a[1] = {1};
	return u_lfnoise1_g_allocArgs(maxBlock, a);
}

tzpl_SErr u_lfnoise1_g_free(u_lfnoise1_g* p) {
	tzpl_SErr u_lfnoise1_g_uninit(u_lfnoise1_g* p);
	u_lfnoise1_g_uninit(p);
	u_lfnoise1_g_release(p);
	return tzpl_errNone;
}

static inline void u_lfnoise1_g_gather(u_lfnoise1_g* p, i32 from, i32 count) {
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, from, count, p->bin0);
}

static inline void u_lfnoise1_g_scatter(u_lfnoise1_g* p, i32 from, i32 count) {
	tzpl::dsp::blockToPort(p->bout0, p->nd0, p->nd0p, (f32* const*)p->outs[0].chans, from, count);
}

tzpl_SErr u_lfnoise1_g_init(u_lfnoise1_g* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in0 = p->bin0; (void)in0;
	arc4seedrand(p->rgen0);
	arc4seedrand(p->rgen1);

	// LOOP  1 [] Init 1
	p->v4 = f64((f32)(p->sd)); // 3 Rate

	for (int c = 0; c < p->nd0; ++c) p->d2[c] = birandf(p->rgen0);
	for (int c = 0; c < p->nd0; ++c) p->d3[c] = birandf(p->rgen0);
	return tzpl_errNone;
}

tzpl_SErr u_lfnoise1_g_uninit(u_lfnoise1_g* p) {
	return tzpl_errNone;
}

tzpl_SErr u_lfnoise1_g_reset(u_lfnoise1_g* p) {
	u_lfnoise1_g_uninit(p);
	u_lfnoise1_g_init(p);
	return tzpl_errNone;
}

void u_lfnoise1_g_process(u_lfnoise1_g* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, off, n, p->bin0);
	{
	auto const l_v4 = p->v4;
	f32* __restrict r_in0 = p->bin0;
	f32* __restrict r_out0 = p->bout0;
	i32* __restrict r_bv17 = p->bk17;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * p->nd0p;
		f32* out0 = r_out0 + (bi) * p->nd0p;
		i32* bv17 = r_bv17 + (bi) * 1 * p->nd0p;

		// LOOP  0 [1] Audio chans
		for (usize i = 0; i < (usize)p->nd0; ++i) {
			f64 v1 = p->d0[i]; // 1 FanOut
			f64 v6 = (v1 + (f64(in0[i]) * l_v4)); // 4 FanOut
			p->d0[i] = (v6 - std::floor(v6)); // 5
			f32 v11 = f32(v1); // 6 FanOut
			f32 v13 = p->d1[i]; // 7 FanOut
			p->d1[i] = v11; // 8
			f32 v38 = p->d2[i]; // 9 FanOut
			bv17[i] = (std::abs((v11 - v13)) > 0.5f); // 13 Graph
			out0[i] = (v38 + ((p->d3[i] - v38) * v13)); // 22 Sink outlet
		}


		// LOOP  4 [0] Audio 1
		i32 v22 = [&]{ i32 z = bv17[0]; for (usize _k22 = 1; _k22 < (usize)p->nd0; ++_k22) { z = (z + bv17[(0 + _k22)]); } return z; }(); // 17 SeparateLoop
		i32 v24 = (v22 > 0); // 18 Broadcast


		// LOOP  6 [3 4 5] Audio chans
	f32* v35 = p->s_v35;

		if (v24) { // 35 ControlFlow  is_consumed_in_loop false

			// LOOP  3 [0] Audio chans
			for (usize i = 0; i < (usize)p->nd0; ++i) {
				f32 v25 = p->d3[i]; // 11 FanOut
				p->d2[i] = (bv17[i] ? v25 : p->d2[i]); // 14
				f32 v30 = (bv17[i] ? birandf(p->rgen1) : v25); // 15 Temp
				p->d3[i] = v30; // 16
				v35[i] = v30;
			}

		} else {

			// LOOP  5 [] Audio chans
			// SIMD 4x (padded)
			for (usize i = 0; i < (usize)p->nd0p; i += 4) {
				*(f32x4*)(&v35[i]) = (f32x4)(0.0f);
			}

		}

	}
	}
	u_lfnoise1_g_scatter(p, off, n);
}

tzpl_SynthFuns u_lfnoise1_g_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_lfnoise1_g_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_lfnoise1_g_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_lfnoise1_g_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_lfnoise1_g_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_lfnoise1_g_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_lfnoise1_g_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_lfnoise1_g";
	def.funs = u_lfnoise1_g_funs;
	def.num_ins = 1;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"freq", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}


static tzpl_SErr u_lfnoise1_g_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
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
	tzpl_ArgDefList list = {1, args, u_lfnoise1_g_shapes, (tzpl_SynthData* (*)(int32_t, const int64_t*))u_lfnoise1_g_allocArgs};
	return list;
}



} // namespace tzplv_u_lfnoise1_g

namespace {
struct u_lfnoise1_Variants {
	tzpl_SynthDef defs[2];
	u_lfnoise1_Variants() {
		defs[0] = tzplv_u_lfnoise1_0::load();
		defs[1] = tzplv_u_lfnoise1_1::load();
	}
};
u_lfnoise1_Variants const& u_lfnoise1_variants() { static u_lfnoise1_Variants v; return v; }
const int64_t u_lfnoise1_variantArgs[2][1] = {
	{1},
	{2},
};
int u_lfnoise1_findVariant(const int64_t* a) {
	for (int k = 0; k < 2; ++k) {
		bool same = true;
		for (int i = 0; i < 1; ++i) same = same && a[i] == u_lfnoise1_variantArgs[k][i];
		if (same) return k;
	}
	return -1;
}
} // namespace

static tzpl_SErr u_lfnoise1_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
	return tzplv_u_lfnoise1_g::loadArgDefs().shapes(a, ins, outs);
}

static tzpl_SynthData* u_lfnoise1_allocArgs(int32_t maxBlock, const int64_t* a) {
	int k = u_lfnoise1_findVariant(a);
	if (k < 0) return tzplv_u_lfnoise1_g::loadArgDefs().alloc(maxBlock, a);
	tzpl_SynthDef const& d = u_lfnoise1_variants().defs[k];
	tzpl_SynthData* p = d.funs.alloc(maxBlock);
	if (p) p->funs = d.funs;
	return p;
}

static tzpl_SynthDef load() {
	tzpl_SynthDef def = u_lfnoise1_variants().defs[0];
	def.name = "u_lfnoise1";
	return def;
}

static tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = {
		{"chans", 1},
	};
	tzpl_ArgDefList list = {1, args, u_lfnoise1_shapes, u_lfnoise1_allocArgs};
	return list;
}

extern "C" const tzpl_StaticPlugin tzplp_u_lfnoise1 = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	loadArgDefs,
};
