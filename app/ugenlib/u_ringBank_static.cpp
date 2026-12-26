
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

// ---- variant 0: u_ringBank(1)
namespace tzplv_u_ringBank_0 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_ringBank_v0_funs;

typedef struct u_ringBank_v0 {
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
	f32 c18[8];
	f32 c5[8];
	f32 c50[8];

	// instance variables
	f32 v7;
	f32 v9;
	f32 v28;

	// block buffers (maxBlock rows)
	f32* bk4;
	f32* bk15;
	f32* bk23;
	f32* bk37;
	f32* bk6;
	f32* bk10;
	f32* bk33;
	f32* bt42;
	f32* bt52;

	// delays
	f32 d0[2];
	f32 d1[2][8];

	u64 d0_wrpos;
	u64 d0_mask;
	u64 d1_wrpos;
	u64 d1_mask;
	// parameter groups: cached source versions
	u32 pgv2[1];
	u32 pgv1[1];
	u8 pg_first;

} u_ringBank_v0;

u_ringBank_v0* u_ringBank_v0_alloc(int32_t maxBlock) {
	u_ringBank_v0* p = (u_ringBank_v0*)calloc(1, sizeof(u_ringBank_v0));
	p->funs = u_ringBank_v0_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bk4 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk15 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk23 = (f32*)calloc((size_t)maxBlock * 8, sizeof(f32));
	p->bk37 = (f32*)calloc((size_t)maxBlock * 8, sizeof(f32));
	p->bk6 = (f32*)calloc((size_t)maxBlock * 8, sizeof(f32));
	p->bk10 = (f32*)calloc((size_t)maxBlock * 8, sizeof(f32));
	p->bk33 = (f32*)calloc((size_t)maxBlock * 8, sizeof(f32));
	p->bt42 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt52 = (f32*)calloc((size_t)maxBlock * 8, sizeof(f32));
	return p;
}

tzpl_SErr u_ringBank_v0_free(u_ringBank_v0* p) {
	tzpl_SErr u_ringBank_v0_uninit(u_ringBank_v0* p);
	u_ringBank_v0_uninit(p);
	free(p->bk4);
	free(p->bk15);
	free(p->bk23);
	free(p->bk37);
	free(p->bk6);
	free(p->bk10);
	free(p->bk33);
	free(p->bt42);
	free(p->bt52);
	free(p);
	return tzpl_errNone;
}

static inline void u_ringBank_v0_gather(u_ringBank_v0* p, i32 from, i32 count) {
}

static inline void u_ringBank_v0_scatter(u_ringBank_v0* p, i32 from, i32 count) {
}

