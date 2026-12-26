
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

// ---- variant 0: u_sympathetic(1)
namespace tzplv_u_sympathetic_0 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_sympathetic_v0_funs;

typedef struct u_sympathetic_v0 {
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
	f32 c5[8];

	// instance variables
	f32 v11;
	f32 v17;

	// block buffers (maxBlock rows)
	f32* bk7;
	f32* bk8;
	f32* bk20;
	f32* bk34;

	// delays
	f32 *d0[8];
	f32 d1[8];

	u64 d0_wrpos;
	u64 d0_mask;
	u64 d1_mask;
	// parameter groups: cached source versions
	u32 pgv1[1];
	u32 pgv3[1];
	u32 pgv2[1];
	u32 pgv4[1];
	u8 pg_first;

} u_sympathetic_v0;

u_sympathetic_v0* u_sympathetic_v0_alloc(int32_t maxBlock) {
	u_sympathetic_v0* p = (u_sympathetic_v0*)calloc(1, sizeof(u_sympathetic_v0));
	p->funs = u_sympathetic_v0_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bk7 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk8 = (f32*)calloc((size_t)maxBlock * 8, sizeof(f32));
	p->bk20 = (f32*)calloc((size_t)maxBlock * 8, sizeof(f32));
	p->bk34 = (f32*)calloc((size_t)maxBlock * 8, sizeof(f32));
	return p;
}

tzpl_SErr u_sympathetic_v0_free(u_sympathetic_v0* p) {
	tzpl_SErr u_sympathetic_v0_uninit(u_sympathetic_v0* p);
	u_sympathetic_v0_uninit(p);
	free(p->bk7);
	free(p->bk8);
	free(p->bk20);
	free(p->bk34);
	free(p);
	return tzpl_errNone;
}

static inline void u_sympathetic_v0_gather(u_sympathetic_v0* p, i32 from, i32 count) {
}

static inline void u_sympathetic_v0_scatter(u_sympathetic_v0* p, i32 from, i32 count) {
}

