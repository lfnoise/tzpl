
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

// ---- variant 0: u_pink(1)
namespace tzplv_u_pink_0 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_pink_v0_funs;

typedef struct u_pink_v0 {
	tzpl_SynthFuns funs;
	struct tzpl_Engine* engine;
	struct tzpl_Node* node;
	int32_t num_ins;
	int32_t num_outs;
	int32_t maxBlock;
	tzpl_InPort* ins;
	tzpl_OutPort* outs;
	double fs, sd; // sample rate, sample dur

	// constants
	i64 c13[16];

	// instance variables
	RandState1 rgen0;

	// delays
	i64 d0[16];
	i64 d1;
	i64 d2;

	u64 d0_mask;
	u64 d1_mask;
	u64 d2_mask;
} u_pink_v0;

u_pink_v0* u_pink_v0_alloc(int32_t maxBlock) {
	u_pink_v0* p = (u_pink_v0*)calloc(1, sizeof(u_pink_v0));
	p->funs = u_pink_v0_funs;
	if (maxBlock < 1) maxBlock = 1;
	return p;
}

tzpl_SErr u_pink_v0_free(u_pink_v0* p) {
	tzpl_SErr u_pink_v0_uninit(u_pink_v0* p);
	u_pink_v0_uninit(p);
	free(p);
	return tzpl_errNone;
}

static inline void u_pink_v0_gather(u_pink_v0* p, i32 from, i32 count) {
}

static inline void u_pink_v0_scatter(u_pink_v0* p, i32 from, i32 count) {
}

tzpl_SErr u_pink_v0_init(u_pink_v0* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static i64 k13[16] = {39LL, 29LL, 36LL, 32LL, 32LL, 32LL, 32LL, 32LL, 32LL, 32LL, 32LL, 32LL, 32LL, 32LL, 32LL, 32LL};
	memcpy(p->c13, k13, 16 * sizeof(i64));
	arc4seedrand(p->rgen0);

	// LOOP  0 [] Init 16
	i64 v10[16];
	i64 v14[16];

	for (usize i = 0; i < 16; ++i) {
		v10[i] = ushr(i64(rand64(p->rgen0)), 11LL); // 1 FanOut
		v14[i] = (v10[i] * p->c13[i]); // 4 Temp
	}


	// LOOP  3 [0] Init 1
	i64 v15 = reduce_rows<16, 1>(0, v14, [](i64 z, i64 x){ return (z + x); }); // 5 SeparateLoop

	p->d0[0] = v10[0];
	p->d0[1] = v10[1];
	p->d0[2] = v10[2];
	p->d0[3] = v10[3];
	p->d0[4] = v10[4];
	p->d0[5] = v10[5];
	p->d0[6] = v10[6];
	p->d0[7] = v10[7];
	p->d0[8] = v10[8];
	p->d0[9] = v10[9];
	p->d0[10] = v10[10];
	p->d0[11] = v10[11];
	p->d0[12] = v10[12];
	p->d0[13] = v10[13];
	p->d0[14] = v10[14];
	p->d0[15] = v10[15];
	p->d1 = v15;
	p->d2 = ushr(i64(rand64(p->rgen0)), 11LL);
	return tzpl_errNone;
}

tzpl_SErr u_pink_v0_uninit(u_pink_v0* p) {
	return tzpl_errNone;
}

tzpl_SErr u_pink_v0_reset(u_pink_v0* p) {
	u_pink_v0_uninit(p);
	u_pink_v0_init(p);
	return tzpl_errNone;
}