tzpl_SErr u_ringBank_v0_init(u_ringBank_v0* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z0[1] = {}; f32* in0 = z0; (void)in0;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;
	static f32 z2[1] = {}; f32* in2 = z2; (void)in2;
	static f32 k18[8] = {1.0f, 0.78f, 0.62f, 0.5f, 0.42f, 0.36f, 0.31f, 0.27f};
	memcpy(p->c18, k18, 8 * sizeof(f32));
	static f32 k5[8] = {1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 7.0f, 8.0f};
	memcpy(p->c5, k5, 8 * sizeof(f32));
	static f32 k50[8] = {1.0f, 0.62f, 0.45f, 0.35f, 0.28f, 0.22f, 0.18f, 0.15f};
	memcpy(p->c50, k50, 8 * sizeof(f32));

	// LOOP  2 [] Init 1
	p->v7 = (f32)(p->fs); // 4 Rate
	p->v9 = (0.45f * p->v7); // 12 Rate
	p->v28 = (f32)(p->sd); // 13 Rate

	p->d0_wrpos = 0;
	p->d0_mask = 1;
	p->d1_wrpos = 0;
	p->d1_mask = 1;
	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_ringBank_v0_uninit(u_ringBank_v0* p) {
	return tzpl_errNone;
}

tzpl_SErr u_ringBank_v0_reset(u_ringBank_v0* p) {
	u_ringBank_v0_uninit(p);
	u_ringBank_v0_init(p);
	return tzpl_errNone;
}

void u_ringBank_v0_process(u_ringBank_v0* p, i32 off, i32 n) {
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
	u8 pgd1 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[1].isConst[c];
		u32 v = p->ins[1].version[c];
		u8 d = !k ? 2 : (v != p->pgv1[c] ? 1 : 0);
		if (d > pgd1) pgd1 = d;
		p->pgv1[c] = k ? v : 0xffffffffu;
	}
	u8 pg0 = std::max<u8>({p->pg_first, pgd2});
	u8 pg1 = std::max<u8>({p->pg_first, pgd1});
	u8 pg2 = std::max<u8>({p->pg_first, pgd2, pgd1});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	i32 pgS2 = pg2 == 2;
	if (pg0 == 2) {
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_bv4 = p->bk4;
	f32* __restrict r_bv15 = p->bk15;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in2 = r_in2 + (bi) * 1;
		f32& bv4 = r_bv4[(bi) * pgS0];
		f32& bv15 = r_bv15[(bi) * pgS0];

		// LOOP  1 [2] Block 1
		bv4 = std::max(in2[0], 0.05f); // 3 Rate
		bv15 = (3.0f / std::sqrt((bv4 * p->v7))); // 5 Rate

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_bv4 = p->bk4;
	f32* __restrict r_bv15 = p->bk15;
		f32* in2 = r_in2 + (bi) * 1;
		f32& bv4 = r_bv4[(bi) * pgS0];
		f32& bv15 = r_bv15[(bi) * pgS0];

		// LOOP  1 [2] Block 1
		bv4 = std::max(in2[0], 0.05f); // 3 Rate
		bv15 = (3.0f / std::sqrt((bv4 * p->v7))); // 5 Rate

	}
	if (pg0 == 2) {
	f32* __restrict r_bv4 = p->bk4;
	f32* __restrict r_bv23 = p->bk23;
	f32* __restrict r_bv37 = p->bk37;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32& bv4 = r_bv4[(bi) * pgS0];
		f32* bv23 = r_bv23 + (bi) * pgS0 * 8;
		f32* bv37 = r_bv37 + (bi) * pgS0 * 8;

		// LOOP  3 [1 2] Block 8
		// SIMD 4x
		for (usize i = 0; i < 8; i += 4) {
			*(f32x4*)(&bv23[i]) = ((f32x4)(1.0f) / (((f32x4)(bv4) * *(f32x4*)(&p->c18[i])) * (f32x4)(p->v7))); // 9 Rate
			*(f32x4*)(&bv37[i]) = -pow((f32x4)(0.001f), (*(f32x4*)(&bv23[i]) + *(f32x4*)(&bv23[i]))); // 15 Rate
		}

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_bv4 = p->bk4;
	f32* __restrict r_bv23 = p->bk23;
	f32* __restrict r_bv37 = p->bk37;
		f32& bv4 = r_bv4[(bi) * pgS0];
		f32* bv23 = r_bv23 + (bi) * pgS0 * 8;
		f32* bv37 = r_bv37 + (bi) * pgS0 * 8;

		// LOOP  3 [1 2] Block 8
		// SIMD 4x
		for (usize i = 0; i < 8; i += 4) {
			*(f32x4*)(&bv23[i]) = ((f32x4)(1.0f) / (((f32x4)(bv4) * *(f32x4*)(&p->c18[i])) * (f32x4)(p->v7))); // 9 Rate
			*(f32x4*)(&bv37[i]) = -pow((f32x4)(0.001f), (*(f32x4*)(&bv23[i]) + *(f32x4*)(&bv23[i]))); // 15 Rate
		}

	}
	if (pg1 == 2) {
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv6 = p->bk6;
	f32* __restrict r_bv10 = p->bk10;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f32* bv6 = r_bv6 + (bi) * pgS1 * 8;
		f32* bv10 = r_bv10 + (bi) * pgS1 * 8;

		// LOOP  5 [2 4] Block 8
		for (usize i = 0; i < 8; ++i) {
			bv6[i] = (in1[0] * p->c5[i]); // 11 Rate
			bv10[i] = (bv6[i] < p->v9); // 18 Rate
		}

		}
	} else if (pg1 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv6 = p->bk6;
	f32* __restrict r_bv10 = p->bk10;
		f32* in1 = r_in1 + (bi) * 1;
		f32* bv6 = r_bv6 + (bi) * pgS1 * 8;
		f32* bv10 = r_bv10 + (bi) * pgS1 * 8;

		// LOOP  5 [2 4] Block 8
		for (usize i = 0; i < 8; ++i) {
			bv6[i] = (in1[0] * p->c5[i]); // 11 Rate
			bv10[i] = (bv6[i] < p->v9); // 18 Rate
		}

	}
	if (pg2 == 2) {
	f32* __restrict r_bv23 = p->bk23;
	f32* __restrict r_bv6 = p->bk6;
	f32* __restrict r_bv33 = p->bk33;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* bv23 = r_bv23 + (bi) * pgS0 * 8;
		f32* bv6 = r_bv6 + (bi) * pgS1 * 8;
		f32* bv33 = r_bv33 + (bi) * pgS2 * 8;

		// LOOP  6 [2 3 5] Block 8
		// SIMD 4x
		for (usize i = 0; i < 8; i += 4) {
			*(f32x4*)(&bv33[i]) = (((f32x4)(2.0f) * pow((f32x4)(0.001f), *(f32x4*)(&bv23[i]))) * cos(((min(*(f32x4*)(&bv6[i]), (f32x4)(p->v9)) * (f32x4)(6.2831855f)) * (f32x4)(p->v28)))); // 14 Rate
		}

		}
	} else if (pg2 == 1) {
		i32 bi = off;
	f32* __restrict r_bv23 = p->bk23;
	f32* __restrict r_bv6 = p->bk6;
	f32* __restrict r_bv33 = p->bk33;
		f32* bv23 = r_bv23 + (bi) * pgS0 * 8;
		f32* bv6 = r_bv6 + (bi) * pgS1 * 8;
		f32* bv33 = r_bv33 + (bi) * pgS2 * 8;

		// LOOP  6 [2 3 5] Block 8
		// SIMD 4x
		for (usize i = 0; i < 8; i += 4) {
			*(f32x4*)(&bv33[i]) = (((f32x4)(2.0f) * pow((f32x4)(0.001f), *(f32x4*)(&bv23[i]))) * cos(((min(*(f32x4*)(&bv6[i]), (f32x4)(p->v9)) * (f32x4)(6.2831855f)) * (f32x4)(p->v28)))); // 14 Rate
		}

	}
	{
	alignas(32) f32 l_d0[2]; std::memcpy(l_d0, p->d0, sizeof l_d0);
	u64 l_d0_wrpos = p->d0_wrpos;
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_bv15 = p->bk15;
	f32* __restrict r_v42 = p->bt42;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32& bv15 = r_bv15[(bi) * pgS0];
		f32& v42 = r_v42[bi];

		// LOOP  0 [1] Audio 1
		f32 v16 = (in0[0] * bv15); // 6 FanOut
		v42 = (0.5f * (v16 - (l_d0_wrpos >= u64(2) ? l_d0[(l_d0_wrpos - u64(2)) & 1] : 0.0f))); // 8 Broadcast
		l_d0[l_d0_wrpos & 1] = v16; // 7

		++l_d0_wrpos;
	}
	std::memcpy(p->d0, l_d0, sizeof l_d0);
	p->d0_wrpos = l_d0_wrpos;
	}
	{
	alignas(32) f32 l_d1[2][8]; std::memcpy(l_d1, p->d1, sizeof l_d1);
	u64 l_d1_wrpos = p->d1_wrpos;
	f32* __restrict r_bv37 = p->bk37;
	f32* __restrict r_bv10 = p->bk10;
	f32* __restrict r_bv33 = p->bk33;
	f32* __restrict r_v42 = p->bt42;
	f32* __restrict r_v52 = p->bt52;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* bv37 = r_bv37 + (bi) * pgS0 * 8;
		f32* bv10 = r_bv10 + (bi) * pgS1 * 8;
		f32* bv33 = r_bv33 + (bi) * pgS2 * 8;
		f32& v42 = r_v42[bi];
		f32* v52 = r_v52 + (bi) * 8;

		// LOOP  7 [0 3 5 6] Audio 8
		// SIMD 4x
		for (usize i = 0; i < 8; i += 4) {
			f32x4 v48 = (((f32x4)(v42) + (*(f32x4*)(&bv33[i]) * (l_d1_wrpos >= u64(1) ? *(f32x4*)(&l_d1[(l_d1_wrpos - u64(1)) & 1][i]) : (f32x4)(0.0f)))) + (*(f32x4*)(&bv37[i]) * (l_d1_wrpos >= u64(2) ? *(f32x4*)(&l_d1[(l_d1_wrpos - u64(2)) & 1][i]) : (f32x4)(0.0f)))); // 16 FanOut
			*(f32x4*)(&l_d1[l_d1_wrpos & 1][i]) = v48; // 17 DelayWrite
			*(f32x4*)(&v52[i]) = ((v48 * *(f32x4*)(&p->c50[i])) * *(f32x4*)(&bv10[i])); // 19 Temp
		}

		++l_d1_wrpos;
	}
	std::memcpy(p->d1, l_d1, sizeof l_d1);
	p->d1_wrpos = l_d1_wrpos;
	}
	{
	f32* __restrict r_out0 = (f32*)p->outs[0].chans[0];
	f32* __restrict r_v52 = p->bt52;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* out0 = r_out0 + (bi) * 1;
		f32* v52 = r_v52 + (bi) * 8;

		// LOOP  8 [7] Audio 1
		f32 v53 = reduce_rows<8, 1>(0, v52, [](f32 z, f32 x){ return (z + x); }); // 20 SeparateLoop
		out0[0] = v53; // 21 Sink outlet

	}
	}
	u_ringBank_v0_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_ringBank_v0_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_ringBank_v0_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_ringBank_v0_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_ringBank_v0_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_ringBank_v0_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_ringBank_v0_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_ringBank_v0_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_ringBank_v0";
	def.funs = u_ringBank_v0_funs;
	def.num_ins = 3;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"exc", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"freq", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 20000.0, 440.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"decayTime", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {-30.0, 30.0, 2.5, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_ringBank_0

// ---- variant 1: u_ringBank(2)
namespace tzplv_u_ringBank_1 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_ringBank_v1_funs;

typedef struct u_ringBank_v1 {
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
	f32 c18[8];
	f32 c5[8];
	f32 c50[8];

	// ports: block buffers (maxBlock rows, interleaved)
	f32* bin1;
	f32* bin2;

	// instance variables
	f32 v7;
	f32 v9;
	f32 v28;

	// block buffers (maxBlock rows)
	f32* bk4;
	f32* bk15;
	f32* bk23;
	f32* bk37;
	f32* bk6;
	f32* bk10;
	f32* bk33;
	f32* bt42;
	f32* bt52;

	// delays
	f32 d0[2][2];
	f32 d1[2][8];

	u64 d0_wrpos;
	u64 d0_mask;
	u64 d1_wrpos;
	u64 d1_mask;
	// parameter groups: cached source versions
	u32 pgv2[2];
	u32 pgv1[2];
	u8 pg_first;

} u_ringBank_v1;

u_ringBank_v1* u_ringBank_v1_alloc(int32_t maxBlock) {
	u_ringBank_v1* p = (u_ringBank_v1*)calloc(1, sizeof(u_ringBank_v1));
	p->funs = u_ringBank_v1_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bin1 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bin2 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk4 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk15 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk23 = (f32*)calloc((size_t)maxBlock * 8, sizeof(f32));
	p->bk37 = (f32*)calloc((size_t)maxBlock * 8, sizeof(f32));
	p->bk6 = (f32*)calloc((size_t)maxBlock * 8, sizeof(f32));
	p->bk10 = (f32*)calloc((size_t)maxBlock * 8, sizeof(f32));
	p->bk33 = (f32*)calloc((size_t)maxBlock * 8, sizeof(f32));
	p->bt42 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bt52 = (f32*)calloc((size_t)maxBlock * 8, sizeof(f32));
	return p;
}

tzpl_SErr u_ringBank_v1_free(u_ringBank_v1* p) {
	tzpl_SErr u_ringBank_v1_uninit(u_ringBank_v1* p);
	u_ringBank_v1_uninit(p);
	free(p->bin1);
	free(p->bin2);
	free(p->bk4);
	free(p->bk15);
	free(p->bk23);
	free(p->bk37);
	free(p->bk6);
	free(p->bk10);
	free(p->bk33);
	free(p->bt42);
	free(p->bt52);
	free(p);
	return tzpl_errNone;
}

static inline void u_ringBank_v1_gather(u_ringBank_v1* p, i32 from, i32 count) {
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[1].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin1[i * 4 + c] = src[i];
	}
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[2].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin2[i * 4 + c] = src[i];
	}
}