tzpl_SErr u_sympathetic_v0_init(u_sympathetic_v0* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z0[1] = {}; f32* in0 = z0; (void)in0;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;
	static f32 z2[1] = {}; f32* in2 = z2; (void)in2;
	static f32 z3[1] = {}; f32* in3 = z3; (void)in3;
	static f32 z4[1] = {}; f32* in4 = z4; (void)in4;
	static f32 k5[8] = {1.0f, 1.125f, 1.25f, 1.3333333f, 1.5f, 1.6666667f, 1.875f, 2.0f};
	memcpy(p->c5, k5, 8 * sizeof(f32));

	// LOOP  0 [] Init 1
	p->v11 = (f32)(p->fs); // 1 Rate
	p->v17 = (0.06f * p->v11); // 5 Rate

	p->d0_wrpos = 0;
	u64 d0_size = nextPowerOfTwo(4+u64(ceil(((0.06f * (f32)(p->fs)) + 4.0f)))+u64(p->maxBlock));
	p->d0_mask = d0_size - 1;
	p->d0[0] = (f32*)calloc(d0_size, sizeof(f32));
	p->d0[1] = (f32*)calloc(d0_size, sizeof(f32));
	p->d0[2] = (f32*)calloc(d0_size, sizeof(f32));
	p->d0[3] = (f32*)calloc(d0_size, sizeof(f32));
	p->d0[4] = (f32*)calloc(d0_size, sizeof(f32));
	p->d0[5] = (f32*)calloc(d0_size, sizeof(f32));
	p->d0[6] = (f32*)calloc(d0_size, sizeof(f32));
	p->d0[7] = (f32*)calloc(d0_size, sizeof(f32));
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	memset(p->pgv3, 0xff, sizeof(p->pgv3));
	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	memset(p->pgv4, 0xff, sizeof(p->pgv4));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_sympathetic_v0_uninit(u_sympathetic_v0* p) {
	free(p->d0[0]); p->d0[0] = nullptr;
	free(p->d0[1]); p->d0[1] = nullptr;
	free(p->d0[2]); p->d0[2] = nullptr;
	free(p->d0[3]); p->d0[3] = nullptr;
	free(p->d0[4]); p->d0[4] = nullptr;
	free(p->d0[5]); p->d0[5] = nullptr;
	free(p->d0[6]); p->d0[6] = nullptr;
	free(p->d0[7]); p->d0[7] = nullptr;
	return tzpl_errNone;
}

tzpl_SErr u_sympathetic_v0_reset(u_sympathetic_v0* p) {
	u_sympathetic_v0_uninit(p);
	u_sympathetic_v0_init(p);
	return tzpl_errNone;
}

void u_sympathetic_v0_process(u_sympathetic_v0* p, i32 off, i32 n) {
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
	u8 pgd3 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[3].isConst[c];
		u32 v = p->ins[3].version[c];
		u8 d = !k ? 2 : (v != p->pgv3[c] ? 1 : 0);
		if (d > pgd3) pgd3 = d;
		p->pgv3[c] = k ? v : 0xffffffffu;
	}
	u8 pgd2 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[2].isConst[c];
		u32 v = p->ins[2].version[c];
		u8 d = !k ? 2 : (v != p->pgv2[c] ? 1 : 0);
		if (d > pgd2) pgd2 = d;
		p->pgv2[c] = k ? v : 0xffffffffu;
	}
	u8 pgd4 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[4].isConst[c];
		u32 v = p->ins[4].version[c];
		u8 d = !k ? 2 : (v != p->pgv4[c] ? 1 : 0);
		if (d > pgd4) pgd4 = d;
		p->pgv4[c] = k ? v : 0xffffffffu;
	}
	u8 pg0 = std::max<u8>({p->pg_first, pgd1});
	u8 pg1 = std::max<u8>({p->pg_first, pgd3});
	u8 pg2 = std::max<u8>({p->pg_first, pgd2});
	u8 pg3 = std::max<u8>({p->pg_first, pgd2, pgd1});
	u8 pg4 = std::max<u8>({p->pg_first, pgd4});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	i32 pgS2 = pg2 == 2;
	i32 pgS3 = pg3 == 2;
	i32 pgS4 = pg4 == 2;
	if (pg0 == 2) {
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv7 = p->bk7;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv7 = r_bv7[(bi) * pgS0];

		// LOOP  1 [] Block 1
		bv7 = std::max(in1[0], 20.0f); // 3 Rate

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv7 = p->bk7;
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv7 = r_bv7[(bi) * pgS0];

		// LOOP  1 [] Block 1
		bv7 = std::max(in1[0], 20.0f); // 3 Rate

	}
	if (pg0 == 2) {
	f32* __restrict r_bv7 = p->bk7;
	f32* __restrict r_bv8 = p->bk8;
	f32* __restrict r_bv20 = p->bk20;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32& bv7 = r_bv7[(bi) * pgS0];
		f32* bv8 = r_bv8 + (bi) * pgS0 * 8;
		f32* bv20 = r_bv20 + (bi) * pgS0 * 8;

		// LOOP  2 [0 1] Block 8
		// SIMD 4x
		for (usize i = 0; i < 8; i += 4) {
			*(f32x4*)(&bv8[i]) = ((f32x4)(bv7) * *(f32x4*)(&p->c5[i])); // 4 Rate
			*(f32x4*)(&bv20[i]) = min(max(((f32x4)(p->v11) / *(f32x4*)(&bv8[i])), (f32x4)(2.0f)), (f32x4)(p->v17)); // 6 Rate
		}

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_bv7 = p->bk7;
	f32* __restrict r_bv8 = p->bk8;
	f32* __restrict r_bv20 = p->bk20;
		f32& bv7 = r_bv7[(bi) * pgS0];
		f32* bv8 = r_bv8 + (bi) * pgS0 * 8;
		f32* bv20 = r_bv20 + (bi) * pgS0 * 8;

		// LOOP  2 [0 1] Block 8
		// SIMD 4x
		for (usize i = 0; i < 8; i += 4) {
			*(f32x4*)(&bv8[i]) = ((f32x4)(bv7) * *(f32x4*)(&p->c5[i])); // 4 Rate
			*(f32x4*)(&bv20[i]) = min(max(((f32x4)(p->v11) / *(f32x4*)(&bv8[i])), (f32x4)(2.0f)), (f32x4)(p->v17)); // 6 Rate
		}

	}
	if (pg3 == 2) {
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_bv8 = p->bk8;
	f32* __restrict r_bv34 = p->bk34;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in2 = r_in2 + (bi) * 1;
		f32* bv8 = r_bv8 + (bi) * pgS0 * 8;
		f32* bv34 = r_bv34 + (bi) * pgS3 * 8;

		// LOOP  7 [2 6] Block 8
		// SIMD 4x
		for (usize i = 0; i < 8; i += 4) {
			*(f32x4*)(&bv34[i]) = pow((f32x4)(0.001f), ((f32x4)(1.0f) / ((f32x4)(in2[0]) * *(f32x4*)(&bv8[i])))); // 14 Rate
		}

		}
	} else if (pg3 == 1) {
		i32 bi = off;
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_bv8 = p->bk8;
	f32* __restrict r_bv34 = p->bk34;
		f32* in2 = r_in2 + (bi) * 1;
		f32* bv8 = r_bv8 + (bi) * pgS0 * 8;
		f32* bv34 = r_bv34 + (bi) * pgS3 * 8;

		// LOOP  7 [2 6] Block 8
		// SIMD 4x
		for (usize i = 0; i < 8; i += 4) {
			*(f32x4*)(&bv34[i]) = pow((f32x4)(0.001f), ((f32x4)(1.0f) / ((f32x4)(in2[0]) * *(f32x4*)(&bv8[i])))); // 14 Rate
		}

	}
	{
	alignas(32) f32 l_d1[8]; std::memcpy(l_d1, p->d1, sizeof l_d1);
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_in3 = (f32*)p->ins[3].chans[0];
	f32* __restrict r_in4 = (f32*)p->ins[4].chans[0];
	f32* __restrict r_out0 = (f32*)p->outs[0].chans[0];
	f32* __restrict r_bv20 = p->bk20;
	f32* __restrict r_bv34 = p->bk34;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32* in3 = r_in3 + (bi) * 1;
		f32* in4 = r_in4 + (bi) * 1;
		f32* out0 = r_out0 + (bi) * 1;
		f32* bv20 = r_bv20 + (bi) * pgS0 * 8;
		f32* bv34 = r_bv34 + (bi) * pgS3 * 8;

		// LOOP  3 [2 4] Audio 8
	f32 v27[8];
	f32 v38[8];

		// SIMD 4x
		for (usize i = 0; i < 8; i += 4) {
			*(f32x4*)(&v27[i]) = [&]() -> f32x4 { auto _off = *(f32x4*)(&bv20[i]); _off[0] = tzpl_delay_time(_off[0]); u64 _di0 = u64(_off[0]); _off[1] = tzpl_delay_time(_off[1]); u64 _di1 = u64(_off[1]); _off[2] = tzpl_delay_time(_off[2]); u64 _di2 = u64(_off[2]); _off[3] = tzpl_delay_time(_off[3]); u64 _di3 = u64(_off[3]); f32x4 _s0 = f32x4{p->d0[i][(p->d0_wrpos - _di0) & p->d0_mask], p->d0[(i + 1)][(p->d0_wrpos - _di1) & p->d0_mask], p->d0[(i + 2)][(p->d0_wrpos - _di2) & p->d0_mask], p->d0[(i + 3)][(p->d0_wrpos - _di3) & p->d0_mask]}; f32x4 _s1 = f32x4{p->d0[i][(p->d0_wrpos - _di0 - 1) & p->d0_mask], p->d0[(i + 1)][(p->d0_wrpos - _di1 - 1) & p->d0_mask], p->d0[(i + 2)][(p->d0_wrpos - _di2 - 1) & p->d0_mask], p->d0[(i + 3)][(p->d0_wrpos - _di3 - 1) & p->d0_mask]}; f32x4 _frac = _off - trunc(_off); f32x4 _r = tzpl_interp_linear(_s0, _s1, _frac); if (p->d0_wrpos < _di0 + 1) _r[0] = 0; if (p->d0_wrpos < _di1 + 1) _r[1] = 0; if (p->d0_wrpos < _di2 + 1) _r[2] = 0; if (p->d0_wrpos < _di3 + 1) _r[3] = 0; return _r; }(); // 7 Temp
			*(f32x4*)(&v38[i]) = (*(f32x4*)(&v27[i]) + ((f32x4)(in3[0]) * (*(f32x4*)(&l_d1[i]) - *(f32x4*)(&v27[i])))); // 10 FanOut
			*(f32x4*)(&l_d1[i]) = *(f32x4*)(&v38[i]); // 11 DelayWrite
		}


		// LOOP  5 [3 9] Audio 1
		f32 v43 = reduce_rows<8, 1>(0, v27, [](f32 z, f32 x){ return (z + x); }); // 17 SeparateLoop
		out0[0] = (in0[0] + (in4[0] * ((v43 * 0.35f) - in0[0]))); // 18 Sink outlet


		// LOOP  8 [3 5 7] Audio 8
		// SIMD 4x
		for (usize i = 0; i < 8; i += 4) {
			f32x4 _dw0 = ((f32x4)(in0[0]) + (*(f32x4*)(&bv34[i]) * *(f32x4*)(&v38[i]))); // 15 DelayWrite
			p->d0[i][p->d0_wrpos & p->d0_mask] = _dw0[0];
			p->d0[(i + 1)][p->d0_wrpos & p->d0_mask] = _dw0[1];
			p->d0[(i + 2)][p->d0_wrpos & p->d0_mask] = _dw0[2];
			p->d0[(i + 3)][p->d0_wrpos & p->d0_mask] = _dw0[3];
		}

		++p->d0_wrpos;
	}
	std::memcpy(p->d1, l_d1, sizeof l_d1);
	}
	u_sympathetic_v0_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_sympathetic_v0_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_sympathetic_v0_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_sympathetic_v0_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_sympathetic_v0_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_sympathetic_v0_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_sympathetic_v0_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_sympathetic_v0_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_sympathetic_v0";
	def.funs = u_sympathetic_v0_funs;
	def.num_ins = 5;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"root", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 20000.0, 110.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"decayTime", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {-30.0, 30.0, 4.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"damp", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.6, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"m", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.25, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_sympathetic_0

// ---- variant 1: u_sympathetic(2)
namespace tzplv_u_sympathetic_1 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_sympathetic_v1_funs;

typedef struct u_sympathetic_v1 {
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
	f32 c5[8];

	// ports: block buffers (maxBlock rows, interleaved)
	f32* bin1;
	f32* bin2;

	// instance variables
	f32 v11;
	f32 v17;

	// block buffers (maxBlock rows)
	f32* bk7;
	f32* bk8;
	f32* bk20;
	f32* bk34;
	f32* bt27;

	// delays
	f32 *d0[8];
	f32 d1[8];

	u64 d0_wrpos;
	u64 d0_mask;
	u64 d1_mask;
	// parameter groups: cached source versions
	u32 pgv1[2];
	u32 pgv3[2];
	u32 pgv2[2];
	u32 pgv4[2];
	u8 pg_first;

} u_sympathetic_v1;

u_sympathetic_v1* u_sympathetic_v1_alloc(int32_t maxBlock) {
	u_sympathetic_v1* p = (u_sympathetic_v1*)calloc(1, sizeof(u_sympathetic_v1));
	p->funs = u_sympathetic_v1_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bin1 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bin2 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk7 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk8 = (f32*)calloc((size_t)maxBlock * 8, sizeof(f32));
	p->bk20 = (f32*)calloc((size_t)maxBlock * 8, sizeof(f32));
	p->bk34 = (f32*)calloc((size_t)maxBlock * 8, sizeof(f32));
	p->bt27 = (f32*)calloc((size_t)maxBlock * 8, sizeof(f32));
	return p;
}

tzpl_SErr u_sympathetic_v1_free(u_sympathetic_v1* p) {
	tzpl_SErr u_sympathetic_v1_uninit(u_sympathetic_v1* p);
	u_sympathetic_v1_uninit(p);
	free(p->bin1);
	free(p->bin2);
	free(p->bk7);
	free(p->bk8);
	free(p->bk20);
	free(p->bk34);
	free(p->bt27);
	free(p);
	return tzpl_errNone;
}

static inline void u_sympathetic_v1_gather(u_sympathetic_v1* p, i32 from, i32 count) {
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[1].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin1[i * 4 + c] = src[i];
	}
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[2].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin2[i * 4 + c] = src[i];
	}
}

