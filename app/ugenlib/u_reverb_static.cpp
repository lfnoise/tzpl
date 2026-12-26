
#include "tzpl_plugin_abi.h"
#include "tzpl_matrix_transform.hpp"
#include "tzpl_random.hpp"
#include "tzpl_delay_interp.hpp"
#include "tzpl_dsp/vec_types.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <array>

// ---- variant 0: u_reverb(1)
namespace tzplv_u_reverb_0 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_reverb_v0_funs;

typedef struct u_reverb_v0 {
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
	f32 c7[8];
	f32 c29[8];
	f32 c44[8];
	f32 c66[8];

	// instance variables
	f32 v89;
	f32 v107;
	f32 v125;
	f32 v143;
	f32 v161;
	f32 v179;
	f32 v197;
	f32 v215;
	f32 v15[8];
	f32 v52[8];

	// block buffers (maxBlock rows)
	f32* bk32;
	f32* bk69;
	f32* bt152;
	f32* bt224;

	// delays
	f32 *d0[8];
	f32 d1[8];
	f32 *d2[8];
	f32 d3[8];
	f32 *d4;
	f32 *d5;
	f32 *d6;
	f32 *d7;
	f32 *d8;
	f32 *d9;
	f32 *d10;
	f32 *d11;

	u64 d0_wrpos;
	u64 d0_mask;
	u64 d1_mask;
	u64 d2_wrpos;
	u64 d2_mask;
	u64 d3_mask;
	u64 d4_wrpos;
	u64 d4_mask;
	u64 d5_wrpos;
	u64 d5_mask;
	u64 d6_wrpos;
	u64 d6_mask;
	u64 d7_wrpos;
	u64 d7_mask;
	u64 d8_wrpos;
	u64 d8_mask;
	u64 d9_wrpos;
	u64 d9_mask;
	u64 d10_wrpos;
	u64 d10_mask;
	u64 d11_wrpos;
	u64 d11_mask;
	// parameter groups: cached source versions
	u32 pgv2[1];
	u32 pgv1[1];
	u32 pgv3[1];
	u8 pg_first;

} u_reverb_v0;

u_reverb_v0* u_reverb_v0_alloc(int32_t maxBlock) {
	u_reverb_v0* p = (u_reverb_v0*)calloc(1, sizeof(u_reverb_v0));
	p->funs = u_reverb_v0_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bk32 = (f32*)calloc((size_t)maxBlock * 8, sizeof(f32));
	p->bk69 = (f32*)calloc((size_t)maxBlock * 8, sizeof(f32));
	p->bt152 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt224 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	return p;
}

tzpl_SErr u_reverb_v0_free(u_reverb_v0* p) {
	tzpl_SErr u_reverb_v0_uninit(u_reverb_v0* p);
	u_reverb_v0_uninit(p);
	free(p->bk32);
	free(p->bk69);
	free(p->bt152);
	free(p->bt224);
	free(p);
	return tzpl_errNone;
}

static inline void u_reverb_v0_gather(u_reverb_v0* p, i32 from, i32 count) {
}

static inline void u_reverb_v0_scatter(u_reverb_v0* p, i32 from, i32 count) {
}