void u_pink_v0_process(u_pink_v0* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	{
	alignas(32) i64 l_d0[16]; std::memcpy(l_d0, p->d0, sizeof l_d0);
	i64 l_d1 = p->d1;
	i64 l_d2 = p->d2;
	f32* __restrict r_out0 = (f32*)p->outs[0].chans[0];
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* out0 = r_out0 + (bi) * 1;

		// LOOP  5 [] Audio 1
		i64 v0 = i64(rand64(p->rgen0)); // 7 FanOut
		i64 v3 = (ctz(v0) & 15LL); // 8 Temp
		i64 v6 = ushr(v0, 11LL); // 9 Temp
		i64 v30 = i64(rand64(p->rgen0)); // 17 FanOut
		i64 v44 = (((v30 & 3LL) != 0LL) ? ushr(v30, 11LL) : l_d2); // 18 FanOut
		l_d2 = v44; // 19


		// LOOP  7 [1 5 6] Audio 1
		i64 v18 = l_d0[synthdef::mod(isize(v3), isize(16))]; // 13 SeparateLoop
		l_d0[synthdef::mod(isize(v3), isize(16))] = v6; // 11 DelayWrite (in-place put)
		i64 v24 = p->c13[synthdef::mod(isize(v3), isize(16))]; // 12 SeparateLoop
		i64 v28 = (l_d1 + (v24 * (v6 - v18))); // 14 FanOut
		l_d1 = v28; // 15
		out0[0] = f32((f64((-2522015791327477760LL + (v28 + (40LL * v44)))) * 4.336808689942018e-19)); // 20 Sink outlet

	}
	std::memcpy(p->d0, l_d0, sizeof l_d0);
	p->d1 = l_d1;
	p->d2 = l_d2;
	}
	u_pink_v0_scatter(p, off, n);
}

tzpl_SynthFuns u_pink_v0_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_pink_v0_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_pink_v0_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_pink_v0_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_pink_v0_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_pink_v0_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_pink_v0_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_pink_v0";
	def.funs = u_pink_v0_funs;
	def.num_ins = 0;
	def.num_outs = 1;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_pink_0

// ---- variant 1: u_pink(2)
namespace tzplv_u_pink_1 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_pink_v1_funs;

typedef struct u_pink_v1 {
	tzpl_SynthFuns funs;
	struct tzpl_Engine* engine;
	struct tzpl_Node* node;
	int32_t num_ins;
	int32_t num_outs;
	int32_t maxBlock;
	tzpl_InPort* ins;
	tzpl_OutPort* outs;
	double fs, sd; // sample rate, sample dur

	// constants
	i64 c1[16];
	f32 c2[2];

	// instance variables
	RandState1 rgen0;
	i64 v5[2];

	// delays
	i64 d0[32];
	i64 d1[2];
	i64 d2[2];

	u64 d0_mask;
	u64 d1_mask;
	u64 d2_mask;
} u_pink_v1;

u_pink_v1* u_pink_v1_alloc(int32_t maxBlock) {
	u_pink_v1* p = (u_pink_v1*)calloc(1, sizeof(u_pink_v1));
	p->funs = u_pink_v1_funs;
	if (maxBlock < 1) maxBlock = 1;
	return p;
}

tzpl_SErr u_pink_v1_free(u_pink_v1* p) {
	tzpl_SErr u_pink_v1_uninit(u_pink_v1* p);
	u_pink_v1_uninit(p);
	free(p);
	return tzpl_errNone;
}

static inline void u_pink_v1_gather(u_pink_v1* p, i32 from, i32 count) {
}

static inline void u_pink_v1_scatter(u_pink_v1* p, i32 from, i32 count) {
}