static inline void u_ringBank_v1_scatter(u_ringBank_v1* p, i32 from, i32 count) {
}

tzpl_SErr u_ringBank_v1_init(u_ringBank_v1* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in1 = p->bin1; (void)in1;
	f32* in2 = p->bin2; (void)in2;
	static f32 k18[8] = {1.0f, 0.78f, 0.62f, 0.5f, 0.42f, 0.36f, 0.31f, 0.27f};
	memcpy(p->c18, k18, 8 * sizeof(f32));
	static f32 k5[8] = {1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 7.0f, 8.0f};
	memcpy(p->c5, k5, 8 * sizeof(f32));
	static f32 k50[8] = {1.0f, 0.62f, 0.45f, 0.35f, 0.28f, 0.22f, 0.18f, 0.15f};
	memcpy(p->c50, k50, 8 * sizeof(f32));

	// LOOP  2 [] Init 1
	p->v7 = (f32)(p->fs); // 4 Rate
	p->v9 = (0.45f * p->v7); // 12 Rate
	p->v28 = (f32)(p->sd); // 13 Rate

	p->d0_wrpos = 0;
	p->d0_mask = 1;
	p->d1_wrpos = 0;
	p->d1_mask = 1;
	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_ringBank_v1_uninit(u_ringBank_v1* p) {
	return tzpl_errNone;
}

tzpl_SErr u_ringBank_v1_reset(u_ringBank_v1* p) {
	u_ringBank_v1_uninit(p);
	u_ringBank_v1_init(p);
	return tzpl_errNone;
}

void u_ringBank_v1_process(u_ringBank_v1* p, i32 off, i32 n) {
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
	u8 pgd1 = 0;
	for (int c = 0; c < 2; ++c) {
		bool k = p->ins[1].isConst[c];
		u32 v = p->ins[1].version[c];
		u8 d = !k ? 2 : (v != p->pgv1[c] ? 1 : 0);
		if (d > pgd1) pgd1 = d;
		p->pgv1[c] = k ? v : 0xffffffffu;
	}
	u8 pg0 = std::max<u8>({p->pg_first, pgd2});
	u8 pg1 = std::max<u8>({p->pg_first, pgd1});
	u8 pg2 = std::max<u8>({p->pg_first, pgd2, pgd1});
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
	if (pg0 == 2) {
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_bv4 = p->bk4;
	f32* __restrict r_bv15 = p->bk15;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in2 = r_in2 + (bi) * 4;
		f32* bv4 = r_bv4 + (bi) * pgS0 * 4;
		f32* bv15 = r_bv15 + (bi) * pgS0 * 4;

		// LOOP  1 [2] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv4[i] = std::max(in2[i], 0.05f); // 3 Rate
			bv15[i] = (3.0f / std::sqrt((bv4[i] * p->v7))); // 5 Rate
		}

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_bv4 = p->bk4;
	f32* __restrict r_bv15 = p->bk15;
		f32* in2 = r_in2 + (bi) * 4;
		f32* bv4 = r_bv4 + (bi) * pgS0 * 4;
		f32* bv15 = r_bv15 + (bi) * pgS0 * 4;

		// LOOP  1 [2] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv4[i] = std::max(in2[i], 0.05f); // 3 Rate
			bv15[i] = (3.0f / std::sqrt((bv4[i] * p->v7))); // 5 Rate
		}

	}
	if (pg0 == 2) {
	f32* __restrict r_bv4 = p->bk4;
	f32* __restrict r_bv23 = p->bk23;
	f32* __restrict r_bv37 = p->bk37;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* bv4 = r_bv4 + (bi) * pgS0 * 4;
		f32* bv23 = r_bv23 + (bi) * pgS0 * 8;
		f32* bv37 = r_bv37 + (bi) * pgS0 * 8;

		// LOOP  3 [1 2] Block 8
		// SIMD 4x
		for (usize i = 0; i < 8; i += 4) {
			*(f32x4*)(&bv23[i]) = ((f32x4)(1.0f) / ((f32x4{bv4[0], bv4[1], bv4[0], bv4[1]} * *(f32x4*)(&p->c18[i])) * (f32x4)(p->v7))); // 9 Rate
			*(f32x4*)(&bv37[i]) = -pow((f32x4)(0.001f), (*(f32x4*)(&bv23[i]) + *(f32x4*)(&bv23[i]))); // 15 Rate
		}

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_bv4 = p->bk4;
	f32* __restrict r_bv23 = p->bk23;
	f32* __restrict r_bv37 = p->bk37;
		f32* bv4 = r_bv4 + (bi) * pgS0 * 4;
		f32* bv23 = r_bv23 + (bi) * pgS0 * 8;
		f32* bv37 = r_bv37 + (bi) * pgS0 * 8;

		// LOOP  3 [1 2] Block 8
		// SIMD 4x
		for (usize i = 0; i < 8; i += 4) {
			*(f32x4*)(&bv23[i]) = ((f32x4)(1.0f) / ((f32x4{bv4[0], bv4[1], bv4[0], bv4[1]} * *(f32x4*)(&p->c18[i])) * (f32x4)(p->v7))); // 9 Rate
			*(f32x4*)(&bv37[i]) = -pow((f32x4)(0.001f), (*(f32x4*)(&bv23[i]) + *(f32x4*)(&bv23[i]))); // 15 Rate
		}

	}
	if (pg1 == 2) {
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv6 = p->bk6;
	f32* __restrict r_bv10 = p->bk10;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 4;
		f32* bv6 = r_bv6 + (bi) * pgS1 * 8;
		f32* bv10 = r_bv10 + (bi) * pgS1 * 8;

		// LOOP  5 [2 4] Block 8
		for (usize i = 0; i < 8; ++i) {
			bv6[i] = (in1[i&1] * p->c5[i]); // 11 Rate
			bv10[i] = (bv6[i] < p->v9); // 18 Rate
		}

		}
	} else if (pg1 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv6 = p->bk6;
	f32* __restrict r_bv10 = p->bk10;
		f32* in1 = r_in1 + (bi) * 4;
		f32* bv6 = r_bv6 + (bi) * pgS1 * 8;
		f32* bv10 = r_bv10 + (bi) * pgS1 * 8;

		// LOOP  5 [2 4] Block 8
		for (usize i = 0; i < 8; ++i) {
			bv6[i] = (in1[i&1] * p->c5[i]); // 11 Rate
			bv10[i] = (bv6[i] < p->v9); // 18 Rate
		}

	}
	if (pg2 == 2) {
	f32* __restrict r_bv23 = p->bk23;
	f32* __restrict r_bv6 = p->bk6;
	f32* __restrict r_bv33 = p->bk33;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* bv23 = r_bv23 + (bi) * pgS0 * 8;
		f32* bv6 = r_bv6 + (bi) * pgS1 * 8;
		f32* bv33 = r_bv33 + (bi) * pgS2 * 8;

		// LOOP  6 [2 3 5] Block 8
		// SIMD 4x
		for (usize i = 0; i < 8; i += 4) {
			*(f32x4*)(&bv33[i]) = (((f32x4)(2.0f) * pow((f32x4)(0.001f), *(f32x4*)(&bv23[i]))) * cos(((min(*(f32x4*)(&bv6[i]), (f32x4)(p->v9)) * (f32x4)(6.2831855f)) * (f32x4)(p->v28)))); // 14 Rate
		}

		}
	} else if (pg2 == 1) {
		i32 bi = off;
	f32* __restrict r_bv23 = p->bk23;
	f32* __restrict r_bv6 = p->bk6;
	f32* __restrict r_bv33 = p->bk33;
		f32* bv23 = r_bv23 + (bi) * pgS0 * 8;
		f32* bv6 = r_bv6 + (bi) * pgS1 * 8;
		f32* bv33 = r_bv33 + (bi) * pgS2 * 8;

		// LOOP  6 [2 3 5] Block 8
		// SIMD 4x
		for (usize i = 0; i < 8; i += 4) {
			*(f32x4*)(&bv33[i]) = (((f32x4)(2.0f) * pow((f32x4)(0.001f), *(f32x4*)(&bv23[i]))) * cos(((min(*(f32x4*)(&bv6[i]), (f32x4)(p->v9)) * (f32x4)(6.2831855f)) * (f32x4)(p->v28)))); // 14 Rate
		}

	}
	{
	alignas(32) f32 l_d0[2][2]; std::memcpy(l_d0, p->d0, sizeof l_d0);
	u64 l_d0_wrpos = p->d0_wrpos;
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* __restrict r_bv15 = p->bk15;
	f32* __restrict r_v42 = p->bt42;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* bv15 = r_bv15 + (bi) * pgS0 * 4;
		f32* v42 = r_v42 + (bi) * 4;

		// LOOP  0 [1] Audio 2
		for (usize i = 0; i < 2; ++i) {
			f32 v16 = (r_in0[i][bi] * bv15[i]); // 6 FanOut
			v42[i] = (0.5f * (v16 - (l_d0_wrpos >= u64(2) ? l_d0[(l_d0_wrpos - u64(2)) & 1][i] : 0.0f))); // 8 Broadcast
			l_d0[l_d0_wrpos & 1][i] = v16; // 7
		}

		++l_d0_wrpos;
	}
	std::memcpy(p->d0, l_d0, sizeof l_d0);
	p->d0_wrpos = l_d0_wrpos;
	}
	{
	alignas(32) f32 l_d1[2][8]; std::memcpy(l_d1, p->d1, sizeof l_d1);
	u64 l_d1_wrpos = p->d1_wrpos;
	f32* __restrict r_bv37 = p->bk37;
	f32* __restrict r_bv10 = p->bk10;
	f32* __restrict r_bv33 = p->bk33;
	f32* __restrict r_v42 = p->bt42;
	f32* __restrict r_v52 = p->bt52;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* bv37 = r_bv37 + (bi) * pgS0 * 8;
		f32* bv10 = r_bv10 + (bi) * pgS1 * 8;
		f32* bv33 = r_bv33 + (bi) * pgS2 * 8;
		f32* v42 = r_v42 + (bi) * 4;
		f32* v52 = r_v52 + (bi) * 8;

		// LOOP  7 [0 3 5 6] Audio 8
		// SIMD 4x
		for (usize i = 0; i < 8; i += 4) {
			f32x4 v48 = ((f32x4{v42[0], v42[1], v42[0], v42[1]} + (*(f32x4*)(&bv33[i]) * (l_d1_wrpos >= u64(1) ? *(f32x4*)(&l_d1[(l_d1_wrpos - u64(1)) & 1][i]) : (f32x4)(0.0f)))) + (*(f32x4*)(&bv37[i]) * (l_d1_wrpos >= u64(2) ? *(f32x4*)(&l_d1[(l_d1_wrpos - u64(2)) & 1][i]) : (f32x4)(0.0f)))); // 16 FanOut
			*(f32x4*)(&l_d1[l_d1_wrpos & 1][i]) = v48; // 17 DelayWrite
			*(f32x4*)(&v52[i]) = ((v48 * *(f32x4*)(&p->c50[i])) * *(f32x4*)(&bv10[i])); // 19 Temp
		}

		++l_d1_wrpos;
	}
	std::memcpy(p->d1, l_d1, sizeof l_d1);
	p->d1_wrpos = l_d1_wrpos;
	}
	{
	f32* __restrict r_out0 = (f32*)p->outs[0].chans[0];
	f32* __restrict r_v52 = p->bt52;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* out0 = r_out0 + (bi) * 1;
		f32* v52 = r_v52 + (bi) * 8;

		// LOOP  8 [7] Audio 1
		f32 v53 = reduce_rows<8, 1>(0, v52, [](f32 z, f32 x){ return (z + x); }); // 20 SeparateLoop
		out0[0] = v53; // 21 Sink outlet

	}
	}
	u_ringBank_v1_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_ringBank_v1_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_ringBank_v1_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_ringBank_v1_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_ringBank_v1_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_ringBank_v1_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_ringBank_v1_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_ringBank_v1_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_ringBank_v1";
	def.funs = u_ringBank_v1_funs;
	def.num_ins = 3;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"exc", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"freq", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 20000.0, 440.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"decayTime", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {-30.0, 30.0, 2.5, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_ringBank_1

// ---- the general body: any other arguments
namespace tzplv_u_ringBank_g {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_ringBank_g_funs;

typedef struct u_ringBank_g {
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
	f32 c18[8];
	f32 c5[8];
	f32 c50[8];

	// ports: block buffers (maxBlock rows, interleaved)
	f32* bin0;
	f32* bin1;
	f32* bin2;

	// instance variables
	f32 v7;
	f32 v9;
	f32 v28;

	// block buffers (maxBlock rows)
	f32* bk4;
	f32* bk15;
	f32* bk23;
	f32* bk37;
	f32* bk6;
	f32* bk10;
	f32* bk33;
	f32* bt42;
	f32* bt52;

	// delays
	f32* d0; // [2][chans]
	f32* d1; // [2][lcm(8, chans)]

	u64 d0_wrpos;
	u64 d0_mask;
	u64 d1_wrpos;
	u64 d1_mask;
	// parameter groups: cached source versions
	u32* pgv2;
	u32* pgv1;
	u8 pg_first;

	// sizes that depend on the arguments, and each rounded up to 4
	i32 nd0, nd0p; // chans
	i32 nd1, nd1p; // lcm(8, chans)
	int* bm0; // chans -> lcm(8, chans)

} u_ringBank_g;

static void u_ringBank_g_release(u_ringBank_g* p) {
	free(p->bin0);
	free(p->bin1);
	free(p->bin2);
	free(p->bk4);
	free(p->bk15);
	free(p->bk23);
	free(p->bk37);
	free(p->bk6);
	free(p->bk10);
	free(p->bk33);
	free(p->bt42);
	free(p->bt52);
	free(p->d0);
	free(p->d1);
	free(p->pgv2);
	free(p->pgv1);
	free(p->bm0);
	free(p);
}

u_ringBank_g* u_ringBank_g_allocArgs(int32_t maxBlock, const int64_t* a) {
	u_ringBank_g* p = (u_ringBank_g*)calloc(1, sizeof(u_ringBank_g));
	if (!p) return nullptr;
	p->funs = u_ringBank_g_funs;
	p->nd0 = (i32)(a[0]); p->nd0p = (p->nd0 + 3) & ~3; // chans
	p->nd1 = (i32)(dim_lcm(8, a[0])); p->nd1p = (p->nd1 + 3) & ~3; // lcm(8, chans)
	if (maxBlock < 1) maxBlock = 1;
	bool ok = true;
	ok &= (p->bin0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin1 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin2 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk4 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk15 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk23 = (f32*)calloc((size_t)maxBlock * p->nd1p, sizeof(f32))) != nullptr;
	ok &= (p->bk37 = (f32*)calloc((size_t)maxBlock * p->nd1p, sizeof(f32))) != nullptr;
	ok &= (p->bk6 = (f32*)calloc((size_t)maxBlock * p->nd1p, sizeof(f32))) != nullptr;
	ok &= (p->bk10 = (f32*)calloc((size_t)maxBlock * p->nd1p, sizeof(f32))) != nullptr;
	ok &= (p->bk33 = (f32*)calloc((size_t)maxBlock * p->nd1p, sizeof(f32))) != nullptr;
	ok &= (p->bt42 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bt52 = (f32*)calloc((size_t)maxBlock * p->nd1p, sizeof(f32))) != nullptr;
	ok &= (p->d0 = (decltype(p->d0))voice_calloc((size_t)((size_t)2 * p->nd0p), sizeof(*p->d0))) != nullptr;
	ok &= (p->d1 = (decltype(p->d1))voice_calloc((size_t)((size_t)2 * p->nd1p), sizeof(*p->d1))) != nullptr;
	ok &= (p->pgv2 = (decltype(p->pgv2))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv2))) != nullptr;
	ok &= (p->pgv1 = (decltype(p->pgv1))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv1))) != nullptr;
	ok &= (p->bm0 = (decltype(p->bm0))voice_calloc((size_t)(p->nd1p), sizeof(*p->bm0))) != nullptr;
	if (!ok) { u_ringBank_g_release(p); return nullptr; }
	{ const int sd[4] = {1, 1, 1, p->nd0}; const int dd[4] = {1, 1, 1, p->nd1}; broadcast_map(p->bm0, sd, dd, p->nd1); }
	return p;
}