static inline void u_sympathetic_v1_scatter(u_sympathetic_v1* p, i32 from, i32 count) {
}

tzpl_SErr u_sympathetic_v1_init(u_sympathetic_v1* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in1 = p->bin1; (void)in1;
	f32* in2 = p->bin2; (void)in2;
	static f32 k5[8] = {1.0f, 1.125f, 1.25f, 1.3333333f, 1.5f, 1.6666667f, 1.875f, 2.0f};
	memcpy(p->c5, k5, 8 * sizeof(f32));

	// LOOP  0 [] Init 1
	p->v11 = (f32)(p->fs); // 1 Rate
	p->v17 = (0.06f * p->v11); // 5 Rate

	p->d0_wrpos = 0;
	u64 d0_size = nextPowerOfTwo(4+u64(ceil(((0.06f * (f32)(p->fs)) + 4.0f)))+u64(p->maxBlock));
	p->d0_mask = d0_size - 1;
	p->d0[0] = (f32*)calloc(d0_size, sizeof(f32));
	p->d0[1] = (f32*)calloc(d0_size, sizeof(f32));
	p->d0[2] = (f32*)calloc(d0_size, sizeof(f32));
	p->d0[3] = (f32*)calloc(d0_size, sizeof(f32));
	p->d0[4] = (f32*)calloc(d0_size, sizeof(f32));
	p->d0[5] = (f32*)calloc(d0_size, sizeof(f32));
	p->d0[6] = (f32*)calloc(d0_size, sizeof(f32));
	p->d0[7] = (f32*)calloc(d0_size, sizeof(f32));
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	memset(p->pgv3, 0xff, sizeof(p->pgv3));
	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	memset(p->pgv4, 0xff, sizeof(p->pgv4));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_sympathetic_v1_uninit(u_sympathetic_v1* p) {
	free(p->d0[0]); p->d0[0] = nullptr;
	free(p->d0[1]); p->d0[1] = nullptr;
	free(p->d0[2]); p->d0[2] = nullptr;
	free(p->d0[3]); p->d0[3] = nullptr;
	free(p->d0[4]); p->d0[4] = nullptr;
	free(p->d0[5]); p->d0[5] = nullptr;
	free(p->d0[6]); p->d0[6] = nullptr;
	free(p->d0[7]); p->d0[7] = nullptr;
	return tzpl_errNone;
}

tzpl_SErr u_sympathetic_v1_reset(u_sympathetic_v1* p) {
	u_sympathetic_v1_uninit(p);
	u_sympathetic_v1_init(p);
	return tzpl_errNone;
}

void u_sympathetic_v1_process(u_sympathetic_v1* p, i32 off, i32 n) {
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
	u8 pgd3 = 0;
	for (int c = 0; c < 2; ++c) {
		bool k = p->ins[3].isConst[c];
		u32 v = p->ins[3].version[c];
		u8 d = !k ? 2 : (v != p->pgv3[c] ? 1 : 0);
		if (d > pgd3) pgd3 = d;
		p->pgv3[c] = k ? v : 0xffffffffu;
	}
	u8 pgd2 = 0;
	for (int c = 0; c < 2; ++c) {
		bool k = p->ins[2].isConst[c];
		u32 v = p->ins[2].version[c];
		u8 d = !k ? 2 : (v != p->pgv2[c] ? 1 : 0);
		if (d > pgd2) pgd2 = d;
		p->pgv2[c] = k ? v : 0xffffffffu;
	}
	u8 pgd4 = 0;
	for (int c = 0; c < 2; ++c) {
		bool k = p->ins[4].isConst[c];
		u32 v = p->ins[4].version[c];
		u8 d = !k ? 2 : (v != p->pgv4[c] ? 1 : 0);
		if (d > pgd4) pgd4 = d;
		p->pgv4[c] = k ? v : 0xffffffffu;
	}
	u8 pg0 = std::max<u8>({p->pg_first, pgd1});
	u8 pg1 = std::max<u8>({p->pg_first, pgd3});
	u8 pg2 = std::max<u8>({p->pg_first, pgd2});
	u8 pg3 = std::max<u8>({p->pg_first, pgd2, pgd1});
	u8 pg4 = std::max<u8>({p->pg_first, pgd4});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	i32 pgS2 = pg2 == 2;
	i32 pgS3 = pg3 == 2;
	i32 pgS4 = pg4 == 2;
	if (p->pg_first || pgd1) for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[1].chans[c];
		for (i32 i = off; i < off + n; ++i) p->bin1[i * 4 + c] = src[i];
	}
	if (p->pg_first || pgd2) for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[2].chans[c];
		for (i32 i = off; i < off + n; ++i) p->bin2[i * 4 + c] = src[i];
	}
	if (pg0 == 2) {
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv7 = p->bk7;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 4;
		f32* bv7 = r_bv7 + (bi) * pgS0 * 4;

		// LOOP  1 [] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv7[i] = std::max(in1[i], 20.0f); // 3 Rate
		}

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv7 = p->bk7;
		f32* in1 = r_in1 + (bi) * 4;
		f32* bv7 = r_bv7 + (bi) * pgS0 * 4;

		// LOOP  1 [] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv7[i] = std::max(in1[i], 20.0f); // 3 Rate
		}

	}
	if (pg0 == 2) {
	f32* __restrict r_bv7 = p->bk7;
	f32* __restrict r_bv8 = p->bk8;
	f32* __restrict r_bv20 = p->bk20;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* bv7 = r_bv7 + (bi) * pgS0 * 4;
		f32* bv8 = r_bv8 + (bi) * pgS0 * 8;
		f32* bv20 = r_bv20 + (bi) * pgS0 * 8;

		// LOOP  2 [0 1] Block 8
		// SIMD 4x
		for (usize i = 0; i < 8; i += 4) {
			*(f32x4*)(&bv8[i]) = (f32x4{bv7[0], bv7[1], bv7[0], bv7[1]} * *(f32x4*)(&p->c5[i])); // 4 Rate
			*(f32x4*)(&bv20[i]) = min(max(((f32x4)(p->v11) / *(f32x4*)(&bv8[i])), (f32x4)(2.0f)), (f32x4)(p->v17)); // 6 Rate
		}

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_bv7 = p->bk7;
	f32* __restrict r_bv8 = p->bk8;
	f32* __restrict r_bv20 = p->bk20;
		f32* bv7 = r_bv7 + (bi) * pgS0 * 4;
		f32* bv8 = r_bv8 + (bi) * pgS0 * 8;
		f32* bv20 = r_bv20 + (bi) * pgS0 * 8;

		// LOOP  2 [0 1] Block 8
		// SIMD 4x
		for (usize i = 0; i < 8; i += 4) {
			*(f32x4*)(&bv8[i]) = (f32x4{bv7[0], bv7[1], bv7[0], bv7[1]} * *(f32x4*)(&p->c5[i])); // 4 Rate
			*(f32x4*)(&bv20[i]) = min(max(((f32x4)(p->v11) / *(f32x4*)(&bv8[i])), (f32x4)(2.0f)), (f32x4)(p->v17)); // 6 Rate
		}

	}
	if (pg3 == 2) {
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_bv8 = p->bk8;
	f32* __restrict r_bv34 = p->bk34;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in2 = r_in2 + (bi) * 4;
		f32* bv8 = r_bv8 + (bi) * pgS0 * 8;
		f32* bv34 = r_bv34 + (bi) * pgS3 * 8;

		// LOOP  7 [2 6] Block 8
		// SIMD 4x
		for (usize i = 0; i < 8; i += 4) {
			*(f32x4*)(&bv34[i]) = pow((f32x4)(0.001f), ((f32x4)(1.0f) / (f32x4{in2[((i + 0) % 2)], in2[((i + 1) % 2)], in2[((i + 2) % 2)], in2[((i + 3) % 2)]} * *(f32x4*)(&bv8[i])))); // 14 Rate
		}

		}
	} else if (pg3 == 1) {
		i32 bi = off;
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_bv8 = p->bk8;
	f32* __restrict r_bv34 = p->bk34;
		f32* in2 = r_in2 + (bi) * 4;
		f32* bv8 = r_bv8 + (bi) * pgS0 * 8;
		f32* bv34 = r_bv34 + (bi) * pgS3 * 8;

		// LOOP  7 [2 6] Block 8
		// SIMD 4x
		for (usize i = 0; i < 8; i += 4) {
			*(f32x4*)(&bv34[i]) = pow((f32x4)(0.001f), ((f32x4)(1.0f) / (f32x4{in2[((i + 0) % 2)], in2[((i + 1) % 2)], in2[((i + 2) % 2)], in2[((i + 3) % 2)]} * *(f32x4*)(&bv8[i])))); // 14 Rate
		}

	}
	{
	alignas(32) f32 l_d1[8]; std::memcpy(l_d1, p->d1, sizeof l_d1);
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* const* __restrict r_in3 = (f32* const*)p->ins[3].chans;
	f32* __restrict r_bv20 = p->bk20;
	f32* __restrict r_bv34 = p->bk34;
	f32* __restrict r_v27 = p->bt27;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* bv20 = r_bv20 + (bi) * pgS0 * 8;
		f32* bv34 = r_bv34 + (bi) * pgS3 * 8;
		f32* v27 = r_v27 + (bi) * 8;

		// LOOP  3 [2 4] Audio 8
	f32 v38[8];

		// SIMD 4x
		for (usize i = 0; i < 8; i += 4) {
			*(f32x4*)(&v27[i]) = [&]() -> f32x4 { auto _off = *(f32x4*)(&bv20[i]); _off[0] = tzpl_delay_time(_off[0]); u64 _di0 = u64(_off[0]); _off[1] = tzpl_delay_time(_off[1]); u64 _di1 = u64(_off[1]); _off[2] = tzpl_delay_time(_off[2]); u64 _di2 = u64(_off[2]); _off[3] = tzpl_delay_time(_off[3]); u64 _di3 = u64(_off[3]); f32x4 _s0 = f32x4{p->d0[i][(p->d0_wrpos - _di0) & p->d0_mask], p->d0[(i + 1)][(p->d0_wrpos - _di1) & p->d0_mask], p->d0[(i + 2)][(p->d0_wrpos - _di2) & p->d0_mask], p->d0[(i + 3)][(p->d0_wrpos - _di3) & p->d0_mask]}; f32x4 _s1 = f32x4{p->d0[i][(p->d0_wrpos - _di0 - 1) & p->d0_mask], p->d0[(i + 1)][(p->d0_wrpos - _di1 - 1) & p->d0_mask], p->d0[(i + 2)][(p->d0_wrpos - _di2 - 1) & p->d0_mask], p->d0[(i + 3)][(p->d0_wrpos - _di3 - 1) & p->d0_mask]}; f32x4 _frac = _off - trunc(_off); f32x4 _r = tzpl_interp_linear(_s0, _s1, _frac); if (p->d0_wrpos < _di0 + 1) _r[0] = 0; if (p->d0_wrpos < _di1 + 1) _r[1] = 0; if (p->d0_wrpos < _di2 + 1) _r[2] = 0; if (p->d0_wrpos < _di3 + 1) _r[3] = 0; return _r; }(); // 7 Temp
			*(f32x4*)(&v38[i]) = (*(f32x4*)(&v27[i]) + (f32x4{r_in3[((i + 0) % 2)][bi], r_in3[((i + 1) % 2)][bi], r_in3[((i + 2) % 2)][bi], r_in3[((i + 3) % 2)][bi]} * (*(f32x4*)(&l_d1[i]) - *(f32x4*)(&v27[i])))); // 10 FanOut
			*(f32x4*)(&l_d1[i]) = *(f32x4*)(&v38[i]); // 11 DelayWrite
		}


		// LOOP  5 [] Audio 2
		for (usize i = 0; i < 2; ++i) {
		}


		// LOOP  8 [3 5 7] Audio 8
		// SIMD 4x
		for (usize i = 0; i < 8; i += 4) {
			f32x4 _dw0 = (f32x4{r_in0[((i + 0) % 2)][bi], r_in0[((i + 1) % 2)][bi], r_in0[((i + 2) % 2)][bi], r_in0[((i + 3) % 2)][bi]} + (*(f32x4*)(&bv34[i]) * *(f32x4*)(&v38[i]))); // 15 DelayWrite
			p->d0[i][p->d0_wrpos & p->d0_mask] = _dw0[0];
			p->d0[(i + 1)][p->d0_wrpos & p->d0_mask] = _dw0[1];
			p->d0[(i + 2)][p->d0_wrpos & p->d0_mask] = _dw0[2];
			p->d0[(i + 3)][p->d0_wrpos & p->d0_mask] = _dw0[3];
		}

		++p->d0_wrpos;
	}
	std::memcpy(p->d1, l_d1, sizeof l_d1);
	}
	{
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* const* __restrict r_in4 = (f32* const*)p->ins[4].chans;
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f32* __restrict r_v27 = p->bt27;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* v27 = r_v27 + (bi) * 8;

		// LOOP 10 [3] Audio 1
		f32 v43 = reduce_rows<8, 1>(0, v27, [](f32 z, f32 x){ return (z + x); }); // 17 SeparateLoop
		f32 v45 = (v43 * 0.35f); // 18 Broadcast


		// LOOP 11 [5 9 10] Audio 2
		for (usize i = 0; i < 2; ++i) {
			r_out0[i][bi] = (r_in0[i][bi] + (r_in4[i][bi] * (v45 - r_in0[i][bi]))); // 19 Sink outlet
		}

	}
	}
	u_sympathetic_v1_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_sympathetic_v1_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_sympathetic_v1_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_sympathetic_v1_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_sympathetic_v1_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_sympathetic_v1_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_sympathetic_v1_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_sympathetic_v1_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_sympathetic_v1";
	def.funs = u_sympathetic_v1_funs;
	def.num_ins = 5;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"root", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 20000.0, 110.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"decayTime", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {-30.0, 30.0, 4.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"damp", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.6, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"m", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.25, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_sympathetic_1

// ---- the general body: any other arguments
namespace tzplv_u_sympathetic_g {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_sympathetic_g_funs;

typedef struct u_sympathetic_g {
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
	f32 c5[8];

	// ports: block buffers (maxBlock rows, interleaved)
	f32* bin0;
	f32* bin1;
	f32* bin2;
	f32* bin3;
	f32* bin4;
	f32* bout0;

	// instance variables
	f32 v11;
	f32 v17;

	// block buffers (maxBlock rows)
	f32* bk7;
	f32* bk8;
	f32* bk20;
	f32* bk34;
	f32* bt27;

	// delays
	f32** d0;
	f32* d1;

	u64 d0_wrpos;
	u64 d0_mask;
	u64 d1_mask;
	// parameter groups: cached source versions
	u32* pgv1;
	u32* pgv3;
	u32* pgv2;
	u32* pgv4;
	u8 pg_first;

	// sizes that depend on the arguments, and each rounded up to 4
	i32 nd0, nd0p; // lcm(8, chans)
	i32 nd1, nd1p; // chans
	int* bm0; // chans -> lcm(8, chans)
	f32* s_v38;

} u_sympathetic_g;

static void u_sympathetic_g_release(u_sympathetic_g* p) {
	free(p->bin0);
	free(p->bin1);
	free(p->bin2);
	free(p->bin3);
	free(p->bin4);
	free(p->bout0);
	free(p->bk7);
	free(p->bk8);
	free(p->bk20);
	free(p->bk34);
	free(p->bt27);
	free(p->d0);
	free(p->d1);
	free(p->pgv1);
	free(p->pgv3);
	free(p->pgv2);
	free(p->pgv4);
	free(p->bm0);
	free(p->s_v38);
	free(p);
}

u_sympathetic_g* u_sympathetic_g_allocArgs(int32_t maxBlock, const int64_t* a) {
	u_sympathetic_g* p = (u_sympathetic_g*)calloc(1, sizeof(u_sympathetic_g));
	if (!p) return nullptr;
	p->funs = u_sympathetic_g_funs;
	p->nd0 = (i32)(dim_lcm(8, a[0])); p->nd0p = (p->nd0 + 3) & ~3; // lcm(8, chans)
	p->nd1 = (i32)(a[0]); p->nd1p = (p->nd1 + 3) & ~3; // chans
	if (maxBlock < 1) maxBlock = 1;
	bool ok = true;
	ok &= (p->bin0 = (f32*)calloc((size_t)maxBlock * p->nd1p, sizeof(f32))) != nullptr;
	ok &= (p->bin1 = (f32*)calloc((size_t)maxBlock * p->nd1p, sizeof(f32))) != nullptr;
	ok &= (p->bin2 = (f32*)calloc((size_t)maxBlock * p->nd1p, sizeof(f32))) != nullptr;
	ok &= (p->bin3 = (f32*)calloc((size_t)maxBlock * p->nd1p, sizeof(f32))) != nullptr;
	ok &= (p->bin4 = (f32*)calloc((size_t)maxBlock * p->nd1p, sizeof(f32))) != nullptr;
	ok &= (p->bout0 = (f32*)calloc((size_t)maxBlock * p->nd1p, sizeof(f32))) != nullptr;
	ok &= (p->bk7 = (f32*)calloc((size_t)maxBlock * p->nd1p, sizeof(f32))) != nullptr;
	ok &= (p->bk8 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk20 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk34 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bt27 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->d0 = (decltype(p->d0))voice_calloc((size_t)(p->nd0p), sizeof(*p->d0))) != nullptr;
	ok &= (p->d1 = (decltype(p->d1))voice_calloc((size_t)(p->nd0p), sizeof(*p->d1))) != nullptr;
	ok &= (p->pgv1 = (decltype(p->pgv1))voice_calloc((size_t)(p->nd1), sizeof(*p->pgv1))) != nullptr;
	ok &= (p->pgv3 = (decltype(p->pgv3))voice_calloc((size_t)(p->nd1), sizeof(*p->pgv3))) != nullptr;
	ok &= (p->pgv2 = (decltype(p->pgv2))voice_calloc((size_t)(p->nd1), sizeof(*p->pgv2))) != nullptr;
	ok &= (p->pgv4 = (decltype(p->pgv4))voice_calloc((size_t)(p->nd1), sizeof(*p->pgv4))) != nullptr;
	ok &= (p->bm0 = (decltype(p->bm0))voice_calloc((size_t)(p->nd0p), sizeof(*p->bm0))) != nullptr;
	ok &= (p->s_v38 = (decltype(p->s_v38))voice_calloc((size_t)(p->nd0p), sizeof(*p->s_v38))) != nullptr;
	if (!ok) { u_sympathetic_g_release(p); return nullptr; }
	{ const int sd[4] = {1, 1, 1, p->nd1}; const int dd[4] = {1, 1, 1, p->nd0}; broadcast_map(p->bm0, sd, dd, p->nd0); }
	return p;
}

u_sympathetic_g* u_sympathetic_g_alloc(int32_t maxBlock) {
	const int64_t a[1] = {1};
	return u_sympathetic_g_allocArgs(maxBlock, a);
}

tzpl_SErr u_sympathetic_g_free(u_sympathetic_g* p) {
	tzpl_SErr u_sympathetic_g_uninit(u_sympathetic_g* p);
	u_sympathetic_g_uninit(p);
	u_sympathetic_g_release(p);
	return tzpl_errNone;
}

static inline void u_sympathetic_g_gather(u_sympathetic_g* p, i32 from, i32 count) {
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd1, p->nd1p, from, count, p->bin0);
	tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd1, p->nd1p, from, count, p->bin1);
	tzpl::dsp::portToBlock((f32* const*)p->ins[2].chans, p->nd1, p->nd1p, from, count, p->bin2);
	tzpl::dsp::portToBlock((f32* const*)p->ins[3].chans, p->nd1, p->nd1p, from, count, p->bin3);
	tzpl::dsp::portToBlock((f32* const*)p->ins[4].chans, p->nd1, p->nd1p, from, count, p->bin4);
}