tzpl_SErr u_pink_v1_init(u_pink_v1* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static i64 k1[16] = {39LL, 29LL, 36LL, 32LL, 32LL, 32LL, 32LL, 32LL, 32LL, 32LL, 32LL, 32LL, 32LL, 32LL, 32LL, 32LL};
	memcpy(p->c1, k1, 16 * sizeof(i64));
	static f32 k2[2] = {16.0f, 16.0f};
	memcpy(p->c2, k2, 2 * sizeof(f32));
	arc4seedrand(p->rgen0);

	// LOOP  0 [] Init 32
	i64 v16[32];
	i64 v19[32];

	for (usize i = 0; i < 32; ++i) {
		v16[i] = ushr(i64(rand64(p->rgen0)), 11LL); // 1 Temp
		v19[i] = (v16[i] * p->c1[i&15]); // 5 Temp
	}


	// LOOP  1 [0] Init 32
	i64 v17[32];

	// SIMD 4x
	for (usize i = 0; i < 32; i += 4) {
		*(i64x4*)(&v17[i]) = *(i64x4*)(&v16[i]); // 2 SeparateLoop
	}


	// LOOP  4 [0] Init 2
	i64 v20[2];

	for (usize i = 0; i < 2; ++i) {
		v20[i] = reduce_rows<16, 1>((16 * ((16 * i) / 16)), v19, [](i64 z, i64 x){ return (z + x); }); // 6 SeparateLoop
	}


	// LOOP  6 [] Const 2
	for (usize i = 0; i < 2; ++i) {
		i64 v3 = [&]{ i64 z = p->c2[0]; for (usize _k = 1; _k < (1 + i); ++_k) { z = (z + p->c2[_k]); } return z; }(); // 8 SeparateLoop
		p->v5[i] = (v3 - 16LL); // 9 Rate
	}

	p->d0[0] = v17[0];
	p->d0[1] = v17[1];
	p->d0[2] = v17[2];
	p->d0[3] = v17[3];
	p->d0[4] = v17[4];
	p->d0[5] = v17[5];
	p->d0[6] = v17[6];
	p->d0[7] = v17[7];
	p->d0[8] = v17[8];
	p->d0[9] = v17[9];
	p->d0[10] = v17[10];
	p->d0[11] = v17[11];
	p->d0[12] = v17[12];
	p->d0[13] = v17[13];
	p->d0[14] = v17[14];
	p->d0[15] = v17[15];
	p->d0[16] = v17[16];
	p->d0[17] = v17[17];
	p->d0[18] = v17[18];
	p->d0[19] = v17[19];
	p->d0[20] = v17[20];
	p->d0[21] = v17[21];
	p->d0[22] = v17[22];
	p->d0[23] = v17[23];
	p->d0[24] = v17[24];
	p->d0[25] = v17[25];
	p->d0[26] = v17[26];
	p->d0[27] = v17[27];
	p->d0[28] = v17[28];
	p->d0[29] = v17[29];
	p->d0[30] = v17[30];
	p->d0[31] = v17[31];
	p->d1[0] = v20[0];
	p->d1[1] = v20[1];
	p->d2[0] = ushr(i64(rand64(p->rgen0)), 11LL);
	p->d2[1] = ushr(i64(rand64(p->rgen0)), 11LL);
	return tzpl_errNone;
}

tzpl_SErr u_pink_v1_uninit(u_pink_v1* p) {
	return tzpl_errNone;
}

tzpl_SErr u_pink_v1_reset(u_pink_v1* p) {
	u_pink_v1_uninit(p);
	u_pink_v1_init(p);
	return tzpl_errNone;
}

void u_pink_v1_process(u_pink_v1* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	{
	alignas(32) i64 l_d0[32]; std::memcpy(l_d0, p->d0, sizeof l_d0);
	alignas(32) i64 l_d1[2]; std::memcpy(l_d1, p->d1, sizeof l_d1);
	alignas(32) i64 l_d2[2]; std::memcpy(l_d2, p->d2, sizeof l_d2);
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	for (i32 bi = off; bi < off + n; ++bi) {

		// LOOP  7 [6] Audio 2
	i64 v9[2];
	i64 v23[2];
	i64 v12[2];
	i64 v49[2];

		for (usize i = 0; i < 2; ++i) {
			i64 v6 = i64(rand64(p->rgen0)); // 10 FanOut
			v9[i] = (ctz(v6) & 15LL); // 11 FanOut
			v23[i] = (p->v5[i] + v9[i]); // 12 Temp
			v12[i] = ushr(v6, 11LL); // 13 Temp
			i64 v35 = i64(rand64(p->rgen0)); // 21 FanOut
			v49[i] = (((v35 & 3LL) != 0LL) ? ushr(v35, 11LL) : l_d2[i]); // 22 FanOut
			l_d2[i] = v49[i]; // 23
		}


		// LOOP  9 [2 7] Audio 2
		for (usize i = 0; i < 2; ++i) {
			i64 v24 = l_d0[synthdef::mod(isize(v23[i]), isize(32))]; // 17 SeparateLoop
			i64 v30 = p->c1[synthdef::mod(isize(v9[i]), isize(16))]; // 16 SeparateLoop
			i64 v33 = (l_d1[i] + (v30 * (v12[i] - v24))); // 18 FanOut
			l_d1[i] = v33; // 19
			r_out0[i][bi] = f32((f64((-2522015791327477760LL + (v33 + (40LL * v49[i])))) * 4.336808689942018e-19)); // 24 Sink outlet
		}


		// LOOP 10 [2 8 9] Audio 2
		for (usize i = 0; i < 2; ++i) {
			l_d0[synthdef::mod(isize(v23[i]), isize(32))] = v12[i]; // 15 DelayWrite (in-place put)
		}

	}
	std::memcpy(p->d0, l_d0, sizeof l_d0);
	std::memcpy(p->d1, l_d1, sizeof l_d1);
	std::memcpy(p->d2, l_d2, sizeof l_d2);
	}
	u_pink_v1_scatter(p, off, n);
}