u_ringBank_g* u_ringBank_g_alloc(int32_t maxBlock) {
	const int64_t a[1] = {1};
	return u_ringBank_g_allocArgs(maxBlock, a);
}

tzpl_SErr u_ringBank_g_free(u_ringBank_g* p) {
	tzpl_SErr u_ringBank_g_uninit(u_ringBank_g* p);
	u_ringBank_g_uninit(p);
	u_ringBank_g_release(p);
	return tzpl_errNone;
}

static inline void u_ringBank_g_gather(u_ringBank_g* p, i32 from, i32 count) {
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, from, count, p->bin0);
	tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd0, p->nd0p, from, count, p->bin1);
	tzpl::dsp::portToBlock((f32* const*)p->ins[2].chans, p->nd0, p->nd0p, from, count, p->bin2);
}

static inline void u_ringBank_g_scatter(u_ringBank_g* p, i32 from, i32 count) {
}

tzpl_SErr u_ringBank_g_init(u_ringBank_g* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in0 = p->bin0; (void)in0;
	f32* in1 = p->bin1; (void)in1;
	f32* in2 = p->bin2; (void)in2;
	static f32 k18[8] = {1.0f, 0.78f, 0.62f, 0.5f, 0.42f, 0.36f, 0.31f, 0.27f};
	memcpy(p->c18, k18, 8 * sizeof(f32));
	static f32 k5[8] = {1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 7.0f, 8.0f};
	memcpy(p->c5, k5, 8 * sizeof(f32));
	static f32 k50[8] = {1.0f, 0.62f, 0.45f, 0.35f, 0.28f, 0.22f, 0.18f, 0.15f};
	memcpy(p->c50, k50, 8 * sizeof(f32));

	// LOOP  2 [] Init 1
	p->v7 = (f32)(p->fs); // 4 Rate
	p->v9 = (0.45f * p->v7); // 12 Rate
	p->v28 = (f32)(p->sd); // 13 Rate

	p->d0_wrpos = 0;
	p->d0_mask = 1;
	p->d1_wrpos = 0;
	p->d1_mask = 1;
	memset(p->pgv2, 0xff, sizeof(u32) * (size_t)p->nd0);
	memset(p->pgv1, 0xff, sizeof(u32) * (size_t)p->nd0);
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_ringBank_g_uninit(u_ringBank_g* p) {
	return tzpl_errNone;
}

tzpl_SErr u_ringBank_g_reset(u_ringBank_g* p) {
	u_ringBank_g_uninit(p);
	u_ringBank_g_init(p);
	return tzpl_errNone;
}

void u_ringBank_g_process(u_ringBank_g* p, i32 off, i32 n) {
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
	u8 pgd1 = 0;
	for (int c = 0; c < p->nd0; ++c) {
		bool k = p->ins[1].isConst[c];
		u32 v = p->ins[1].version[c];
		u8 d = !k ? 2 : (v != p->pgv1[c] ? 1 : 0);
		if (d > pgd1) pgd1 = d;
		p->pgv1[c] = k ? v : 0xffffffffu;
	}
	u8 pg0 = std::max<u8>({p->pg_first, pgd2});
	u8 pg1 = std::max<u8>({p->pg_first, pgd1});
	u8 pg2 = std::max<u8>({p->pg_first, pgd2, pgd1});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	i32 pgS2 = pg2 == 2;
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, off, n, p->bin0);
	if (p->pg_first || pgd1) tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd0, p->nd0p, off, n, p->bin1);
	if (p->pg_first || pgd2) tzpl::dsp::portToBlock((f32* const*)p->ins[2].chans, p->nd0, p->nd0p, off, n, p->bin2);
	if (pg0 == 2) {
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_bv4 = p->bk4;
	f32* __restrict r_bv15 = p->bk15;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in2 = r_in2 + (bi) * p->nd0p;
		f32* bv4 = r_bv4 + (bi) * pgS0 * p->nd0p;
		f32* bv15 = r_bv15 + (bi) * pgS0 * p->nd0p;

		// LOOP  1 [2] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv4[i]) = max(*(f32x4*)(&in2[i]), (f32x4)(0.05f)); // 3 Rate
			*(f32x4*)(&bv15[i]) = ((f32x4)(3.0f) / sqrt((*(f32x4*)(&bv4[i]) * (f32x4)(p->v7)))); // 5 Rate
		}

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_bv4 = p->bk4;
	f32* __restrict r_bv15 = p->bk15;
		f32* in2 = r_in2 + (bi) * p->nd0p;
		f32* bv4 = r_bv4 + (bi) * pgS0 * p->nd0p;
		f32* bv15 = r_bv15 + (bi) * pgS0 * p->nd0p;

		// LOOP  1 [2] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv4[i]) = max(*(f32x4*)(&in2[i]), (f32x4)(0.05f)); // 3 Rate
			*(f32x4*)(&bv15[i]) = ((f32x4)(3.0f) / sqrt((*(f32x4*)(&bv4[i]) * (f32x4)(p->v7)))); // 5 Rate
		}

	}
	if (pg0 == 2) {
	f32* __restrict r_bv4 = p->bk4;
	f32* __restrict r_bv23 = p->bk23;
	f32* __restrict r_bv37 = p->bk37;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* bv4 = r_bv4 + (bi) * pgS0 * p->nd0p;
		f32* bv23 = r_bv23 + (bi) * pgS0 * p->nd1p;
		f32* bv37 = r_bv37 + (bi) * pgS0 * p->nd1p;

		// LOOP  3 [1 2] Block lcm(8, chans)
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd1p; i += 4) {
			*(f32x4*)(&bv23[i]) = ((f32x4)(1.0f) / ((f32x4{bv4[p->bm0[i]], bv4[p->bm0[i + 1]], bv4[p->bm0[i + 2]], bv4[p->bm0[i + 3]]} * f32x4{p->c18[(i) % 8], p->c18[(i + 1) % 8], p->c18[(i + 2) % 8], p->c18[(i + 3) % 8]}) * (f32x4)(p->v7))); // 9 Rate
			*(f32x4*)(&bv37[i]) = -pow((f32x4)(0.001f), (*(f32x4*)(&bv23[i]) + *(f32x4*)(&bv23[i]))); // 15 Rate
		}

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_bv4 = p->bk4;
	f32* __restrict r_bv23 = p->bk23;
	f32* __restrict r_bv37 = p->bk37;
		f32* bv4 = r_bv4 + (bi) * pgS0 * p->nd0p;
		f32* bv23 = r_bv23 + (bi) * pgS0 * p->nd1p;
		f32* bv37 = r_bv37 + (bi) * pgS0 * p->nd1p;

		// LOOP  3 [1 2] Block lcm(8, chans)
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd1p; i += 4) {
			*(f32x4*)(&bv23[i]) = ((f32x4)(1.0f) / ((f32x4{bv4[p->bm0[i]], bv4[p->bm0[i + 1]], bv4[p->bm0[i + 2]], bv4[p->bm0[i + 3]]} * f32x4{p->c18[(i) % 8], p->c18[(i + 1) % 8], p->c18[(i + 2) % 8], p->c18[(i + 3) % 8]}) * (f32x4)(p->v7))); // 9 Rate
			*(f32x4*)(&bv37[i]) = -pow((f32x4)(0.001f), (*(f32x4*)(&bv23[i]) + *(f32x4*)(&bv23[i]))); // 15 Rate
		}

	}
	if (pg1 == 2) {
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv6 = p->bk6;
	f32* __restrict r_bv10 = p->bk10;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * p->nd0p;
		f32* bv6 = r_bv6 + (bi) * pgS1 * p->nd1p;
		f32* bv10 = r_bv10 + (bi) * pgS1 * p->nd1p;

		// LOOP  5 [2 4] Block lcm(8, chans)
		for (usize i = 0; i < (usize)p->nd1; ++i) {
			bv6[i] = (in1[p->bm0[i]] * p->c5[(i) % 8]); // 11 Rate
			bv10[i] = (bv6[i] < p->v9); // 18 Rate
		}

		}
	} else if (pg1 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv6 = p->bk6;
	f32* __restrict r_bv10 = p->bk10;
		f32* in1 = r_in1 + (bi) * p->nd0p;
		f32* bv6 = r_bv6 + (bi) * pgS1 * p->nd1p;
		f32* bv10 = r_bv10 + (bi) * pgS1 * p->nd1p;

		// LOOP  5 [2 4] Block lcm(8, chans)
		for (usize i = 0; i < (usize)p->nd1; ++i) {
			bv6[i] = (in1[p->bm0[i]] * p->c5[(i) % 8]); // 11 Rate
			bv10[i] = (bv6[i] < p->v9); // 18 Rate
		}

	}
	if (pg2 == 2) {
	f32* __restrict r_bv23 = p->bk23;
	f32* __restrict r_bv6 = p->bk6;
	f32* __restrict r_bv33 = p->bk33;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* bv23 = r_bv23 + (bi) * pgS0 * p->nd1p;
		f32* bv6 = r_bv6 + (bi) * pgS1 * p->nd1p;
		f32* bv33 = r_bv33 + (bi) * pgS2 * p->nd1p;

		// LOOP  6 [2 3 5] Block lcm(8, chans)
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd1p; i += 4) {
			*(f32x4*)(&bv33[i]) = (((f32x4)(2.0f) * pow((f32x4)(0.001f), *(f32x4*)(&bv23[i]))) * cos(((min(*(f32x4*)(&bv6[i]), (f32x4)(p->v9)) * (f32x4)(6.2831855f)) * (f32x4)(p->v28)))); // 14 Rate
		}

		}
	} else if (pg2 == 1) {
		i32 bi = off;
	f32* __restrict r_bv23 = p->bk23;
	f32* __restrict r_bv6 = p->bk6;
	f32* __restrict r_bv33 = p->bk33;
		f32* bv23 = r_bv23 + (bi) * pgS0 * p->nd1p;
		f32* bv6 = r_bv6 + (bi) * pgS1 * p->nd1p;
		f32* bv33 = r_bv33 + (bi) * pgS2 * p->nd1p;

		// LOOP  6 [2 3 5] Block lcm(8, chans)
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd1p; i += 4) {
			*(f32x4*)(&bv33[i]) = (((f32x4)(2.0f) * pow((f32x4)(0.001f), *(f32x4*)(&bv23[i]))) * cos(((min(*(f32x4*)(&bv6[i]), (f32x4)(p->v9)) * (f32x4)(6.2831855f)) * (f32x4)(p->v28)))); // 14 Rate
		}

	}
	{
	f32* __restrict r_in0 = p->bin0;
	f32* __restrict r_bv15 = p->bk15;
	f32* __restrict r_v42 = p->bt42;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * p->nd0p;
		f32* bv15 = r_bv15 + (bi) * pgS0 * p->nd0p;
		f32* v42 = r_v42 + (bi) * p->nd0p;

		// LOOP  0 [1] Audio chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			f32x4 v16 = (*(f32x4*)(&in0[i]) * *(f32x4*)(&bv15[i])); // 6 FanOut
			*(f32x4*)(&v42[i]) = ((f32x4)(0.5f) * (v16 - (p->d0_wrpos >= u64(2) ? *(f32x4*)(&p->d0[((p->d0_wrpos - u64(2)) & 1) * p->nd0p + i]) : (f32x4)(0.0f)))); // 8 Broadcast
			*(f32x4*)(&p->d0[(p->d0_wrpos & 1) * p->nd0p + i]) = v16; // 7 DelayWrite
		}

		++p->d0_wrpos;
	}
	}
	{
	f32* __restrict r_bv37 = p->bk37;
	f32* __restrict r_bv10 = p->bk10;
	f32* __restrict r_bv33 = p->bk33;
	f32* __restrict r_v42 = p->bt42;
	f32* __restrict r_v52 = p->bt52;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* bv37 = r_bv37 + (bi) * pgS0 * p->nd1p;
		f32* bv10 = r_bv10 + (bi) * pgS1 * p->nd1p;
		f32* bv33 = r_bv33 + (bi) * pgS2 * p->nd1p;
		f32* v42 = r_v42 + (bi) * p->nd0p;
		f32* v52 = r_v52 + (bi) * p->nd1p;

		// LOOP  7 [0 3 5 6] Audio lcm(8, chans)
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd1p; i += 4) {
			f32x4 v48 = ((f32x4{v42[p->bm0[i]], v42[p->bm0[i + 1]], v42[p->bm0[i + 2]], v42[p->bm0[i + 3]]} + (*(f32x4*)(&bv33[i]) * (p->d1_wrpos >= u64(1) ? *(f32x4*)(&p->d1[((p->d1_wrpos - u64(1)) & 1) * p->nd1p + i]) : (f32x4)(0.0f)))) + (*(f32x4*)(&bv37[i]) * (p->d1_wrpos >= u64(2) ? *(f32x4*)(&p->d1[((p->d1_wrpos - u64(2)) & 1) * p->nd1p + i]) : (f32x4)(0.0f)))); // 16 FanOut
			*(f32x4*)(&p->d1[(p->d1_wrpos & 1) * p->nd1p + i]) = v48; // 17 DelayWrite
			*(f32x4*)(&v52[i]) = ((v48 * f32x4{p->c50[(i) % 8], p->c50[(i + 1) % 8], p->c50[(i + 2) % 8], p->c50[(i + 3) % 8]}) * *(f32x4*)(&bv10[i])); // 19 Temp
		}

		++p->d1_wrpos;
	}
	}
	{
	f32* __restrict r_out0 = (f32*)p->outs[0].chans[0];
	f32* __restrict r_v52 = p->bt52;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* out0 = r_out0 + (bi) * 1;
		f32* v52 = r_v52 + (bi) * p->nd1p;

		// LOOP  8 [7] Audio 1
		f32 v53 = [&]{ f32 z = v52[0]; for (usize _k53 = 1; _k53 < (usize)p->nd1; ++_k53) { z = (z + v52[(0 + _k53)]); } return z; }(); // 20 SeparateLoop
		out0[0] = v53; // 21 Sink outlet

	}
	}
	u_ringBank_g_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_ringBank_g_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_ringBank_g_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_ringBank_g_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_ringBank_g_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_ringBank_g_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_ringBank_g_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_ringBank_g_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_ringBank_g";
	def.funs = u_ringBank_g_funs;
	def.num_ins = 3;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"exc", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"freq", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 20000.0, 440.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"decayTime", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {-30.0, 30.0, 2.5, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}