static inline void u_sympathetic_g_scatter(u_sympathetic_g* p, i32 from, i32 count) {
	tzpl::dsp::blockToPort(p->bout0, p->nd1, p->nd1p, (f32* const*)p->outs[0].chans, from, count);
}

tzpl_SErr u_sympathetic_g_init(u_sympathetic_g* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in0 = p->bin0; (void)in0;
	f32* in1 = p->bin1; (void)in1;
	f32* in2 = p->bin2; (void)in2;
	f32* in3 = p->bin3; (void)in3;
	f32* in4 = p->bin4; (void)in4;
	static f32 k5[8] = {1.0f, 1.125f, 1.25f, 1.3333333f, 1.5f, 1.6666667f, 1.875f, 2.0f};
	memcpy(p->c5, k5, 8 * sizeof(f32));

	// LOOP  0 [] Init 1
	p->v11 = (f32)(p->fs); // 1 Rate
	p->v17 = (0.06f * p->v11); // 5 Rate

	p->d0_wrpos = 0;
	u64 d0_size = nextPowerOfTwo(4+u64(ceil(((0.06f * (f32)(p->fs)) + 4.0f)))+u64(p->maxBlock));
	p->d0_mask = d0_size - 1;
	for (int c = 0; c < p->nd0p; ++c) p->d0[c] = c <= p->nd0 ? (f32*)calloc(d0_size, sizeof(f32)) : p->d0[p->nd0];
	memset(p->pgv1, 0xff, sizeof(u32) * (size_t)p->nd1);
	memset(p->pgv3, 0xff, sizeof(u32) * (size_t)p->nd1);
	memset(p->pgv2, 0xff, sizeof(u32) * (size_t)p->nd1);
	memset(p->pgv4, 0xff, sizeof(u32) * (size_t)p->nd1);
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_sympathetic_g_uninit(u_sympathetic_g* p) {
	for (int c = 0; c < p->nd0p; ++c) { if (c <= p->nd0) free(p->d0[c]); p->d0[c] = nullptr; }
	return tzpl_errNone;
}

tzpl_SErr u_sympathetic_g_reset(u_sympathetic_g* p) {
	u_sympathetic_g_uninit(p);
	u_sympathetic_g_init(p);
	return tzpl_errNone;
}

void u_sympathetic_g_process(u_sympathetic_g* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	// parameter groups: 0 cached, 1 compute once, 2 every sample
	u8 pgd1 = 0;
	for (int c = 0; c < p->nd1; ++c) {
		bool k = p->ins[1].isConst[c];
		u32 v = p->ins[1].version[c];
		u8 d = !k ? 2 : (v != p->pgv1[c] ? 1 : 0);
		if (d > pgd1) pgd1 = d;
		p->pgv1[c] = k ? v : 0xffffffffu;
	}
	u8 pgd3 = 0;
	for (int c = 0; c < p->nd1; ++c) {
		bool k = p->ins[3].isConst[c];
		u32 v = p->ins[3].version[c];
		u8 d = !k ? 2 : (v != p->pgv3[c] ? 1 : 0);
		if (d > pgd3) pgd3 = d;
		p->pgv3[c] = k ? v : 0xffffffffu;
	}
	u8 pgd2 = 0;
	for (int c = 0; c < p->nd1; ++c) {
		bool k = p->ins[2].isConst[c];
		u32 v = p->ins[2].version[c];
		u8 d = !k ? 2 : (v != p->pgv2[c] ? 1 : 0);
		if (d > pgd2) pgd2 = d;
		p->pgv2[c] = k ? v : 0xffffffffu;
	}
	u8 pgd4 = 0;
	for (int c = 0; c < p->nd1; ++c) {
		bool k = p->ins[4].isConst[c];
		u32 v = p->ins[4].version[c];
		u8 d = !k ? 2 : (v != p->pgv4[c] ? 1 : 0);
		if (d > pgd4) pgd4 = d;
		p->pgv4[c] = k ? v : 0xffffffffu;
	}
	u8 pg0 = std::max<u8>({p->pg_first, pgd1});
	u8 pg1 = std::max<u8>({p->pg_first, pgd3});
	u8 pg2 = std::max<u8>({p->pg_first, pgd2});
	u8 pg3 = std::max<u8>({p->pg_first, pgd2, pgd1});
	u8 pg4 = std::max<u8>({p->pg_first, pgd4});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	i32 pgS2 = pg2 == 2;
	i32 pgS3 = pg3 == 2;
	i32 pgS4 = pg4 == 2;
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd1, p->nd1p, off, n, p->bin0);
	if (p->pg_first || pgd1) tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd1, p->nd1p, off, n, p->bin1);
	if (p->pg_first || pgd2) tzpl::dsp::portToBlock((f32* const*)p->ins[2].chans, p->nd1, p->nd1p, off, n, p->bin2);
	tzpl::dsp::portToBlock((f32* const*)p->ins[3].chans, p->nd1, p->nd1p, off, n, p->bin3);
	tzpl::dsp::portToBlock((f32* const*)p->ins[4].chans, p->nd1, p->nd1p, off, n, p->bin4);
	if (pg0 == 2) {
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv7 = p->bk7;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * p->nd1p;
		f32* bv7 = r_bv7 + (bi) * pgS0 * p->nd1p;

		// LOOP  1 [] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd1p; i += 4) {
			*(f32x4*)(&bv7[i]) = max(*(f32x4*)(&in1[i]), (f32x4)(20.0f)); // 3 Rate
		}

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv7 = p->bk7;
		f32* in1 = r_in1 + (bi) * p->nd1p;
		f32* bv7 = r_bv7 + (bi) * pgS0 * p->nd1p;

		// LOOP  1 [] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd1p; i += 4) {
			*(f32x4*)(&bv7[i]) = max(*(f32x4*)(&in1[i]), (f32x4)(20.0f)); // 3 Rate
		}

	}
	if (pg0 == 2) {
	f32* __restrict r_bv7 = p->bk7;
	f32* __restrict r_bv8 = p->bk8;
	f32* __restrict r_bv20 = p->bk20;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* bv7 = r_bv7 + (bi) * pgS0 * p->nd1p;
		f32* bv8 = r_bv8 + (bi) * pgS0 * p->nd0p;
		f32* bv20 = r_bv20 + (bi) * pgS0 * p->nd0p;

		// LOOP  2 [0 1] Block lcm(8, chans)
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv8[i]) = (f32x4{bv7[p->bm0[i]], bv7[p->bm0[i + 1]], bv7[p->bm0[i + 2]], bv7[p->bm0[i + 3]]} * f32x4{p->c5[(i) % 8], p->c5[(i + 1) % 8], p->c5[(i + 2) % 8], p->c5[(i + 3) % 8]}); // 4 Rate
			*(f32x4*)(&bv20[i]) = min(max(((f32x4)(p->v11) / *(f32x4*)(&bv8[i])), (f32x4)(2.0f)), (f32x4)(p->v17)); // 6 Rate
		}

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_bv7 = p->bk7;
	f32* __restrict r_bv8 = p->bk8;
	f32* __restrict r_bv20 = p->bk20;
		f32* bv7 = r_bv7 + (bi) * pgS0 * p->nd1p;
		f32* bv8 = r_bv8 + (bi) * pgS0 * p->nd0p;
		f32* bv20 = r_bv20 + (bi) * pgS0 * p->nd0p;

		// LOOP  2 [0 1] Block lcm(8, chans)
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv8[i]) = (f32x4{bv7[p->bm0[i]], bv7[p->bm0[i + 1]], bv7[p->bm0[i + 2]], bv7[p->bm0[i + 3]]} * f32x4{p->c5[(i) % 8], p->c5[(i + 1) % 8], p->c5[(i + 2) % 8], p->c5[(i + 3) % 8]}); // 4 Rate
			*(f32x4*)(&bv20[i]) = min(max(((f32x4)(p->v11) / *(f32x4*)(&bv8[i])), (f32x4)(2.0f)), (f32x4)(p->v17)); // 6 Rate
		}

	}
	if (pg3 == 2) {
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_bv8 = p->bk8;
	f32* __restrict r_bv34 = p->bk34;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in2 = r_in2 + (bi) * p->nd1p;
		f32* bv8 = r_bv8 + (bi) * pgS0 * p->nd0p;
		f32* bv34 = r_bv34 + (bi) * pgS3 * p->nd0p;

		// LOOP  7 [2 6] Block lcm(8, chans)
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv34[i]) = pow((f32x4)(0.001f), ((f32x4)(1.0f) / (f32x4{in2[p->bm0[i]], in2[p->bm0[i + 1]], in2[p->bm0[i + 2]], in2[p->bm0[i + 3]]} * *(f32x4*)(&bv8[i])))); // 14 Rate
		}

		}
	} else if (pg3 == 1) {
		i32 bi = off;
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_bv8 = p->bk8;
	f32* __restrict r_bv34 = p->bk34;
		f32* in2 = r_in2 + (bi) * p->nd1p;
		f32* bv8 = r_bv8 + (bi) * pgS0 * p->nd0p;
		f32* bv34 = r_bv34 + (bi) * pgS3 * p->nd0p;

		// LOOP  7 [2 6] Block lcm(8, chans)
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv34[i]) = pow((f32x4)(0.001f), ((f32x4)(1.0f) / (f32x4{in2[p->bm0[i]], in2[p->bm0[i + 1]], in2[p->bm0[i + 2]], in2[p->bm0[i + 3]]} * *(f32x4*)(&bv8[i])))); // 14 Rate
		}

	}
	{
	f32* __restrict r_in0 = p->bin0;
	f32* __restrict r_in3 = p->bin3;
	f32* __restrict r_bv20 = p->bk20;
	f32* __restrict r_bv34 = p->bk34;
	f32* __restrict r_v27 = p->bt27;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * p->nd1p;
		f32* in3 = r_in3 + (bi) * p->nd1p;
		f32* bv20 = r_bv20 + (bi) * pgS0 * p->nd0p;
		f32* bv34 = r_bv34 + (bi) * pgS3 * p->nd0p;
		f32* v27 = r_v27 + (bi) * p->nd0p;

		// LOOP  3 [2 4] Audio lcm(8, chans)
	f32* v38 = p->s_v38;

		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&v27[i]) = [&]() -> f32x4 { auto _off = *(f32x4*)(&bv20[i]); _off[0] = tzpl_delay_time(_off[0]); u64 _di0 = u64(_off[0]); _off[1] = tzpl_delay_time(_off[1]); u64 _di1 = u64(_off[1]); _off[2] = tzpl_delay_time(_off[2]); u64 _di2 = u64(_off[2]); _off[3] = tzpl_delay_time(_off[3]); u64 _di3 = u64(_off[3]); f32x4 _s0 = f32x4{p->d0[i][(p->d0_wrpos - _di0) & p->d0_mask], p->d0[i + 1][(p->d0_wrpos - _di1) & p->d0_mask], p->d0[i + 2][(p->d0_wrpos - _di2) & p->d0_mask], p->d0[i + 3][(p->d0_wrpos - _di3) & p->d0_mask]}; f32x4 _s1 = f32x4{p->d0[i][(p->d0_wrpos - _di0 - 1) & p->d0_mask], p->d0[i + 1][(p->d0_wrpos - _di1 - 1) & p->d0_mask], p->d0[i + 2][(p->d0_wrpos - _di2 - 1) & p->d0_mask], p->d0[i + 3][(p->d0_wrpos - _di3 - 1) & p->d0_mask]}; f32x4 _frac = _off - trunc(_off); f32x4 _r = tzpl_interp_linear(_s0, _s1, _frac); if (p->d0_wrpos < _di0 + 1) _r[0] = 0; if (p->d0_wrpos < _di1 + 1) _r[1] = 0; if (p->d0_wrpos < _di2 + 1) _r[2] = 0; if (p->d0_wrpos < _di3 + 1) _r[3] = 0; return _r; }(); // 7 Temp
			*(f32x4*)(&v38[i]) = (*(f32x4*)(&v27[i]) + (f32x4{in3[p->bm0[i]], in3[p->bm0[i + 1]], in3[p->bm0[i + 2]], in3[p->bm0[i + 3]]} * (*(f32x4*)(&p->d1[i]) - *(f32x4*)(&v27[i])))); // 10 FanOut
			*(f32x4*)(&p->d1[i]) = *(f32x4*)(&v38[i]); // 11 DelayWrite
		}


		// LOOP  8 [3 5 7] Audio lcm(8, chans)
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			f32x4 _dw0 = (f32x4{in0[p->bm0[i]], in0[p->bm0[i + 1]], in0[p->bm0[i + 2]], in0[p->bm0[i + 3]]} + (*(f32x4*)(&bv34[i]) * *(f32x4*)(&v38[i]))); // 15 DelayWrite
			p->d0[i + 0][p->d0_wrpos & p->d0_mask] = _dw0[0];
			p->d0[i + 1][p->d0_wrpos & p->d0_mask] = _dw0[1];
			p->d0[i + 2][p->d0_wrpos & p->d0_mask] = _dw0[2];
			p->d0[i + 3][p->d0_wrpos & p->d0_mask] = _dw0[3];
		}

		++p->d0_wrpos;
	}
	}
	{
	f32* __restrict r_in0 = p->bin0;
	f32* __restrict r_in4 = p->bin4;
	f32* __restrict r_out0 = p->bout0;
	f32* __restrict r_v27 = p->bt27;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * p->nd1p;
		f32* in4 = r_in4 + (bi) * p->nd1p;
		f32* out0 = r_out0 + (bi) * p->nd1p;
		f32* v27 = r_v27 + (bi) * p->nd0p;

		// LOOP 10 [3] Audio 1
		f32 v43 = [&]{ f32 z = v27[0]; for (usize _k43 = 1; _k43 < (usize)p->nd0; ++_k43) { z = (z + v27[(0 + _k43)]); } return z; }(); // 17 SeparateLoop
		f32 v45 = (v43 * 0.35f); // 18 Broadcast


		// LOOP 11 [5 9 10] Audio chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd1p; i += 4) {
			*(f32x4*)&out0[i] = (*(f32x4*)(&in0[i]) + (*(f32x4*)(&in4[i]) * ((f32x4)(v45) - *(f32x4*)(&in0[i])))); // 19 Sink outlet
		}

	}
	}
	u_sympathetic_g_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_sympathetic_g_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_sympathetic_g_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_sympathetic_g_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_sympathetic_g_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_sympathetic_g_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_sympathetic_g_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_sympathetic_g_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_sympathetic_g";
	def.funs = u_sympathetic_g_funs;
	def.num_ins = 5;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"root", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 20000.0, 110.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"decayTime", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {-30.0, 30.0, 4.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"damp", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.6, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"m", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.25, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}