tzpl_SynthFuns u_pink_v1_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_pink_v1_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_pink_v1_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_pink_v1_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_pink_v1_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_pink_v1_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_pink_v1_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_pink_v1";
	def.funs = u_pink_v1_funs;
	def.num_ins = 0;
	def.num_outs = 1;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_pink_1

// ---- the general body: any other arguments
namespace tzplv_u_pink_g {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_pink_g_funs;

typedef struct u_pink_g {
	tzpl_SynthFuns funs;
	struct tzpl_Engine* engine;
	struct tzpl_Node* node;
	int32_t num_ins;
	int32_t num_outs;
	int32_t maxBlock;
	tzpl_InPort* ins;
	tzpl_OutPort* outs;
	double fs, sd; // sample rate, sample dur

	// constants
	i64 c1[16];

	// ports: block buffers (maxBlock rows, interleaved)
	f32* bout0;

	// instance variables
	RandState1 rgen0;
	i64* v5;

	// delays
	i64* d0;
	i64* d1;
	i64* d2;

	u64 d0_mask;
	u64 d1_mask;
	u64 d2_mask;
	// sizes that depend on the arguments, and each rounded up to 4
	i32 nd0, nd0p; // chans
	i32 nd1, nd1p; // 16*chans
	i64* s_v16;
	i64* s_v19;
	i64* s_v17;
	i64* s_v20;
	i64* s_v9;
	i64* s_v23;
	i64* s_v12;
	i64* s_v49;

} u_pink_g;

static void u_pink_g_release(u_pink_g* p) {
	free(p->bout0);
	free(p->v5);
	free(p->d0);
	free(p->d1);
	free(p->d2);
	free(p->s_v16);
	free(p->s_v19);
	free(p->s_v17);
	free(p->s_v20);
	free(p->s_v9);
	free(p->s_v23);
	free(p->s_v12);
	free(p->s_v49);
	free(p);
}

u_pink_g* u_pink_g_allocArgs(int32_t maxBlock, const int64_t* a) {
	u_pink_g* p = (u_pink_g*)calloc(1, sizeof(u_pink_g));
	if (!p) return nullptr;
	p->funs = u_pink_g_funs;
	p->nd0 = (i32)(a[0]); p->nd0p = (p->nd0 + 3) & ~3; // chans
	p->nd1 = (i32)(16 * a[0]); p->nd1p = (p->nd1 + 3) & ~3; // 16*chans
	if (maxBlock < 1) maxBlock = 1;
	bool ok = true;
	ok &= (p->bout0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->v5 = (decltype(p->v5))voice_calloc((size_t)(p->nd0p), sizeof(*p->v5))) != nullptr;
	ok &= (p->d0 = (decltype(p->d0))voice_calloc((size_t)(p->nd1p), sizeof(*p->d0))) != nullptr;
	ok &= (p->d1 = (decltype(p->d1))voice_calloc((size_t)(p->nd0p), sizeof(*p->d1))) != nullptr;
	ok &= (p->d2 = (decltype(p->d2))voice_calloc((size_t)(p->nd0p), sizeof(*p->d2))) != nullptr;
	ok &= (p->s_v16 = (decltype(p->s_v16))voice_calloc((size_t)(p->nd1p), sizeof(*p->s_v16))) != nullptr;
	ok &= (p->s_v19 = (decltype(p->s_v19))voice_calloc((size_t)(p->nd1p), sizeof(*p->s_v19))) != nullptr;
	ok &= (p->s_v17 = (decltype(p->s_v17))voice_calloc((size_t)(p->nd1p), sizeof(*p->s_v17))) != nullptr;
	ok &= (p->s_v20 = (decltype(p->s_v20))voice_calloc((size_t)(p->nd0p), sizeof(*p->s_v20))) != nullptr;
	ok &= (p->s_v9 = (decltype(p->s_v9))voice_calloc((size_t)(p->nd0p), sizeof(*p->s_v9))) != nullptr;
	ok &= (p->s_v23 = (decltype(p->s_v23))voice_calloc((size_t)(p->nd0p), sizeof(*p->s_v23))) != nullptr;
	ok &= (p->s_v12 = (decltype(p->s_v12))voice_calloc((size_t)(p->nd0p), sizeof(*p->s_v12))) != nullptr;
	ok &= (p->s_v49 = (decltype(p->s_v49))voice_calloc((size_t)(p->nd0p), sizeof(*p->s_v49))) != nullptr;
	if (!ok) { u_pink_g_release(p); return nullptr; }
	return p;
}

u_pink_g* u_pink_g_alloc(int32_t maxBlock) {
	const int64_t a[1] = {1};
	return u_pink_g_allocArgs(maxBlock, a);
}

tzpl_SErr u_pink_g_free(u_pink_g* p) {
	tzpl_SErr u_pink_g_uninit(u_pink_g* p);
	u_pink_g_uninit(p);
	u_pink_g_release(p);
	return tzpl_errNone;
}

static inline void u_pink_g_gather(u_pink_g* p, i32 from, i32 count) {
}

static inline void u_pink_g_scatter(u_pink_g* p, i32 from, i32 count) {
	tzpl::dsp::blockToPort(p->bout0, p->nd0, p->nd0p, (f32* const*)p->outs[0].chans, from, count);
}

tzpl_SErr u_pink_g_init(u_pink_g* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static i64 k1[16] = {39LL, 29LL, 36LL, 32LL, 32LL, 32LL, 32LL, 32LL, 32LL, 32LL, 32LL, 32LL, 32LL, 32LL, 32LL, 32LL};
	memcpy(p->c1, k1, 16 * sizeof(i64));
	arc4seedrand(p->rgen0);

	// LOOP  0 [] Init 16*chans
	i64* v16 = p->s_v16;
	i64* v19 = p->s_v19;

	for (usize i = 0; i < (usize)p->nd1; ++i) {
		v16[i] = ushr(i64(rand64(p->rgen0)), 11LL); // 1 Temp
		v19[i] = (v16[i] * p->c1[(i) % 16]); // 5 Temp
	}


	// LOOP  1 [0] Init 16*chans
	i64* v17 = p->s_v17;

	// SIMD 4x (padded)
	for (usize i = 0; i < (usize)p->nd1p; i += 4) {
		*(i64x4*)(&v17[i]) = *(i64x4*)(&v16[i]); // 2 SeparateLoop
	}


	// LOOP  4 [0] Init chans
	i64* v20 = p->s_v20;

	for (usize i = 0; i < (usize)p->nd0; ++i) {
		v20[i] = [&]{ i64 z = v19[((i) * 16)]; for (usize _k20 = 1; _k20 < 16; ++_k20) { z = (z + v19[(((i) * 16) + _k20)]); } return z; }(); // 6 SeparateLoop
	}


	// LOOP  6 [] Const chans
	for (usize i = 0; i < (usize)p->nd0; ++i) {
		i64 v3 = [&]{ i64 z = 16.0f; for (usize _k3 = 1; _k3 < (i + 1); ++_k3) { z = (z + 16.0f); } return z; }(); // 8 SeparateLoop
		p->v5[i] = (v3 - 16LL); // 9 Rate
	}

	for (int c = 0; c < p->nd1; ++c) p->d0[c] = v17[c];
	for (int c = 0; c < p->nd0; ++c) p->d1[c] = v20[c];
	for (int c = 0; c < p->nd0; ++c) p->d2[c] = ushr(i64(rand64(p->rgen0)), 11LL);
	return tzpl_errNone;
}

tzpl_SErr u_pink_g_uninit(u_pink_g* p) {
	return tzpl_errNone;
}

tzpl_SErr u_pink_g_reset(u_pink_g* p) {
	u_pink_g_uninit(p);
	u_pink_g_init(p);
	return tzpl_errNone;
}

void u_pink_g_process(u_pink_g* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	{
	f32* __restrict r_out0 = p->bout0;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* out0 = r_out0 + (bi) * p->nd0p;

		// LOOP  7 [6] Audio chans
	i64* v9 = p->s_v9;
	i64* v23 = p->s_v23;
	i64* v12 = p->s_v12;
	i64* v49 = p->s_v49;

		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			i64x4 v6 = i64x4{i64(rand64(p->rgen0)), ((i + 1) < (usize)p->nd0 ? i64(rand64(p->rgen0)) : i64(0)), ((i + 2) < (usize)p->nd0 ? i64(rand64(p->rgen0)) : i64(0)), ((i + 3) < (usize)p->nd0 ? i64(rand64(p->rgen0)) : i64(0))}; // 10 FanOut
			*(i64x4*)(&v9[i]) = (ctz(v6) & (i64x4)(15LL)); // 11 FanOut
			*(i64x4*)(&v23[i]) = (*(i64x4*)(&p->v5[i]) + *(i64x4*)(&v9[i])); // 12 Temp
			*(i64x4*)(&v12[i]) = ushr(v6, (i64x4)(11LL)); // 13 Temp
			i64x4 v35 = i64x4{i64(rand64(p->rgen0)), ((i + 1) < (usize)p->nd0 ? i64(rand64(p->rgen0)) : i64(0)), ((i + 2) < (usize)p->nd0 ? i64(rand64(p->rgen0)) : i64(0)), ((i + 3) < (usize)p->nd0 ? i64(rand64(p->rgen0)) : i64(0))}; // 21 FanOut
			*(i64x4*)(&v49[i]) = vsel(cmp01<i32>((v35 & (i64x4)(3LL)) != (i64x4)(0LL)), ushr(v35, (i64x4)(11LL)), *(i64x4*)(&p->d2[i])); // 22 FanOut
			*(i64x4*)(&p->d2[i]) = *(i64x4*)(&v49[i]); // 23 DelayWrite
		}


		// LOOP  9 [2 7] Audio chans
		for (usize i = 0; i < (usize)p->nd0; ++i) {
			i64 v24 = p->d0[(usize)synthdef::mod(isize(v23[i]), isize((usize)p->nd1))]; // 17 SeparateLoop
			i64 v30 = p->c1[((usize)synthdef::mod(isize(v9[i]), isize(16)))]; // 16 SeparateLoop
			i64 v33 = (p->d1[i] + (v30 * (v12[i] - v24))); // 18 FanOut
			p->d1[i] = v33; // 19
			out0[i] = f32((f64((-2522015791327477760LL + (v33 + (40LL * v49[i])))) * 4.336808689942018e-19)); // 24 Sink outlet
		}


		// LOOP 10 [2 8 9] Audio chans
		for (usize i = 0; i < (usize)p->nd0; ++i) {
			p->d0[synthdef::mod(isize(v23[i]), isize(p->nd1))] = v12[i]; // 15 DelayWrite (in-place put)
		}

	}
	}
	u_pink_g_scatter(p, off, n);
}