static tzpl_SErr u_ringBank_g_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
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
	outs[0].dims[0] = (uint32_t)(1);
	outs[0].dims[1] = (uint32_t)(1);
	outs[0].dims[2] = (uint32_t)(1);
	outs[0].dims[3] = (uint32_t)(1);
	outs[0].rank = 0;
	return tzpl_errNone;
}

tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = { {"chans", 1} };
	tzpl_ArgDefList list = {1, args, u_ringBank_g_shapes, (tzpl_SynthData* (*)(int32_t, const int64_t*))u_ringBank_g_allocArgs};
	return list;
}



} // namespace tzplv_u_ringBank_g

namespace {
struct u_ringBank_Variants {
	tzpl_SynthDef defs[2];
	u_ringBank_Variants() {
		defs[0] = tzplv_u_ringBank_0::load();
		defs[1] = tzplv_u_ringBank_1::load();
	}
};
u_ringBank_Variants const& u_ringBank_variants() { static u_ringBank_Variants v; return v; }
const int64_t u_ringBank_variantArgs[2][1] = {
	{1},
	{2},
};
int u_ringBank_findVariant(const int64_t* a) {
	for (int k = 0; k < 2; ++k) {
		bool same = true;
		for (int i = 0; i < 1; ++i) same = same && a[i] == u_ringBank_variantArgs[k][i];
		if (same) return k;
	}
	return -1;
}
} // namespace

static tzpl_SErr u_ringBank_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
	return tzplv_u_ringBank_g::loadArgDefs().shapes(a, ins, outs);
}

static tzpl_SynthData* u_ringBank_allocArgs(int32_t maxBlock, const int64_t* a) {
	int k = u_ringBank_findVariant(a);
	if (k < 0) return tzplv_u_ringBank_g::loadArgDefs().alloc(maxBlock, a);
	tzpl_SynthDef const& d = u_ringBank_variants().defs[k];
	tzpl_SynthData* p = d.funs.alloc(maxBlock);
	if (p) p->funs = d.funs;
	return p;
}

static tzpl_SynthDef load() {
	tzpl_SynthDef def = u_ringBank_variants().defs[0];
	def.name = "u_ringBank";
	return def;
}

static tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = {
		{"chans", 1},
	};
	tzpl_ArgDefList list = {1, args, u_ringBank_shapes, u_ringBank_allocArgs};
	return list;
}

extern "C" const tzpl_StaticPlugin tzplp_u_ringBank = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	loadArgDefs,
};