static tzpl_SErr u_sympathetic_g_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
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
	ins[3].dims[0] = (uint32_t)(1);
	ins[3].dims[1] = (uint32_t)(1);
	ins[3].dims[2] = (uint32_t)(1);
	ins[3].dims[3] = (uint32_t)(a[0]);
	ins[3].rank = 1;
	if (a[0] > 65536) return tzpl_errResourceLimit;
	ins[4].dims[0] = (uint32_t)(1);
	ins[4].dims[1] = (uint32_t)(1);
	ins[4].dims[2] = (uint32_t)(1);
	ins[4].dims[3] = (uint32_t)(a[0]);
	ins[4].rank = 1;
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
	tzpl_ArgDefList list = {1, args, u_sympathetic_g_shapes, (tzpl_SynthData* (*)(int32_t, const int64_t*))u_sympathetic_g_allocArgs};
	return list;
}



} // namespace tzplv_u_sympathetic_g

namespace {
struct u_sympathetic_Variants {
	tzpl_SynthDef defs[2];
	u_sympathetic_Variants() {
		defs[0] = tzplv_u_sympathetic_0::load();
		defs[1] = tzplv_u_sympathetic_1::load();
	}
};
u_sympathetic_Variants const& u_sympathetic_variants() { static u_sympathetic_Variants v; return v; }
const int64_t u_sympathetic_variantArgs[2][1] = {
	{1},
	{2},
};
int u_sympathetic_findVariant(const int64_t* a) {
	for (int k = 0; k < 2; ++k) {
		bool same = true;
		for (int i = 0; i < 1; ++i) same = same && a[i] == u_sympathetic_variantArgs[k][i];
		if (same) return k;
	}
	return -1;
}
} // namespace

static tzpl_SErr u_sympathetic_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
	return tzplv_u_sympathetic_g::loadArgDefs().shapes(a, ins, outs);
}

static tzpl_SynthData* u_sympathetic_allocArgs(int32_t maxBlock, const int64_t* a) {
	int k = u_sympathetic_findVariant(a);
	if (k < 0) return tzplv_u_sympathetic_g::loadArgDefs().alloc(maxBlock, a);
	tzpl_SynthDef const& d = u_sympathetic_variants().defs[k];
	tzpl_SynthData* p = d.funs.alloc(maxBlock);
	if (p) p->funs = d.funs;
	return p;
}

static tzpl_SynthDef load() {
	tzpl_SynthDef def = u_sympathetic_variants().defs[0];
	def.name = "u_sympathetic";
	return def;
}

static tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = {
		{"chans", 1},
	};
	tzpl_ArgDefList list = {1, args, u_sympathetic_shapes, u_sympathetic_allocArgs};
	return list;
}

extern "C" const tzpl_StaticPlugin tzplp_u_sympathetic = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	loadArgDefs,
};