tzpl_SynthFuns u_pink_g_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_pink_g_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_pink_g_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_pink_g_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_pink_g_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_pink_g_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_pink_g_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_pink_g";
	def.funs = u_pink_g_funs;
	def.num_ins = 0;
	def.num_outs = 1;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}


static tzpl_SErr u_pink_g_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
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
	tzpl_ArgDefList list = {1, args, u_pink_g_shapes, (tzpl_SynthData* (*)(int32_t, const int64_t*))u_pink_g_allocArgs};
	return list;
}



} // namespace tzplv_u_pink_g

namespace {
struct u_pink_Variants {
	tzpl_SynthDef defs[2];
	u_pink_Variants() {
		defs[0] = tzplv_u_pink_0::load();
		defs[1] = tzplv_u_pink_1::load();
	}
};
u_pink_Variants const& u_pink_variants() { static u_pink_Variants v; return v; }
const int64_t u_pink_variantArgs[2][1] = {
	{1},
	{2},
};
int u_pink_findVariant(const int64_t* a) {
	for (int k = 0; k < 2; ++k) {
		bool same = true;
		for (int i = 0; i < 1; ++i) same = same && a[i] == u_pink_variantArgs[k][i];
		if (same) return k;
	}
	return -1;
}
} // namespace

static tzpl_SErr u_pink_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
	return tzplv_u_pink_g::loadArgDefs().shapes(a, ins, outs);
}

static tzpl_SynthData* u_pink_allocArgs(int32_t maxBlock, const int64_t* a) {
	int k = u_pink_findVariant(a);
	if (k < 0) return tzplv_u_pink_g::loadArgDefs().alloc(maxBlock, a);
	tzpl_SynthDef const& d = u_pink_variants().defs[k];
	tzpl_SynthData* p = d.funs.alloc(maxBlock);
	if (p) p->funs = d.funs;
	return p;
}

static tzpl_SynthDef load() {
	tzpl_SynthDef def = u_pink_variants().defs[0];
	def.name = "u_pink";
	return def;
}

static tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = {
		{"chans", 1},
	};
	tzpl_ArgDefList list = {1, args, u_pink_shapes, u_pink_allocArgs};
	return list;
}

extern "C" const tzpl_StaticPlugin tzplp_u_pink = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	loadArgDefs,
};