tzpl_SErr u_reverb_v0_init(u_reverb_v0* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z0[1] = {}; f32* in0 = z0; (void)in0;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;
	static f32 z2[1] = {}; f32* in2 = z2; (void)in2;
	static f32 z3[1] = {}; f32* in3 = z3; (void)in3;
	static f32 k7[8] = {0.025306f, 0.026939f, 0.028956f, 0.030748f, 0.032244f, 0.033809f, 0.035306f, 0.036666f};
	memcpy(p->c7, k7, 8 * sizeof(f32));
	static f32 k29[8] = {0.025306f, 0.026939f, 0.028956f, 0.030748f, 0.032244f, 0.033809f, 0.035306f, 0.036666f};
	memcpy(p->c29, k29, 8 * sizeof(f32));
	static f32 k44[8] = {0.025828f, 0.02746f, 0.029478f, 0.03127f, 0.032766f, 0.034331f, 0.035828f, 0.037188f};
	memcpy(p->c44, k44, 8 * sizeof(f32));
	static f32 k66[8] = {0.025828f, 0.02746f, 0.029478f, 0.03127f, 0.032766f, 0.034331f, 0.035828f, 0.037188f};
	memcpy(p->c66, k66, 8 * sizeof(f32));

	// LOOP  0 [] Init 1
	f32 v8 = (f32)(p->fs); // 1 Broadcast
	f32 v12 = (0.04f * v8); // 2 Broadcast
	f32 v49 = (0.04f * v8); // 15 Broadcast
	p->v89 = (0.012608f * v8); // 23 Rate
	p->v107 = (0.01f * v8); // 29 Rate
	p->v125 = (0.007732f * v8); // 34 Rate
	p->v143 = (0.005102f * v8); // 39 Rate
	p->v161 = (0.013129f * v8); // 44 Rate
	p->v179 = (0.010522f * v8); // 50 Rate
	p->v197 = (0.008254f * v8); // 55 Rate
	p->v215 = (0.005624f * v8); // 60 Rate


	// LOOP  1 [0] Init 8
	// SIMD 4x
	for (usize i = 0; i < 8; i += 4) {
		*(f32x4*)(&p->v15[i]) = min(max((*(f32x4*)(&p->c7[i]) * (f32x4)(v8)), (f32x4)(2.0f)), (f32x4)(v12)); // 3 Rate
		*(f32x4*)(&p->v52[i]) = min(max((*(f32x4*)(&p->c44[i]) * (f32x4)(v8)), (f32x4)(2.0f)), (f32x4)(v49)); // 16 Rate
	}

	p->d0_wrpos = 0;
	u64 d0_size = nextPowerOfTwo(4+u64(ceil(((0.04f * (f32)(p->fs)) + 4.0f)))+u64(p->maxBlock));
	p->d0_mask = d0_size - 1;
	p->d0[0] = (f32*)calloc(d0_size, sizeof(f32));
	p->d0[1] = (f32*)calloc(d0_size, sizeof(f32));
	p->d0[2] = (f32*)calloc(d0_size, sizeof(f32));
	p->d0[3] = (f32*)calloc(d0_size, sizeof(f32));
	p->d0[4] = (f32*)calloc(d0_size, sizeof(f32));
	p->d0[5] = (f32*)calloc(d0_size, sizeof(f32));
	p->d0[6] = (f32*)calloc(d0_size, sizeof(f32));
	p->d0[7] = (f32*)calloc(d0_size, sizeof(f32));
	p->d2_wrpos = 0;
	u64 d2_size = nextPowerOfTwo(4+u64(ceil(((0.04f * (f32)(p->fs)) + 4.0f)))+u64(p->maxBlock));
	p->d2_mask = d2_size - 1;
	p->d2[0] = (f32*)calloc(d2_size, sizeof(f32));
	p->d2[1] = (f32*)calloc(d2_size, sizeof(f32));
	p->d2[2] = (f32*)calloc(d2_size, sizeof(f32));
	p->d2[3] = (f32*)calloc(d2_size, sizeof(f32));
	p->d2[4] = (f32*)calloc(d2_size, sizeof(f32));
	p->d2[5] = (f32*)calloc(d2_size, sizeof(f32));
	p->d2[6] = (f32*)calloc(d2_size, sizeof(f32));
	p->d2[7] = (f32*)calloc(d2_size, sizeof(f32));
	p->d4_wrpos = 0;
	u64 d4_size = nextPowerOfTwo(4+u64(ceil((0.012608f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d4_mask = d4_size - 1;
	p->d4 = (f32*)calloc(d4_size, sizeof(f32));
	p->d5_wrpos = 0;
	u64 d5_size = nextPowerOfTwo(4+u64(ceil((0.01f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d5_mask = d5_size - 1;
	p->d5 = (f32*)calloc(d5_size, sizeof(f32));
	p->d6_wrpos = 0;
	u64 d6_size = nextPowerOfTwo(4+u64(ceil((0.007732f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d6_mask = d6_size - 1;
	p->d6 = (f32*)calloc(d6_size, sizeof(f32));
	p->d7_wrpos = 0;
	u64 d7_size = nextPowerOfTwo(4+u64(ceil((0.005102f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d7_mask = d7_size - 1;
	p->d7 = (f32*)calloc(d7_size, sizeof(f32));
	p->d8_wrpos = 0;
	u64 d8_size = nextPowerOfTwo(4+u64(ceil((0.013129f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d8_mask = d8_size - 1;
	p->d8 = (f32*)calloc(d8_size, sizeof(f32));
	p->d9_wrpos = 0;
	u64 d9_size = nextPowerOfTwo(4+u64(ceil((0.010522f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d9_mask = d9_size - 1;
	p->d9 = (f32*)calloc(d9_size, sizeof(f32));
	p->d10_wrpos = 0;
	u64 d10_size = nextPowerOfTwo(4+u64(ceil((0.008254f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d10_mask = d10_size - 1;
	p->d10 = (f32*)calloc(d10_size, sizeof(f32));
	p->d11_wrpos = 0;
	u64 d11_size = nextPowerOfTwo(4+u64(ceil((0.005624f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d11_mask = d11_size - 1;
	p->d11 = (f32*)calloc(d11_size, sizeof(f32));
	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	memset(p->pgv3, 0xff, sizeof(p->pgv3));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_reverb_v0_uninit(u_reverb_v0* p) {
	free(p->d0[0]); p->d0[0] = nullptr;
	free(p->d0[1]); p->d0[1] = nullptr;
	free(p->d0[2]); p->d0[2] = nullptr;
	free(p->d0[3]); p->d0[3] = nullptr;
	free(p->d0[4]); p->d0[4] = nullptr;
	free(p->d0[5]); p->d0[5] = nullptr;
	free(p->d0[6]); p->d0[6] = nullptr;
	free(p->d0[7]); p->d0[7] = nullptr;
	free(p->d2[0]); p->d2[0] = nullptr;
	free(p->d2[1]); p->d2[1] = nullptr;
	free(p->d2[2]); p->d2[2] = nullptr;
	free(p->d2[3]); p->d2[3] = nullptr;
	free(p->d2[4]); p->d2[4] = nullptr;
	free(p->d2[5]); p->d2[5] = nullptr;
	free(p->d2[6]); p->d2[6] = nullptr;
	free(p->d2[7]); p->d2[7] = nullptr;
	free(p->d4); p->d4 = nullptr;
	free(p->d5); p->d5 = nullptr;
	free(p->d6); p->d6 = nullptr;
	free(p->d7); p->d7 = nullptr;
	free(p->d8); p->d8 = nullptr;
	free(p->d9); p->d9 = nullptr;
	free(p->d10); p->d10 = nullptr;
	free(p->d11); p->d11 = nullptr;
	return tzpl_errNone;
}

tzpl_SErr u_reverb_v0_reset(u_reverb_v0* p) {
	u_reverb_v0_uninit(p);
	u_reverb_v0_init(p);
	return tzpl_errNone;
}

void u_reverb_v0_process(u_reverb_v0* p, i32 off, i32 n) {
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
	u8 pgd3 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[3].isConst[c];
		u32 v = p->ins[3].version[c];
		u8 d = !k ? 2 : (v != p->pgv3[c] ? 1 : 0);
		if (d > pgd3) pgd3 = d;
		p->pgv3[c] = k ? v : 0xffffffffu;
	}
	u8 pg0 = std::max<u8>({p->pg_first, pgd2});
	u8 pg1 = std::max<u8>({p->pg_first, pgd1});
	u8 pg2 = std::max<u8>({p->pg_first, pgd3});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	i32 pgS2 = pg2 == 2;
	if (pg1 == 2) {
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv32 = p->bk32;
	f32* __restrict r_bv69 = p->bk69;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f32* bv32 = r_bv32 + (bi) * pgS1 * 8;
		f32* bv69 = r_bv69 + (bi) * pgS1 * 8;

		// LOOP  7 [6] Block 8
		// SIMD 4x
		for (usize i = 0; i < 8; i += 4) {
			*(f32x4*)(&bv32[i]) = pow((f32x4)(0.001f), (*(f32x4*)(&p->c29[i]) / (f32x4)(in1[0]))); // 13 Rate
			*(f32x4*)(&bv69[i]) = pow((f32x4)(0.001f), (*(f32x4*)(&p->c66[i]) / (f32x4)(in1[0]))); // 21 Rate
		}

		}
	} else if (pg1 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv32 = p->bk32;
	f32* __restrict r_bv69 = p->bk69;
		f32* in1 = r_in1 + (bi) * 1;
		f32* bv32 = r_bv32 + (bi) * pgS1 * 8;
		f32* bv69 = r_bv69 + (bi) * pgS1 * 8;

		// LOOP  7 [6] Block 8
		// SIMD 4x
		for (usize i = 0; i < 8; i += 4) {
			*(f32x4*)(&bv32[i]) = pow((f32x4)(0.001f), (*(f32x4*)(&p->c29[i]) / (f32x4)(in1[0]))); // 13 Rate
			*(f32x4*)(&bv69[i]) = pow((f32x4)(0.001f), (*(f32x4*)(&p->c66[i]) / (f32x4)(in1[0]))); // 21 Rate
		}

	}
	{
	alignas(32) f32 l_d1[8]; std::memcpy(l_d1, p->d1, sizeof l_d1);
	alignas(32) f32 l_d3[8]; std::memcpy(l_d3, p->d3, sizeof l_d3);
	auto const l_v89 = p->v89;
	auto const l_v107 = p->v107;
	auto const l_v125 = p->v125;
	auto const l_v143 = p->v143;
	auto const l_v161 = p->v161;
	auto const l_v179 = p->v179;
	auto const l_v197 = p->v197;
	auto const l_v215 = p->v215;
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_bv32 = p->bk32;
	f32* __restrict r_bv69 = p->bk69;
	f32* __restrict r_v152 = p->bt152;
	f32* __restrict r_v224 = p->bt224;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32* in2 = r_in2 + (bi) * 1;
		f32* bv32 = r_bv32 + (bi) * pgS1 * 8;
		f32* bv69 = r_bv69 + (bi) * pgS1 * 8;
		f32& v152 = r_v152[bi];
		f32& v224 = r_v224[bi];

		// LOOP  2 [1 3] Audio 8
	f32 v22[8];
	f32 v36[8];
	f32 v59[8];
	f32 v73[8];

		// SIMD 4x
		for (usize i = 0; i < 8; i += 4) {
			*(f32x4*)(&v22[i]) = [&]() -> f32x4 { auto _off = *(f32x4*)(&p->v15[i]); _off[0] = tzpl_delay_time(_off[0]); u64 _di0 = u64(_off[0]); _off[1] = tzpl_delay_time(_off[1]); u64 _di1 = u64(_off[1]); _off[2] = tzpl_delay_time(_off[2]); u64 _di2 = u64(_off[2]); _off[3] = tzpl_delay_time(_off[3]); u64 _di3 = u64(_off[3]); f32x4 _s0 = f32x4{p->d0[i][(p->d0_wrpos - _di0) & p->d0_mask], p->d0[(i + 1)][(p->d0_wrpos - _di1) & p->d0_mask], p->d0[(i + 2)][(p->d0_wrpos - _di2) & p->d0_mask], p->d0[(i + 3)][(p->d0_wrpos - _di3) & p->d0_mask]}; f32x4 _s1 = f32x4{p->d0[i][(p->d0_wrpos - _di0 - 1) & p->d0_mask], p->d0[(i + 1)][(p->d0_wrpos - _di1 - 1) & p->d0_mask], p->d0[(i + 2)][(p->d0_wrpos - _di2 - 1) & p->d0_mask], p->d0[(i + 3)][(p->d0_wrpos - _di3 - 1) & p->d0_mask]}; f32x4 _frac = _off - trunc(_off); f32x4 _r = tzpl_interp_linear(_s0, _s1, _frac); if (p->d0_wrpos < _di0 + 1) _r[0] = 0; if (p->d0_wrpos < _di1 + 1) _r[1] = 0; if (p->d0_wrpos < _di2 + 1) _r[2] = 0; if (p->d0_wrpos < _di3 + 1) _r[3] = 0; return _r; }(); // 4 Temp
			*(f32x4*)(&v36[i]) = (*(f32x4*)(&v22[i]) + ((f32x4)(in2[0]) * (*(f32x4*)(&l_d1[i]) - *(f32x4*)(&v22[i])))); // 7 FanOut
			*(f32x4*)(&l_d1[i]) = *(f32x4*)(&v36[i]); // 8 DelayWrite
			*(f32x4*)(&v59[i]) = [&]() -> f32x4 { auto _off = *(f32x4*)(&p->v52[i]); _off[0] = tzpl_delay_time(_off[0]); u64 _di0 = u64(_off[0]); _off[1] = tzpl_delay_time(_off[1]); u64 _di1 = u64(_off[1]); _off[2] = tzpl_delay_time(_off[2]); u64 _di2 = u64(_off[2]); _off[3] = tzpl_delay_time(_off[3]); u64 _di3 = u64(_off[3]); f32x4 _s0 = f32x4{p->d2[i][(p->d2_wrpos - _di0) & p->d2_mask], p->d2[(i + 1)][(p->d2_wrpos - _di1) & p->d2_mask], p->d2[(i + 2)][(p->d2_wrpos - _di2) & p->d2_mask], p->d2[(i + 3)][(p->d2_wrpos - _di3) & p->d2_mask]}; f32x4 _s1 = f32x4{p->d2[i][(p->d2_wrpos - _di0 - 1) & p->d2_mask], p->d2[(i + 1)][(p->d2_wrpos - _di1 - 1) & p->d2_mask], p->d2[(i + 2)][(p->d2_wrpos - _di2 - 1) & p->d2_mask], p->d2[(i + 3)][(p->d2_wrpos - _di3 - 1) & p->d2_mask]}; f32x4 _frac = _off - trunc(_off); f32x4 _r = tzpl_interp_linear(_s0, _s1, _frac); if (p->d2_wrpos < _di0 + 1) _r[0] = 0; if (p->d2_wrpos < _di1 + 1) _r[1] = 0; if (p->d2_wrpos < _di2 + 1) _r[2] = 0; if (p->d2_wrpos < _di3 + 1) _r[3] = 0; return _r; }(); // 17 Temp
			*(f32x4*)(&v73[i]) = (*(f32x4*)(&v59[i]) + ((f32x4)(in2[0]) * (*(f32x4*)(&l_d3[i]) - *(f32x4*)(&v59[i])))); // 19 FanOut
			*(f32x4*)(&l_d3[i]) = *(f32x4*)(&v73[i]); // 20 DelayWrite
		}


		// LOOP  4 [0 2] Audio 1
		f32 v93 = tzpl_delay_none_z(p->d4, p->d4_wrpos, p->d4_mask, l_v89); // 24 FanOut
		f32 v41 = reduce_rows<8, 1>(0, v22, [](f32 z, f32 x){ return (z + x); }); // 26 SeparateLoop
		f32 v95 = ((v93 * 0.5f) + (v41 * 0.125f)); // 27 FanOut
		p->d4[p->d4_wrpos & p->d4_mask] = v95; // 28
		f32 v111 = tzpl_delay_none_z(p->d5, p->d5_wrpos, p->d5_mask, l_v107); // 30 FanOut
		f32 v113 = ((v111 * 0.5f) + (v93 - (0.5f * v95))); // 32 FanOut
		p->d5[p->d5_wrpos & p->d5_mask] = v113; // 33
		f32 v129 = tzpl_delay_none_z(p->d6, p->d6_wrpos, p->d6_mask, l_v125); // 35 FanOut
		f32 v131 = ((v129 * 0.5f) + (v111 - (0.5f * v113))); // 37 FanOut
		p->d6[p->d6_wrpos & p->d6_mask] = v131; // 38
		f32 v147 = tzpl_delay_none_z(p->d7, p->d7_wrpos, p->d7_mask, l_v143); // 40 FanOut
		f32 v149 = ((v147 * 0.5f) + (v129 - (0.5f * v131))); // 42 FanOut
		p->d7[p->d7_wrpos & p->d7_mask] = v149; // 43
		f32 v165 = tzpl_delay_none_z(p->d8, p->d8_wrpos, p->d8_mask, l_v161); // 45 FanOut
		f32 v78 = reduce_rows<8, 1>(0, v59, [](f32 z, f32 x){ return (z + x); }); // 47 SeparateLoop
		f32 v167 = ((v165 * 0.5f) + (v78 * 0.125f)); // 48 FanOut
		p->d8[p->d8_wrpos & p->d8_mask] = v167; // 49
		f32 v183 = tzpl_delay_none_z(p->d9, p->d9_wrpos, p->d9_mask, l_v179); // 51 FanOut
		f32 v185 = ((v183 * 0.5f) + (v165 - (0.5f * v167))); // 53 FanOut
		p->d9[p->d9_wrpos & p->d9_mask] = v185; // 54
		f32 v201 = tzpl_delay_none_z(p->d10, p->d10_wrpos, p->d10_mask, l_v197); // 56 FanOut
		f32 v203 = ((v201 * 0.5f) + (v183 - (0.5f * v185))); // 58 FanOut
		p->d10[p->d10_wrpos & p->d10_mask] = v203; // 59
		f32 v219 = tzpl_delay_none_z(p->d11, p->d11_wrpos, p->d11_mask, l_v215); // 61 FanOut
		f32 v221 = ((v219 * 0.5f) + (v201 - (0.5f * v203))); // 63 FanOut
		p->d11[p->d11_wrpos & p->d11_mask] = v221; // 64
		v152 = (v147 - (0.5f * v149)); // 66 Temp
		v224 = (v219 - (0.5f * v221)); // 67 Temp


		// LOOP  5 [4] Audio 1
		f32 v4 = in0[0]; // 10 SeparateLoop
		f32 v6 = (v4 * 0.4f); // 11 Broadcast


		// LOOP  8 [2 5 7] Audio 8
		// SIMD 4x
		for (usize i = 0; i < 8; i += 4) {
			f32x4 _dw0 = ((f32x4)(v6) + (*(f32x4*)(&bv32[i]) * *(f32x4*)(&v36[i]))); // 14 DelayWrite
			p->d0[i][p->d0_wrpos & p->d0_mask] = _dw0[0];
			p->d0[(i + 1)][p->d0_wrpos & p->d0_mask] = _dw0[1];
			p->d0[(i + 2)][p->d0_wrpos & p->d0_mask] = _dw0[2];
			p->d0[(i + 3)][p->d0_wrpos & p->d0_mask] = _dw0[3];
			f32x4 _dw2 = ((f32x4)(v6) + (*(f32x4*)(&bv69[i]) * *(f32x4*)(&v73[i]))); // 22 DelayWrite
			p->d2[i][p->d2_wrpos & p->d2_mask] = _dw2[0];
			p->d2[(i + 1)][p->d2_wrpos & p->d2_mask] = _dw2[1];
			p->d2[(i + 2)][p->d2_wrpos & p->d2_mask] = _dw2[2];
			p->d2[(i + 3)][p->d2_wrpos & p->d2_mask] = _dw2[3];
		}

		++p->d0_wrpos;
		++p->d2_wrpos;
		++p->d4_wrpos;
		++p->d5_wrpos;
		++p->d6_wrpos;
		++p->d7_wrpos;
		++p->d8_wrpos;
		++p->d9_wrpos;
		++p->d10_wrpos;
		++p->d11_wrpos;
	}
	std::memcpy(p->d1, l_d1, sizeof l_d1);
	std::memcpy(p->d3, l_d3, sizeof l_d3);
	}
	{
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_in3 = (f32*)p->ins[3].chans[0];
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f32* __restrict r_v152 = p->bt152;
	f32* __restrict r_v224 = p->bt224;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32* in3 = r_in3 + (bi) * 1;
		f32& v152 = r_v152[bi];
		f32& v224 = r_v224[bi];

		// LOOP 10 [4] Audio 2
	f32 v225[2];

		v225[0] = v152;
		v225[1] = v224;

		// LOOP 11 [4 9 10] Audio 2
		for (usize i = 0; i < 2; ++i) {
			r_out0[i][bi] = (in0[0] + (in3[0] * (v225[i] - in0[0]))); // 69 Sink outlet
		}

	}
	}
	u_reverb_v0_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_reverb_v0_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_reverb_v0_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_reverb_v0_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_reverb_v0_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_reverb_v0_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_reverb_v0_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_reverb_v0_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_reverb_v0";
	def.funs = u_reverb_v0_funs;
	def.num_ins = 4;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"decayTime", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {-30.0, 30.0, 2.5, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"damp", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.5, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"m", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.33, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_reverb_0

// ---- variant 1: u_reverb(2)
namespace tzplv_u_reverb_1 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_reverb_v1_funs;

typedef struct u_reverb_v1 {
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
	f32 c7[8];
	f32 c29[8];
	f32 c44[8];
	f32 c66[8];

	// ports: block buffers (maxBlock rows, interleaved)
	f32* bin0;
	f32* bin1;

	// instance variables
	f32 v89;
	f32 v107;
	f32 v125;
	f32 v143;
	f32 v161;
	f32 v179;
	f32 v197;
	f32 v215;
	f32 v15[8];
	f32 v52[8];

	// block buffers (maxBlock rows)
	f32* bk32;
	f32* bk69;
	f32* bt152;
	f32* bt224;

	// delays
	f32 *d0[8];
	f32 d1[8];
	f32 *d2[8];
	f32 d3[8];
	f32 *d4;
	f32 *d5;
	f32 *d6;
	f32 *d7;
	f32 *d8;
	f32 *d9;
	f32 *d10;
	f32 *d11;

	u64 d0_wrpos;
	u64 d0_mask;
	u64 d1_mask;
	u64 d2_wrpos;
	u64 d2_mask;
	u64 d3_mask;
	u64 d4_wrpos;
	u64 d4_mask;
	u64 d5_wrpos;
	u64 d5_mask;
	u64 d6_wrpos;
	u64 d6_mask;
	u64 d7_wrpos;
	u64 d7_mask;
	u64 d8_wrpos;
	u64 d8_mask;
	u64 d9_wrpos;
	u64 d9_mask;
	u64 d10_wrpos;
	u64 d10_mask;
	u64 d11_wrpos;
	u64 d11_mask;
	// parameter groups: cached source versions
	u32 pgv2[2];
	u32 pgv1[2];
	u32 pgv3[2];
	u8 pg_first;

} u_reverb_v1;

u_reverb_v1* u_reverb_v1_alloc(int32_t maxBlock) {
	u_reverb_v1* p = (u_reverb_v1*)calloc(1, sizeof(u_reverb_v1));
	p->funs = u_reverb_v1_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bin0 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bin1 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk32 = (f32*)calloc((size_t)maxBlock * 8, sizeof(f32));
	p->bk69 = (f32*)calloc((size_t)maxBlock * 8, sizeof(f32));
	p->bt152 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt224 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	return p;
}

tzpl_SErr u_reverb_v1_free(u_reverb_v1* p) {
	tzpl_SErr u_reverb_v1_uninit(u_reverb_v1* p);
	u_reverb_v1_uninit(p);
	free(p->bin0);
	free(p->bin1);
	free(p->bk32);
	free(p->bk69);
	free(p->bt152);
	free(p->bt224);
	free(p);
	return tzpl_errNone;
}

static inline void u_reverb_v1_gather(u_reverb_v1* p, i32 from, i32 count) {
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[0].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin0[i * 4 + c] = src[i];
	}
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[1].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin1[i * 4 + c] = src[i];
	}
}

static inline void u_reverb_v1_scatter(u_reverb_v1* p, i32 from, i32 count) {
}

tzpl_SErr u_reverb_v1_init(u_reverb_v1* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in0 = p->bin0; (void)in0;
	f32* in1 = p->bin1; (void)in1;
	static f32 k7[8] = {0.025306f, 0.026939f, 0.028956f, 0.030748f, 0.032244f, 0.033809f, 0.035306f, 0.036666f};
	memcpy(p->c7, k7, 8 * sizeof(f32));
	static f32 k29[8] = {0.025306f, 0.026939f, 0.028956f, 0.030748f, 0.032244f, 0.033809f, 0.035306f, 0.036666f};
	memcpy(p->c29, k29, 8 * sizeof(f32));
	static f32 k44[8] = {0.025828f, 0.02746f, 0.029478f, 0.03127f, 0.032766f, 0.034331f, 0.035828f, 0.037188f};
	memcpy(p->c44, k44, 8 * sizeof(f32));
	static f32 k66[8] = {0.025828f, 0.02746f, 0.029478f, 0.03127f, 0.032766f, 0.034331f, 0.035828f, 0.037188f};
	memcpy(p->c66, k66, 8 * sizeof(f32));

	// LOOP  0 [] Init 1
	f32 v8 = (f32)(p->fs); // 1 Broadcast
	f32 v12 = (0.04f * v8); // 2 Broadcast
	f32 v49 = (0.04f * v8); // 15 Broadcast
	p->v89 = (0.012608f * v8); // 23 Rate
	p->v107 = (0.01f * v8); // 29 Rate
	p->v125 = (0.007732f * v8); // 34 Rate
	p->v143 = (0.005102f * v8); // 39 Rate
	p->v161 = (0.013129f * v8); // 44 Rate
	p->v179 = (0.010522f * v8); // 50 Rate
	p->v197 = (0.008254f * v8); // 55 Rate
	p->v215 = (0.005624f * v8); // 60 Rate


	// LOOP  1 [0] Init 8
	// SIMD 4x
	for (usize i = 0; i < 8; i += 4) {
		*(f32x4*)(&p->v15[i]) = min(max((*(f32x4*)(&p->c7[i]) * (f32x4)(v8)), (f32x4)(2.0f)), (f32x4)(v12)); // 3 Rate
		*(f32x4*)(&p->v52[i]) = min(max((*(f32x4*)(&p->c44[i]) * (f32x4)(v8)), (f32x4)(2.0f)), (f32x4)(v49)); // 16 Rate
	}

	p->d0_wrpos = 0;
	u64 d0_size = nextPowerOfTwo(4+u64(ceil(((0.04f * (f32)(p->fs)) + 4.0f)))+u64(p->maxBlock));
	p->d0_mask = d0_size - 1;
	p->d0[0] = (f32*)calloc(d0_size, sizeof(f32));
	p->d0[1] = (f32*)calloc(d0_size, sizeof(f32));
	p->d0[2] = (f32*)calloc(d0_size, sizeof(f32));
	p->d0[3] = (f32*)calloc(d0_size, sizeof(f32));
	p->d0[4] = (f32*)calloc(d0_size, sizeof(f32));
	p->d0[5] = (f32*)calloc(d0_size, sizeof(f32));
	p->d0[6] = (f32*)calloc(d0_size, sizeof(f32));
	p->d0[7] = (f32*)calloc(d0_size, sizeof(f32));
	p->d2_wrpos = 0;
	u64 d2_size = nextPowerOfTwo(4+u64(ceil(((0.04f * (f32)(p->fs)) + 4.0f)))+u64(p->maxBlock));
	p->d2_mask = d2_size - 1;
	p->d2[0] = (f32*)calloc(d2_size, sizeof(f32));
	p->d2[1] = (f32*)calloc(d2_size, sizeof(f32));
	p->d2[2] = (f32*)calloc(d2_size, sizeof(f32));
	p->d2[3] = (f32*)calloc(d2_size, sizeof(f32));
	p->d2[4] = (f32*)calloc(d2_size, sizeof(f32));
	p->d2[5] = (f32*)calloc(d2_size, sizeof(f32));
	p->d2[6] = (f32*)calloc(d2_size, sizeof(f32));
	p->d2[7] = (f32*)calloc(d2_size, sizeof(f32));
	p->d4_wrpos = 0;
	u64 d4_size = nextPowerOfTwo(4+u64(ceil((0.012608f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d4_mask = d4_size - 1;
	p->d4 = (f32*)calloc(d4_size, sizeof(f32));
	p->d5_wrpos = 0;
	u64 d5_size = nextPowerOfTwo(4+u64(ceil((0.01f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d5_mask = d5_size - 1;
	p->d5 = (f32*)calloc(d5_size, sizeof(f32));
	p->d6_wrpos = 0;
	u64 d6_size = nextPowerOfTwo(4+u64(ceil((0.007732f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d6_mask = d6_size - 1;
	p->d6 = (f32*)calloc(d6_size, sizeof(f32));
	p->d7_wrpos = 0;
	u64 d7_size = nextPowerOfTwo(4+u64(ceil((0.005102f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d7_mask = d7_size - 1;
	p->d7 = (f32*)calloc(d7_size, sizeof(f32));
	p->d8_wrpos = 0;
	u64 d8_size = nextPowerOfTwo(4+u64(ceil((0.013129f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d8_mask = d8_size - 1;
	p->d8 = (f32*)calloc(d8_size, sizeof(f32));
	p->d9_wrpos = 0;
	u64 d9_size = nextPowerOfTwo(4+u64(ceil((0.010522f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d9_mask = d9_size - 1;
	p->d9 = (f32*)calloc(d9_size, sizeof(f32));
	p->d10_wrpos = 0;
	u64 d10_size = nextPowerOfTwo(4+u64(ceil((0.008254f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d10_mask = d10_size - 1;
	p->d10 = (f32*)calloc(d10_size, sizeof(f32));
	p->d11_wrpos = 0;
	u64 d11_size = nextPowerOfTwo(4+u64(ceil((0.005624f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d11_mask = d11_size - 1;
	p->d11 = (f32*)calloc(d11_size, sizeof(f32));
	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	memset(p->pgv3, 0xff, sizeof(p->pgv3));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_reverb_v1_uninit(u_reverb_v1* p) {
	free(p->d0[0]); p->d0[0] = nullptr;
	free(p->d0[1]); p->d0[1] = nullptr;
	free(p->d0[2]); p->d0[2] = nullptr;
	free(p->d0[3]); p->d0[3] = nullptr;
	free(p->d0[4]); p->d0[4] = nullptr;
	free(p->d0[5]); p->d0[5] = nullptr;
	free(p->d0[6]); p->d0[6] = nullptr;
	free(p->d0[7]); p->d0[7] = nullptr;
	free(p->d2[0]); p->d2[0] = nullptr;
	free(p->d2[1]); p->d2[1] = nullptr;
	free(p->d2[2]); p->d2[2] = nullptr;
	free(p->d2[3]); p->d2[3] = nullptr;
	free(p->d2[4]); p->d2[4] = nullptr;
	free(p->d2[5]); p->d2[5] = nullptr;
	free(p->d2[6]); p->d2[6] = nullptr;
	free(p->d2[7]); p->d2[7] = nullptr;
	free(p->d4); p->d4 = nullptr;
	free(p->d5); p->d5 = nullptr;
	free(p->d6); p->d6 = nullptr;
	free(p->d7); p->d7 = nullptr;
	free(p->d8); p->d8 = nullptr;
	free(p->d9); p->d9 = nullptr;
	free(p->d10); p->d10 = nullptr;
	free(p->d11); p->d11 = nullptr;
	return tzpl_errNone;
}

tzpl_SErr u_reverb_v1_reset(u_reverb_v1* p) {
	u_reverb_v1_uninit(p);
	u_reverb_v1_init(p);
	return tzpl_errNone;
}

void u_reverb_v1_process(u_reverb_v1* p, i32 off, i32 n) {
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
	u8 pgd3 = 0;
	for (int c = 0; c < 2; ++c) {
		bool k = p->ins[3].isConst[c];
		u32 v = p->ins[3].version[c];
		u8 d = !k ? 2 : (v != p->pgv3[c] ? 1 : 0);
		if (d > pgd3) pgd3 = d;
		p->pgv3[c] = k ? v : 0xffffffffu;
	}
	u8 pg0 = std::max<u8>({p->pg_first, pgd2});
	u8 pg1 = std::max<u8>({p->pg_first, pgd1});
	u8 pg2 = std::max<u8>({p->pg_first, pgd3});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	i32 pgS2 = pg2 == 2;
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[0].chans[c];
		for (i32 i = off; i < off + n; ++i) p->bin0[i * 4 + c] = src[i];
	}
	if (p->pg_first || pgd1) for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[1].chans[c];
		for (i32 i = off; i < off + n; ++i) p->bin1[i * 4 + c] = src[i];
	}
	if (pg1 == 2) {
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv32 = p->bk32;
	f32* __restrict r_bv69 = p->bk69;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 4;
		f32* bv32 = r_bv32 + (bi) * pgS1 * 8;
		f32* bv69 = r_bv69 + (bi) * pgS1 * 8;

		// LOOP  7 [6] Block 8
		// SIMD 4x
		for (usize i = 0; i < 8; i += 4) {
			*(f32x4*)(&bv32[i]) = pow((f32x4)(0.001f), (*(f32x4*)(&p->c29[i]) / f32x4{in1[((i + 0) % 2)], in1[((i + 1) % 2)], in1[((i + 2) % 2)], in1[((i + 3) % 2)]})); // 13 Rate
			*(f32x4*)(&bv69[i]) = pow((f32x4)(0.001f), (*(f32x4*)(&p->c66[i]) / f32x4{in1[((i + 0) % 2)], in1[((i + 1) % 2)], in1[((i + 2) % 2)], in1[((i + 3) % 2)]})); // 21 Rate
		}

		}
	} else if (pg1 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv32 = p->bk32;
	f32* __restrict r_bv69 = p->bk69;
		f32* in1 = r_in1 + (bi) * 4;
		f32* bv32 = r_bv32 + (bi) * pgS1 * 8;
		f32* bv69 = r_bv69 + (bi) * pgS1 * 8;

		// LOOP  7 [6] Block 8
		// SIMD 4x
		for (usize i = 0; i < 8; i += 4) {
			*(f32x4*)(&bv32[i]) = pow((f32x4)(0.001f), (*(f32x4*)(&p->c29[i]) / f32x4{in1[((i + 0) % 2)], in1[((i + 1) % 2)], in1[((i + 2) % 2)], in1[((i + 3) % 2)]})); // 13 Rate
			*(f32x4*)(&bv69[i]) = pow((f32x4)(0.001f), (*(f32x4*)(&p->c66[i]) / f32x4{in1[((i + 0) % 2)], in1[((i + 1) % 2)], in1[((i + 2) % 2)], in1[((i + 3) % 2)]})); // 21 Rate
		}

	}
	{
	alignas(32) f32 l_d1[8]; std::memcpy(l_d1, p->d1, sizeof l_d1);
	alignas(32) f32 l_d3[8]; std::memcpy(l_d3, p->d3, sizeof l_d3);
	auto const l_v89 = p->v89;
	auto const l_v107 = p->v107;
	auto const l_v125 = p->v125;
	auto const l_v143 = p->v143;
	auto const l_v161 = p->v161;
	auto const l_v179 = p->v179;
	auto const l_v197 = p->v197;
	auto const l_v215 = p->v215;
	f32* __restrict r_in0 = p->bin0;
	f32* const* __restrict r_in2 = (f32* const*)p->ins[2].chans;
	f32* __restrict r_bv32 = p->bk32;
	f32* __restrict r_bv69 = p->bk69;
	f32* __restrict r_v152 = p->bt152;
	f32* __restrict r_v224 = p->bt224;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 4;
		f32* bv32 = r_bv32 + (bi) * pgS1 * 8;
		f32* bv69 = r_bv69 + (bi) * pgS1 * 8;
		f32& v152 = r_v152[bi];
		f32& v224 = r_v224[bi];

		// LOOP  2 [1 3] Audio 8
	f32 v22[8];
	f32 v36[8];
	f32 v59[8];
	f32 v73[8];

		// SIMD 4x
		for (usize i = 0; i < 8; i += 4) {
			*(f32x4*)(&v22[i]) = [&]() -> f32x4 { auto _off = *(f32x4*)(&p->v15[i]); _off[0] = tzpl_delay_time(_off[0]); u64 _di0 = u64(_off[0]); _off[1] = tzpl_delay_time(_off[1]); u64 _di1 = u64(_off[1]); _off[2] = tzpl_delay_time(_off[2]); u64 _di2 = u64(_off[2]); _off[3] = tzpl_delay_time(_off[3]); u64 _di3 = u64(_off[3]); f32x4 _s0 = f32x4{p->d0[i][(p->d0_wrpos - _di0) & p->d0_mask], p->d0[(i + 1)][(p->d0_wrpos - _di1) & p->d0_mask], p->d0[(i + 2)][(p->d0_wrpos - _di2) & p->d0_mask], p->d0[(i + 3)][(p->d0_wrpos - _di3) & p->d0_mask]}; f32x4 _s1 = f32x4{p->d0[i][(p->d0_wrpos - _di0 - 1) & p->d0_mask], p->d0[(i + 1)][(p->d0_wrpos - _di1 - 1) & p->d0_mask], p->d0[(i + 2)][(p->d0_wrpos - _di2 - 1) & p->d0_mask], p->d0[(i + 3)][(p->d0_wrpos - _di3 - 1) & p->d0_mask]}; f32x4 _frac = _off - trunc(_off); f32x4 _r = tzpl_interp_linear(_s0, _s1, _frac); if (p->d0_wrpos < _di0 + 1) _r[0] = 0; if (p->d0_wrpos < _di1 + 1) _r[1] = 0; if (p->d0_wrpos < _di2 + 1) _r[2] = 0; if (p->d0_wrpos < _di3 + 1) _r[3] = 0; return _r; }(); // 4 Temp
			*(f32x4*)(&v36[i]) = (*(f32x4*)(&v22[i]) + (f32x4{r_in2[((i + 0) % 2)][bi], r_in2[((i + 1) % 2)][bi], r_in2[((i + 2) % 2)][bi], r_in2[((i + 3) % 2)][bi]} * (*(f32x4*)(&l_d1[i]) - *(f32x4*)(&v22[i])))); // 7 FanOut
			*(f32x4*)(&l_d1[i]) = *(f32x4*)(&v36[i]); // 8 DelayWrite
			*(f32x4*)(&v59[i]) = [&]() -> f32x4 { auto _off = *(f32x4*)(&p->v52[i]); _off[0] = tzpl_delay_time(_off[0]); u64 _di0 = u64(_off[0]); _off[1] = tzpl_delay_time(_off[1]); u64 _di1 = u64(_off[1]); _off[2] = tzpl_delay_time(_off[2]); u64 _di2 = u64(_off[2]); _off[3] = tzpl_delay_time(_off[3]); u64 _di3 = u64(_off[3]); f32x4 _s0 = f32x4{p->d2[i][(p->d2_wrpos - _di0) & p->d2_mask], p->d2[(i + 1)][(p->d2_wrpos - _di1) & p->d2_mask], p->d2[(i + 2)][(p->d2_wrpos - _di2) & p->d2_mask], p->d2[(i + 3)][(p->d2_wrpos - _di3) & p->d2_mask]}; f32x4 _s1 = f32x4{p->d2[i][(p->d2_wrpos - _di0 - 1) & p->d2_mask], p->d2[(i + 1)][(p->d2_wrpos - _di1 - 1) & p->d2_mask], p->d2[(i + 2)][(p->d2_wrpos - _di2 - 1) & p->d2_mask], p->d2[(i + 3)][(p->d2_wrpos - _di3 - 1) & p->d2_mask]}; f32x4 _frac = _off - trunc(_off); f32x4 _r = tzpl_interp_linear(_s0, _s1, _frac); if (p->d2_wrpos < _di0 + 1) _r[0] = 0; if (p->d2_wrpos < _di1 + 1) _r[1] = 0; if (p->d2_wrpos < _di2 + 1) _r[2] = 0; if (p->d2_wrpos < _di3 + 1) _r[3] = 0; return _r; }(); // 17 Temp
			*(f32x4*)(&v73[i]) = (*(f32x4*)(&v59[i]) + (f32x4{r_in2[((i + 0) % 2)][bi], r_in2[((i + 1) % 2)][bi], r_in2[((i + 2) % 2)][bi], r_in2[((i + 3) % 2)][bi]} * (*(f32x4*)(&l_d3[i]) - *(f32x4*)(&v59[i])))); // 19 FanOut
			*(f32x4*)(&l_d3[i]) = *(f32x4*)(&v73[i]); // 20 DelayWrite
		}


		// LOOP  4 [] Audio 2
		for (usize i = 0; i < 2; ++i) {
		}


		// LOOP  5 [0 2 4] Audio 1
		f32 v4 = reduce_rows<2, 1>(0, in0, [](f32 z, f32 x){ return (z + x); }); // 10 SeparateLoop
		f32 v6 = (v4 * 0.4f); // 11 Broadcast
		f32 v93 = tzpl_delay_none_z(p->d4, p->d4_wrpos, p->d4_mask, l_v89); // 24 FanOut
		f32 v41 = reduce_rows<8, 1>(0, v22, [](f32 z, f32 x){ return (z + x); }); // 26 SeparateLoop
		f32 v95 = ((v93 * 0.5f) + (v41 * 0.125f)); // 27 FanOut
		p->d4[p->d4_wrpos & p->d4_mask] = v95; // 28
		f32 v111 = tzpl_delay_none_z(p->d5, p->d5_wrpos, p->d5_mask, l_v107); // 30 FanOut
		f32 v113 = ((v111 * 0.5f) + (v93 - (0.5f * v95))); // 32 FanOut
		p->d5[p->d5_wrpos & p->d5_mask] = v113; // 33
		f32 v129 = tzpl_delay_none_z(p->d6, p->d6_wrpos, p->d6_mask, l_v125); // 35 FanOut
		f32 v131 = ((v129 * 0.5f) + (v111 - (0.5f * v113))); // 37 FanOut
		p->d6[p->d6_wrpos & p->d6_mask] = v131; // 38
		f32 v147 = tzpl_delay_none_z(p->d7, p->d7_wrpos, p->d7_mask, l_v143); // 40 FanOut
		f32 v149 = ((v147 * 0.5f) + (v129 - (0.5f * v131))); // 42 FanOut
		p->d7[p->d7_wrpos & p->d7_mask] = v149; // 43
		f32 v165 = tzpl_delay_none_z(p->d8, p->d8_wrpos, p->d8_mask, l_v161); // 45 FanOut
		f32 v78 = reduce_rows<8, 1>(0, v59, [](f32 z, f32 x){ return (z + x); }); // 47 SeparateLoop
		f32 v167 = ((v165 * 0.5f) + (v78 * 0.125f)); // 48 FanOut
		p->d8[p->d8_wrpos & p->d8_mask] = v167; // 49
		f32 v183 = tzpl_delay_none_z(p->d9, p->d9_wrpos, p->d9_mask, l_v179); // 51 FanOut
		f32 v185 = ((v183 * 0.5f) + (v165 - (0.5f * v167))); // 53 FanOut
		p->d9[p->d9_wrpos & p->d9_mask] = v185; // 54
		f32 v201 = tzpl_delay_none_z(p->d10, p->d10_wrpos, p->d10_mask, l_v197); // 56 FanOut
		f32 v203 = ((v201 * 0.5f) + (v183 - (0.5f * v185))); // 58 FanOut
		p->d10[p->d10_wrpos & p->d10_mask] = v203; // 59
		f32 v219 = tzpl_delay_none_z(p->d11, p->d11_wrpos, p->d11_mask, l_v215); // 61 FanOut
		f32 v221 = ((v219 * 0.5f) + (v201 - (0.5f * v203))); // 63 FanOut
		p->d11[p->d11_wrpos & p->d11_mask] = v221; // 64
		v152 = (v147 - (0.5f * v149)); // 66 Temp
		v224 = (v219 - (0.5f * v221)); // 67 Temp


		// LOOP  8 [2 5 7] Audio 8
		// SIMD 4x
		for (usize i = 0; i < 8; i += 4) {
			f32x4 _dw0 = ((f32x4)(v6) + (*(f32x4*)(&bv32[i]) * *(f32x4*)(&v36[i]))); // 14 DelayWrite
			p->d0[i][p->d0_wrpos & p->d0_mask] = _dw0[0];
			p->d0[(i + 1)][p->d0_wrpos & p->d0_mask] = _dw0[1];
			p->d0[(i + 2)][p->d0_wrpos & p->d0_mask] = _dw0[2];
			p->d0[(i + 3)][p->d0_wrpos & p->d0_mask] = _dw0[3];
			f32x4 _dw2 = ((f32x4)(v6) + (*(f32x4*)(&bv69[i]) * *(f32x4*)(&v73[i]))); // 22 DelayWrite
			p->d2[i][p->d2_wrpos & p->d2_mask] = _dw2[0];
			p->d2[(i + 1)][p->d2_wrpos & p->d2_mask] = _dw2[1];
			p->d2[(i + 2)][p->d2_wrpos & p->d2_mask] = _dw2[2];
			p->d2[(i + 3)][p->d2_wrpos & p->d2_mask] = _dw2[3];
		}

		++p->d0_wrpos;
		++p->d2_wrpos;
		++p->d4_wrpos;
		++p->d5_wrpos;
		++p->d6_wrpos;
		++p->d7_wrpos;
		++p->d8_wrpos;
		++p->d9_wrpos;
		++p->d10_wrpos;
		++p->d11_wrpos;
	}
	std::memcpy(p->d1, l_d1, sizeof l_d1);
	std::memcpy(p->d3, l_d3, sizeof l_d3);
	}
	{
	f32* __restrict r_in0 = p->bin0;
	f32* const* __restrict r_in3 = (f32* const*)p->ins[3].chans;
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f32* __restrict r_v152 = p->bt152;
	f32* __restrict r_v224 = p->bt224;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 4;
		f32& v152 = r_v152[bi];
		f32& v224 = r_v224[bi];

		// LOOP 10 [5] Audio 2
	f32 v225[2];

		v225[0] = v152;
		v225[1] = v224;

		// LOOP 11 [4 9 10] Audio 2
		for (usize i = 0; i < 2; ++i) {
			r_out0[i][bi] = (in0[i] + (r_in3[i][bi] * (v225[i] - in0[i]))); // 69 Sink outlet
		}

	}
	}
	u_reverb_v1_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_reverb_v1_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_reverb_v1_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_reverb_v1_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_reverb_v1_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_reverb_v1_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_reverb_v1_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_reverb_v1_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_reverb_v1";
	def.funs = u_reverb_v1_funs;
	def.num_ins = 4;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"decayTime", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {-30.0, 30.0, 2.5, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"damp", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.5, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"m", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.33, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_reverb_1

// ---- the general body: any other arguments
namespace tzplv_u_reverb_g {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_reverb_g_funs;

typedef struct u_reverb_g {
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
	f32 c7[8];
	f32 c29[8];
	f32 c44[8];
	f32 c66[8];

	// ports: block buffers (maxBlock rows, interleaved)
	f32* bin0;
	f32* bin1;
	f32* bin2;
	f32* bin3;
	f32* bout0;

	// instance variables
	f32 v89;
	f32 v107;
	f32 v125;
	f32 v143;
	f32 v161;
	f32 v179;
	f32 v197;
	f32 v215;
	f32 v15[8];
	f32 v52[8];

	// block buffers (maxBlock rows)
	f32* bk32;
	f32* bk69;
	f32* bt152;
	f32* bt224;

	// delays
	f32** d0;
	f32* d1;
	f32** d2;
	f32* d3;
	f32 *d4;
	f32 *d5;
	f32 *d6;
	f32 *d7;
	f32 *d8;
	f32 *d9;
	f32 *d10;
	f32 *d11;

	u64 d0_wrpos;
	u64 d0_mask;
	u64 d1_mask;
	u64 d2_wrpos;
	u64 d2_mask;
	u64 d3_mask;
	u64 d4_wrpos;
	u64 d4_mask;
	u64 d5_wrpos;
	u64 d5_mask;
	u64 d6_wrpos;
	u64 d6_mask;
	u64 d7_wrpos;
	u64 d7_mask;
	u64 d8_wrpos;
	u64 d8_mask;
	u64 d9_wrpos;
	u64 d9_mask;
	u64 d10_wrpos;
	u64 d10_mask;
	u64 d11_wrpos;
	u64 d11_mask;
	// parameter groups: cached source versions
	u32* pgv2;
	u32* pgv1;
	u32* pgv3;
	u8 pg_first;

	// sizes that depend on the arguments, and each rounded up to 4
	i32 nd0, nd0p; // lcm(8, chans)
	i32 nd1, nd1p; // chans
	i32 nd2, nd2p; // lcm(2, chans)
	int* bm0; // chans -> lcm(8, chans)
	f32* s_v22;
	f32* s_v36;
	f32* s_v59;
	f32* s_v73;
	int* bm1; // chans -> lcm(2, chans)

} u_reverb_g;

static void u_reverb_g_release(u_reverb_g* p) {
	free(p->bin0);
	free(p->bin1);
	free(p->bin2);
	free(p->bin3);
	free(p->bout0);
	free(p->bk32);
	free(p->bk69);
	free(p->bt152);
	free(p->bt224);
	free(p->d0);
	free(p->d1);
	free(p->d2);
	free(p->d3);
	free(p->pgv2);
	free(p->pgv1);
	free(p->pgv3);
	free(p->bm0);
	free(p->s_v22);
	free(p->s_v36);
	free(p->s_v59);
	free(p->s_v73);
	free(p->bm1);
	free(p);
}

u_reverb_g* u_reverb_g_allocArgs(int32_t maxBlock, const int64_t* a) {
	u_reverb_g* p = (u_reverb_g*)calloc(1, sizeof(u_reverb_g));
	if (!p) return nullptr;
	p->funs = u_reverb_g_funs;
	p->nd0 = (i32)(dim_lcm(8, a[0])); p->nd0p = (p->nd0 + 3) & ~3; // lcm(8, chans)
	p->nd1 = (i32)(a[0]); p->nd1p = (p->nd1 + 3) & ~3; // chans
	p->nd2 = (i32)(dim_lcm(2, a[0])); p->nd2p = (p->nd2 + 3) & ~3; // lcm(2, chans)
	if (maxBlock < 1) maxBlock = 1;
	bool ok = true;
	ok &= (p->bin0 = (f32*)calloc((size_t)maxBlock * p->nd1p, sizeof(f32))) != nullptr;
	ok &= (p->bin1 = (f32*)calloc((size_t)maxBlock * p->nd1p, sizeof(f32))) != nullptr;
	ok &= (p->bin2 = (f32*)calloc((size_t)maxBlock * p->nd1p, sizeof(f32))) != nullptr;
	ok &= (p->bin3 = (f32*)calloc((size_t)maxBlock * p->nd1p, sizeof(f32))) != nullptr;
	ok &= (p->bout0 = (f32*)calloc((size_t)maxBlock * p->nd2p, sizeof(f32))) != nullptr;
	ok &= (p->bk32 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk69 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bt152 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32))) != nullptr;
	ok &= (p->bt224 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32))) != nullptr;
	ok &= (p->d0 = (decltype(p->d0))voice_calloc((size_t)(p->nd0p), sizeof(*p->d0))) != nullptr;
	ok &= (p->d1 = (decltype(p->d1))voice_calloc((size_t)(p->nd0p), sizeof(*p->d1))) != nullptr;
	ok &= (p->d2 = (decltype(p->d2))voice_calloc((size_t)(p->nd0p), sizeof(*p->d2))) != nullptr;
	ok &= (p->d3 = (decltype(p->d3))voice_calloc((size_t)(p->nd0p), sizeof(*p->d3))) != nullptr;
	ok &= (p->pgv2 = (decltype(p->pgv2))voice_calloc((size_t)(p->nd1), sizeof(*p->pgv2))) != nullptr;
	ok &= (p->pgv1 = (decltype(p->pgv1))voice_calloc((size_t)(p->nd1), sizeof(*p->pgv1))) != nullptr;
	ok &= (p->pgv3 = (decltype(p->pgv3))voice_calloc((size_t)(p->nd1), sizeof(*p->pgv3))) != nullptr;
	ok &= (p->bm0 = (decltype(p->bm0))voice_calloc((size_t)(p->nd0p), sizeof(*p->bm0))) != nullptr;
	ok &= (p->s_v22 = (decltype(p->s_v22))voice_calloc((size_t)(p->nd0p), sizeof(*p->s_v22))) != nullptr;
	ok &= (p->s_v36 = (decltype(p->s_v36))voice_calloc((size_t)(p->nd0p), sizeof(*p->s_v36))) != nullptr;
	ok &= (p->s_v59 = (decltype(p->s_v59))voice_calloc((size_t)(p->nd0p), sizeof(*p->s_v59))) != nullptr;
	ok &= (p->s_v73 = (decltype(p->s_v73))voice_calloc((size_t)(p->nd0p), sizeof(*p->s_v73))) != nullptr;
	ok &= (p->bm1 = (decltype(p->bm1))voice_calloc((size_t)(p->nd2p), sizeof(*p->bm1))) != nullptr;
	if (!ok) { u_reverb_g_release(p); return nullptr; }
	{ const int sd[4] = {1, 1, 1, p->nd1}; const int dd[4] = {1, 1, 1, p->nd0}; broadcast_map(p->bm0, sd, dd, p->nd0); }
	{ const int sd[4] = {1, 1, 1, p->nd1}; const int dd[4] = {1, 1, 1, p->nd2}; broadcast_map(p->bm1, sd, dd, p->nd2); }
	return p;
}

u_reverb_g* u_reverb_g_alloc(int32_t maxBlock) {
	const int64_t a[1] = {1};
	return u_reverb_g_allocArgs(maxBlock, a);
}

tzpl_SErr u_reverb_g_free(u_reverb_g* p) {
	tzpl_SErr u_reverb_g_uninit(u_reverb_g* p);
	u_reverb_g_uninit(p);
	u_reverb_g_release(p);
	return tzpl_errNone;
}

static inline void u_reverb_g_gather(u_reverb_g* p, i32 from, i32 count) {
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd1, p->nd1p, from, count, p->bin0);
	tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd1, p->nd1p, from, count, p->bin1);
	tzpl::dsp::portToBlock((f32* const*)p->ins[2].chans, p->nd1, p->nd1p, from, count, p->bin2);
	tzpl::dsp::portToBlock((f32* const*)p->ins[3].chans, p->nd1, p->nd1p, from, count, p->bin3);
}

static inline void u_reverb_g_scatter(u_reverb_g* p, i32 from, i32 count) {
	tzpl::dsp::blockToPort(p->bout0, p->nd2, p->nd2p, (f32* const*)p->outs[0].chans, from, count);
}

tzpl_SErr u_reverb_g_init(u_reverb_g* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in0 = p->bin0; (void)in0;
	f32* in1 = p->bin1; (void)in1;
	f32* in2 = p->bin2; (void)in2;
	f32* in3 = p->bin3; (void)in3;
	static f32 k7[8] = {0.025306f, 0.026939f, 0.028956f, 0.030748f, 0.032244f, 0.033809f, 0.035306f, 0.036666f};
	memcpy(p->c7, k7, 8 * sizeof(f32));
	static f32 k29[8] = {0.025306f, 0.026939f, 0.028956f, 0.030748f, 0.032244f, 0.033809f, 0.035306f, 0.036666f};
	memcpy(p->c29, k29, 8 * sizeof(f32));
	static f32 k44[8] = {0.025828f, 0.02746f, 0.029478f, 0.03127f, 0.032766f, 0.034331f, 0.035828f, 0.037188f};
	memcpy(p->c44, k44, 8 * sizeof(f32));
	static f32 k66[8] = {0.025828f, 0.02746f, 0.029478f, 0.03127f, 0.032766f, 0.034331f, 0.035828f, 0.037188f};
	memcpy(p->c66, k66, 8 * sizeof(f32));

	// LOOP  0 [] Init 1
	f32 v8 = (f32)(p->fs); // 1 Broadcast
	f32 v12 = (0.04f * v8); // 2 Broadcast
	f32 v49 = (0.04f * v8); // 15 Broadcast
	p->v89 = (0.012608f * v8); // 23 Rate
	p->v107 = (0.01f * v8); // 29 Rate
	p->v125 = (0.007732f * v8); // 34 Rate
	p->v143 = (0.005102f * v8); // 39 Rate
	p->v161 = (0.013129f * v8); // 44 Rate
	p->v179 = (0.010522f * v8); // 50 Rate
	p->v197 = (0.008254f * v8); // 55 Rate
	p->v215 = (0.005624f * v8); // 60 Rate


	// LOOP  1 [0] Init 8
	// SIMD 4x
	for (usize i = 0; i < 8; i += 4) {
		*(f32x4*)(&p->v15[i]) = min(max((*(f32x4*)(&p->c7[i]) * (f32x4)(v8)), (f32x4)(2.0f)), (f32x4)(v12)); // 3 Rate
		*(f32x4*)(&p->v52[i]) = min(max((*(f32x4*)(&p->c44[i]) * (f32x4)(v8)), (f32x4)(2.0f)), (f32x4)(v49)); // 16 Rate
	}

	p->d0_wrpos = 0;
	u64 d0_size = nextPowerOfTwo(4+u64(ceil(((0.04f * (f32)(p->fs)) + 4.0f)))+u64(p->maxBlock));
	p->d0_mask = d0_size - 1;
	for (int c = 0; c < p->nd0p; ++c) p->d0[c] = c <= p->nd0 ? (f32*)calloc(d0_size, sizeof(f32)) : p->d0[p->nd0];
	p->d2_wrpos = 0;
	u64 d2_size = nextPowerOfTwo(4+u64(ceil(((0.04f * (f32)(p->fs)) + 4.0f)))+u64(p->maxBlock));
	p->d2_mask = d2_size - 1;
	for (int c = 0; c < p->nd0p; ++c) p->d2[c] = c <= p->nd0 ? (f32*)calloc(d2_size, sizeof(f32)) : p->d2[p->nd0];
	p->d4_wrpos = 0;
	u64 d4_size = nextPowerOfTwo(4+u64(ceil((0.012608f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d4_mask = d4_size - 1;
	p->d4 = (f32*)calloc(d4_size, sizeof(f32));
	p->d5_wrpos = 0;
	u64 d5_size = nextPowerOfTwo(4+u64(ceil((0.01f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d5_mask = d5_size - 1;
	p->d5 = (f32*)calloc(d5_size, sizeof(f32));
	p->d6_wrpos = 0;
	u64 d6_size = nextPowerOfTwo(4+u64(ceil((0.007732f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d6_mask = d6_size - 1;
	p->d6 = (f32*)calloc(d6_size, sizeof(f32));
	p->d7_wrpos = 0;
	u64 d7_size = nextPowerOfTwo(4+u64(ceil((0.005102f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d7_mask = d7_size - 1;
	p->d7 = (f32*)calloc(d7_size, sizeof(f32));
	p->d8_wrpos = 0;
	u64 d8_size = nextPowerOfTwo(4+u64(ceil((0.013129f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d8_mask = d8_size - 1;
	p->d8 = (f32*)calloc(d8_size, sizeof(f32));
	p->d9_wrpos = 0;
	u64 d9_size = nextPowerOfTwo(4+u64(ceil((0.010522f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d9_mask = d9_size - 1;
	p->d9 = (f32*)calloc(d9_size, sizeof(f32));
	p->d10_wrpos = 0;
	u64 d10_size = nextPowerOfTwo(4+u64(ceil((0.008254f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d10_mask = d10_size - 1;
	p->d10 = (f32*)calloc(d10_size, sizeof(f32));
	p->d11_wrpos = 0;
	u64 d11_size = nextPowerOfTwo(4+u64(ceil((0.005624f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d11_mask = d11_size - 1;
	p->d11 = (f32*)calloc(d11_size, sizeof(f32));
	memset(p->pgv2, 0xff, sizeof(u32) * (size_t)p->nd1);
	memset(p->pgv1, 0xff, sizeof(u32) * (size_t)p->nd1);
	memset(p->pgv3, 0xff, sizeof(u32) * (size_t)p->nd1);
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_reverb_g_uninit(u_reverb_g* p) {
	for (int c = 0; c < p->nd0p; ++c) { if (c <= p->nd0) free(p->d0[c]); p->d0[c] = nullptr; }
	for (int c = 0; c < p->nd0p; ++c) { if (c <= p->nd0) free(p->d2[c]); p->d2[c] = nullptr; }
	free(p->d4); p->d4 = nullptr;
	free(p->d5); p->d5 = nullptr;
	free(p->d6); p->d6 = nullptr;
	free(p->d7); p->d7 = nullptr;
	free(p->d8); p->d8 = nullptr;
	free(p->d9); p->d9 = nullptr;
	free(p->d10); p->d10 = nullptr;
	free(p->d11); p->d11 = nullptr;
	return tzpl_errNone;
}

tzpl_SErr u_reverb_g_reset(u_reverb_g* p) {
	u_reverb_g_uninit(p);
	u_reverb_g_init(p);
	return tzpl_errNone;
}

void u_reverb_g_process(u_reverb_g* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	// parameter groups: 0 cached, 1 compute once, 2 every sample
	u8 pgd2 = 0;
	for (int c = 0; c < p->nd1; ++c) {
		bool k = p->ins[2].isConst[c];
		u32 v = p->ins[2].version[c];
		u8 d = !k ? 2 : (v != p->pgv2[c] ? 1 : 0);
		if (d > pgd2) pgd2 = d;
		p->pgv2[c] = k ? v : 0xffffffffu;
	}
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
	u8 pg0 = std::max<u8>({p->pg_first, pgd2});
	u8 pg1 = std::max<u8>({p->pg_first, pgd1});
	u8 pg2 = std::max<u8>({p->pg_first, pgd3});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	i32 pgS2 = pg2 == 2;
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd1, p->nd1p, off, n, p->bin0);
	if (p->pg_first || pgd1) tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd1, p->nd1p, off, n, p->bin1);
	tzpl::dsp::portToBlock((f32* const*)p->ins[2].chans, p->nd1, p->nd1p, off, n, p->bin2);
	tzpl::dsp::portToBlock((f32* const*)p->ins[3].chans, p->nd1, p->nd1p, off, n, p->bin3);
	if (pg1 == 2) {
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv32 = p->bk32;
	f32* __restrict r_bv69 = p->bk69;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * p->nd1p;
		f32* bv32 = r_bv32 + (bi) * pgS1 * p->nd0p;
		f32* bv69 = r_bv69 + (bi) * pgS1 * p->nd0p;

		// LOOP  7 [6] Block lcm(8, chans)
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv32[i]) = pow((f32x4)(0.001f), (f32x4{p->c29[(i) % 8], p->c29[(i + 1) % 8], p->c29[(i + 2) % 8], p->c29[(i + 3) % 8]} / f32x4{in1[p->bm0[i]], in1[p->bm0[i + 1]], in1[p->bm0[i + 2]], in1[p->bm0[i + 3]]})); // 13 Rate
			*(f32x4*)(&bv69[i]) = pow((f32x4)(0.001f), (f32x4{p->c66[(i) % 8], p->c66[(i + 1) % 8], p->c66[(i + 2) % 8], p->c66[(i + 3) % 8]} / f32x4{in1[p->bm0[i]], in1[p->bm0[i + 1]], in1[p->bm0[i + 2]], in1[p->bm0[i + 3]]})); // 21 Rate
		}

		}
	} else if (pg1 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv32 = p->bk32;
	f32* __restrict r_bv69 = p->bk69;
		f32* in1 = r_in1 + (bi) * p->nd1p;
		f32* bv32 = r_bv32 + (bi) * pgS1 * p->nd0p;
		f32* bv69 = r_bv69 + (bi) * pgS1 * p->nd0p;

		// LOOP  7 [6] Block lcm(8, chans)
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv32[i]) = pow((f32x4)(0.001f), (f32x4{p->c29[(i) % 8], p->c29[(i + 1) % 8], p->c29[(i + 2) % 8], p->c29[(i + 3) % 8]} / f32x4{in1[p->bm0[i]], in1[p->bm0[i + 1]], in1[p->bm0[i + 2]], in1[p->bm0[i + 3]]})); // 13 Rate
			*(f32x4*)(&bv69[i]) = pow((f32x4)(0.001f), (f32x4{p->c66[(i) % 8], p->c66[(i + 1) % 8], p->c66[(i + 2) % 8], p->c66[(i + 3) % 8]} / f32x4{in1[p->bm0[i]], in1[p->bm0[i + 1]], in1[p->bm0[i + 2]], in1[p->bm0[i + 3]]})); // 21 Rate
		}

	}
	{
	auto const l_v89 = p->v89;
	auto const l_v107 = p->v107;
	auto const l_v125 = p->v125;
	auto const l_v143 = p->v143;
	auto const l_v161 = p->v161;
	auto const l_v179 = p->v179;
	auto const l_v197 = p->v197;
	auto const l_v215 = p->v215;
	f32* __restrict r_in0 = p->bin0;
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_bv32 = p->bk32;
	f32* __restrict r_bv69 = p->bk69;
	f32* __restrict r_v152 = p->bt152;
	f32* __restrict r_v224 = p->bt224;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * p->nd1p;
		f32* in2 = r_in2 + (bi) * p->nd1p;
		f32* bv32 = r_bv32 + (bi) * pgS1 * p->nd0p;
		f32* bv69 = r_bv69 + (bi) * pgS1 * p->nd0p;
		f32& v152 = r_v152[bi];
		f32& v224 = r_v224[bi];

		// LOOP  2 [1 3] Audio lcm(8, chans)
	f32* v22 = p->s_v22;
	f32* v36 = p->s_v36;
	f32* v59 = p->s_v59;
	f32* v73 = p->s_v73;

		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&v22[i]) = [&]() -> f32x4 { auto _off = f32x4{p->v15[(i) % 8], p->v15[(i + 1) % 8], p->v15[(i + 2) % 8], p->v15[(i + 3) % 8]}; _off[0] = tzpl_delay_time(_off[0]); u64 _di0 = u64(_off[0]); _off[1] = tzpl_delay_time(_off[1]); u64 _di1 = u64(_off[1]); _off[2] = tzpl_delay_time(_off[2]); u64 _di2 = u64(_off[2]); _off[3] = tzpl_delay_time(_off[3]); u64 _di3 = u64(_off[3]); f32x4 _s0 = f32x4{p->d0[i][(p->d0_wrpos - _di0) & p->d0_mask], p->d0[i + 1][(p->d0_wrpos - _di1) & p->d0_mask], p->d0[i + 2][(p->d0_wrpos - _di2) & p->d0_mask], p->d0[i + 3][(p->d0_wrpos - _di3) & p->d0_mask]}; f32x4 _s1 = f32x4{p->d0[i][(p->d0_wrpos - _di0 - 1) & p->d0_mask], p->d0[i + 1][(p->d0_wrpos - _di1 - 1) & p->d0_mask], p->d0[i + 2][(p->d0_wrpos - _di2 - 1) & p->d0_mask], p->d0[i + 3][(p->d0_wrpos - _di3 - 1) & p->d0_mask]}; f32x4 _frac = _off - trunc(_off); f32x4 _r = tzpl_interp_linear(_s0, _s1, _frac); if (p->d0_wrpos < _di0 + 1) _r[0] = 0; if (p->d0_wrpos < _di1 + 1) _r[1] = 0; if (p->d0_wrpos < _di2 + 1) _r[2] = 0; if (p->d0_wrpos < _di3 + 1) _r[3] = 0; return _r; }(); // 4 Temp
			*(f32x4*)(&v36[i]) = (*(f32x4*)(&v22[i]) + (f32x4{in2[p->bm0[i]], in2[p->bm0[i + 1]], in2[p->bm0[i + 2]], in2[p->bm0[i + 3]]} * (*(f32x4*)(&p->d1[i]) - *(f32x4*)(&v22[i])))); // 7 FanOut
			*(f32x4*)(&p->d1[i]) = *(f32x4*)(&v36[i]); // 8 DelayWrite
			*(f32x4*)(&v59[i]) = [&]() -> f32x4 { auto _off = f32x4{p->v52[(i) % 8], p->v52[(i + 1) % 8], p->v52[(i + 2) % 8], p->v52[(i + 3) % 8]}; _off[0] = tzpl_delay_time(_off[0]); u64 _di0 = u64(_off[0]); _off[1] = tzpl_delay_time(_off[1]); u64 _di1 = u64(_off[1]); _off[2] = tzpl_delay_time(_off[2]); u64 _di2 = u64(_off[2]); _off[3] = tzpl_delay_time(_off[3]); u64 _di3 = u64(_off[3]); f32x4 _s0 = f32x4{p->d2[i][(p->d2_wrpos - _di0) & p->d2_mask], p->d2[i + 1][(p->d2_wrpos - _di1) & p->d2_mask], p->d2[i + 2][(p->d2_wrpos - _di2) & p->d2_mask], p->d2[i + 3][(p->d2_wrpos - _di3) & p->d2_mask]}; f32x4 _s1 = f32x4{p->d2[i][(p->d2_wrpos - _di0 - 1) & p->d2_mask], p->d2[i + 1][(p->d2_wrpos - _di1 - 1) & p->d2_mask], p->d2[i + 2][(p->d2_wrpos - _di2 - 1) & p->d2_mask], p->d2[i + 3][(p->d2_wrpos - _di3 - 1) & p->d2_mask]}; f32x4 _frac = _off - trunc(_off); f32x4 _r = tzpl_interp_linear(_s0, _s1, _frac); if (p->d2_wrpos < _di0 + 1) _r[0] = 0; if (p->d2_wrpos < _di1 + 1) _r[1] = 0; if (p->d2_wrpos < _di2 + 1) _r[2] = 0; if (p->d2_wrpos < _di3 + 1) _r[3] = 0; return _r; }(); // 17 Temp
			*(f32x4*)(&v73[i]) = (*(f32x4*)(&v59[i]) + (f32x4{in2[p->bm0[i]], in2[p->bm0[i + 1]], in2[p->bm0[i + 2]], in2[p->bm0[i + 3]]} * (*(f32x4*)(&p->d3[i]) - *(f32x4*)(&v59[i])))); // 19 FanOut
			*(f32x4*)(&p->d3[i]) = *(f32x4*)(&v73[i]); // 20 DelayWrite
		}


		// LOOP  5 [0 2 4] Audio 1
		f32 v4 = [&]{ f32 z = in0[0]; for (usize _k4 = 1; _k4 < (usize)p->nd1; ++_k4) { z = (z + in0[(0 + _k4)]); } return z; }(); // 10 SeparateLoop
		f32 v6 = (v4 * 0.4f); // 11 Broadcast
		f32 v93 = tzpl_delay_none_z(p->d4, p->d4_wrpos, p->d4_mask, l_v89); // 24 FanOut
		f32 v41 = [&]{ f32 z = v22[0]; for (usize _k41 = 1; _k41 < (usize)p->nd0; ++_k41) { z = (z + v22[(0 + _k41)]); } return z; }(); // 26 SeparateLoop
		f32 v95 = ((v93 * 0.5f) + (v41 * 0.125f)); // 27 FanOut
		p->d4[p->d4_wrpos & p->d4_mask] = v95; // 28
		f32 v111 = tzpl_delay_none_z(p->d5, p->d5_wrpos, p->d5_mask, l_v107); // 30 FanOut
		f32 v113 = ((v111 * 0.5f) + (v93 - (0.5f * v95))); // 32 FanOut
		p->d5[p->d5_wrpos & p->d5_mask] = v113; // 33
		f32 v129 = tzpl_delay_none_z(p->d6, p->d6_wrpos, p->d6_mask, l_v125); // 35 FanOut
		f32 v131 = ((v129 * 0.5f) + (v111 - (0.5f * v113))); // 37 FanOut
		p->d6[p->d6_wrpos & p->d6_mask] = v131; // 38
		f32 v147 = tzpl_delay_none_z(p->d7, p->d7_wrpos, p->d7_mask, l_v143); // 40 FanOut
		f32 v149 = ((v147 * 0.5f) + (v129 - (0.5f * v131))); // 42 FanOut
		p->d7[p->d7_wrpos & p->d7_mask] = v149; // 43
		f32 v165 = tzpl_delay_none_z(p->d8, p->d8_wrpos, p->d8_mask, l_v161); // 45 FanOut
		f32 v78 = [&]{ f32 z = v59[0]; for (usize _k78 = 1; _k78 < (usize)p->nd0; ++_k78) { z = (z + v59[(0 + _k78)]); } return z; }(); // 47 SeparateLoop
		f32 v167 = ((v165 * 0.5f) + (v78 * 0.125f)); // 48 FanOut
		p->d8[p->d8_wrpos & p->d8_mask] = v167; // 49
		f32 v183 = tzpl_delay_none_z(p->d9, p->d9_wrpos, p->d9_mask, l_v179); // 51 FanOut
		f32 v185 = ((v183 * 0.5f) + (v165 - (0.5f * v167))); // 53 FanOut
		p->d9[p->d9_wrpos & p->d9_mask] = v185; // 54
		f32 v201 = tzpl_delay_none_z(p->d10, p->d10_wrpos, p->d10_mask, l_v197); // 56 FanOut
		f32 v203 = ((v201 * 0.5f) + (v183 - (0.5f * v185))); // 58 FanOut
		p->d10[p->d10_wrpos & p->d10_mask] = v203; // 59
		f32 v219 = tzpl_delay_none_z(p->d11, p->d11_wrpos, p->d11_mask, l_v215); // 61 FanOut
		f32 v221 = ((v219 * 0.5f) + (v201 - (0.5f * v203))); // 63 FanOut
		p->d11[p->d11_wrpos & p->d11_mask] = v221; // 64
		v152 = (v147 - (0.5f * v149)); // 66 Temp
		v224 = (v219 - (0.5f * v221)); // 67 Temp


		// LOOP  8 [2 5 7] Audio lcm(8, chans)
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			f32x4 _dw0 = ((f32x4)(v6) + (*(f32x4*)(&bv32[i]) * *(f32x4*)(&v36[i]))); // 14 DelayWrite
			p->d0[i + 0][p->d0_wrpos & p->d0_mask] = _dw0[0];
			p->d0[i + 1][p->d0_wrpos & p->d0_mask] = _dw0[1];
			p->d0[i + 2][p->d0_wrpos & p->d0_mask] = _dw0[2];
			p->d0[i + 3][p->d0_wrpos & p->d0_mask] = _dw0[3];
			f32x4 _dw2 = ((f32x4)(v6) + (*(f32x4*)(&bv69[i]) * *(f32x4*)(&v73[i]))); // 22 DelayWrite
			p->d2[i + 0][p->d2_wrpos & p->d2_mask] = _dw2[0];
			p->d2[i + 1][p->d2_wrpos & p->d2_mask] = _dw2[1];
			p->d2[i + 2][p->d2_wrpos & p->d2_mask] = _dw2[2];
			p->d2[i + 3][p->d2_wrpos & p->d2_mask] = _dw2[3];
		}

		++p->d0_wrpos;
		++p->d2_wrpos;
		++p->d4_wrpos;
		++p->d5_wrpos;
		++p->d6_wrpos;
		++p->d7_wrpos;
		++p->d8_wrpos;
		++p->d9_wrpos;
		++p->d10_wrpos;
		++p->d11_wrpos;
	}
	}
	{
	f32* __restrict r_in0 = p->bin0;
	f32* __restrict r_in3 = p->bin3;
	f32* __restrict r_out0 = p->bout0;
	f32* __restrict r_v152 = p->bt152;
	f32* __restrict r_v224 = p->bt224;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * p->nd1p;
		f32* in3 = r_in3 + (bi) * p->nd1p;
		f32* out0 = r_out0 + (bi) * p->nd2p;
		f32& v152 = r_v152[bi];
		f32& v224 = r_v224[bi];

		// LOOP 10 [5] Audio 2
	f32 v225[2];

		v225[0] = v152;
		v225[1] = v224;

		// LOOP 11 [4 9 10] Audio lcm(2, chans)
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd2p; i += 4) {
			*(f32x4*)&out0[i] = (f32x4{in0[p->bm1[i]], in0[p->bm1[i + 1]], in0[p->bm1[i + 2]], in0[p->bm1[i + 3]]} + (f32x4{in3[p->bm1[i]], in3[p->bm1[i + 1]], in3[p->bm1[i + 2]], in3[p->bm1[i + 3]]} * (f32x4{v225[(i) % 2], v225[(i + 1) % 2], v225[(i + 2) % 2], v225[(i + 3) % 2]} - f32x4{in0[p->bm1[i]], in0[p->bm1[i + 1]], in0[p->bm1[i + 2]], in0[p->bm1[i + 3]]}))); // 69 Sink outlet
		}

	}
	}
	u_reverb_g_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_reverb_g_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_reverb_g_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_reverb_g_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_reverb_g_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_reverb_g_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_reverb_g_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_reverb_g_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_reverb_g";
	def.funs = u_reverb_g_funs;
	def.num_ins = 4;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"decayTime", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {-30.0, 30.0, 2.5, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"damp", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.5, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"m", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.33, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}


static tzpl_SErr u_reverb_g_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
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
	if (dim_lcm(2, a[0]) > 65536) return tzpl_errResourceLimit;
	outs[0].dims[0] = (uint32_t)(1);
	outs[0].dims[1] = (uint32_t)(1);
	outs[0].dims[2] = (uint32_t)(1);
	outs[0].dims[3] = (uint32_t)(dim_lcm(2, a[0]));
	outs[0].rank = 1;
	return tzpl_errNone;
}

tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = { {"chans", 1} };
	tzpl_ArgDefList list = {1, args, u_reverb_g_shapes, (tzpl_SynthData* (*)(int32_t, const int64_t*))u_reverb_g_allocArgs};
	return list;
}



} // namespace tzplv_u_reverb_g

namespace {
struct u_reverb_Variants {
	tzpl_SynthDef defs[2];
	u_reverb_Variants() {
		defs[0] = tzplv_u_reverb_0::load();
		defs[1] = tzplv_u_reverb_1::load();
	}
};
u_reverb_Variants const& u_reverb_variants() { static u_reverb_Variants v; return v; }
const int64_t u_reverb_variantArgs[2][1] = {
	{1},
	{2},
};
int u_reverb_findVariant(const int64_t* a) {
	for (int k = 0; k < 2; ++k) {
		bool same = true;
		for (int i = 0; i < 1; ++i) same = same && a[i] == u_reverb_variantArgs[k][i];
		if (same) return k;
	}
	return -1;
}
} // namespace

static tzpl_SErr u_reverb_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
	return tzplv_u_reverb_g::loadArgDefs().shapes(a, ins, outs);
}

static tzpl_SynthData* u_reverb_allocArgs(int32_t maxBlock, const int64_t* a) {
	int k = u_reverb_findVariant(a);
	if (k < 0) return tzplv_u_reverb_g::loadArgDefs().alloc(maxBlock, a);
	tzpl_SynthDef const& d = u_reverb_variants().defs[k];
	tzpl_SynthData* p = d.funs.alloc(maxBlock);
	if (p) p->funs = d.funs;
	return p;
}

static tzpl_SynthDef load() {
	tzpl_SynthDef def = u_reverb_variants().defs[0];
	def.name = "u_reverb";
	return def;
}

static tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = {
		{"chans", 1},
	};
	tzpl_ArgDefList list = {1, args, u_reverb_shapes, u_reverb_allocArgs};
	return list;
}

extern "C" const tzpl_StaticPlugin tzplp_u_reverb = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	loadArgDefs,
};
