
#include "tzpl_plugin_abi.h"
#include "tzpl_matrix_transform.hpp"
#include "tzpl_random.hpp"
#include "tzpl_delay_interp.hpp"
#include "tzpl_dsp/scan.hpp"
#include "tzpl_dsp/state_space.hpp"
#include "tzpl_dsp/vec_types.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <array>

using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_fxMatrixDelay_funs;

typedef struct u_fxMatrixDelay {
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

	// instance variables
	f32 v2;
	f32 v10;
	f32 v27;
	f32 v45;
	f32 v68;
	f32 v74;
	f32 v81;
	f32 v87;

	// block buffers (maxBlock rows)
	f32* rc0_x;
	f32* rc0_a;
	f32* rc0_b;
	f32* rc0_w;
	f32* rc1_x;
	f32* rc1_a;
	f32* rc1_b;
	f32* rc1_w;
	f32* rc2_x;
	f32* rc2_a;
	f32* rc2_b;
	f32* rc2_w;
	f32* bk13;
	f32* bk70;
	f32* bk30;
	f32* bk83;
	f32* bk48;
	f32* bt51;
	f32* bt31;
	f32* bt14;
	f32* bt78;
	f32* bt91;

	// delays
	f32 d0;
	f32 d1;
	f32 d2;
	f32 *d3;
	f32 *d4;

	u64 d0_mask;
	u64 d1_mask;
	u64 d2_mask;
	u64 d3_wrpos;
	u64 d3_mask;
	u64 d4_wrpos;
	u64 d4_mask;
	// parameter groups: cached source versions
	u32 pgv1[1];
	u32 pgv2[1];
	u32 pgv4[1];
	u32 pgv3[1];
	u32 pgv5[1];
	u8 pg_first;

} u_fxMatrixDelay;

u_fxMatrixDelay* u_fxMatrixDelay_alloc(int32_t maxBlock) {
	u_fxMatrixDelay* p = (u_fxMatrixDelay*)calloc(1, sizeof(u_fxMatrixDelay));
	p->funs = u_fxMatrixDelay_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bin0 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk13 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk70 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk30 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk83 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk48 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt51 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt31 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt14 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt78 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt91 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_x = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_a = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_b = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_w = (f32*)calloc((size_t)maxBlock * 1 + 1, sizeof(f32));
	p->rc1_x = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc1_a = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc1_b = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc1_w = (f32*)calloc((size_t)maxBlock * 1 + 1, sizeof(f32));
	p->rc2_x = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc2_a = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc2_b = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc2_w = (f32*)calloc((size_t)maxBlock * 1 + 1, sizeof(f32));
	return p;
}

tzpl_SErr u_fxMatrixDelay_free(u_fxMatrixDelay* p) {
	tzpl_SErr u_fxMatrixDelay_uninit(u_fxMatrixDelay* p);
	u_fxMatrixDelay_uninit(p);
	free(p->bin0);
	free(p->bk13);
	free(p->bk70);
	free(p->bk30);
	free(p->bk83);
	free(p->bk48);
	free(p->bt51);
	free(p->bt31);
	free(p->bt14);
	free(p->bt78);
	free(p->bt91);
	free(p->rc0_x);
	free(p->rc0_a);
	free(p->rc0_b);
	free(p->rc0_w);
	free(p->rc1_x);
	free(p->rc1_a);
	free(p->rc1_b);
	free(p->rc1_w);
	free(p->rc2_x);
	free(p->rc2_a);
	free(p->rc2_b);
	free(p->rc2_w);
	free(p);
	return tzpl_errNone;
}

static inline void u_fxMatrixDelay_gather(u_fxMatrixDelay* p, i32 from, i32 count) {
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[0].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin0[i * 4 + c] = src[i];
	}
}

static inline void u_fxMatrixDelay_scatter(u_fxMatrixDelay* p, i32 from, i32 count) {
}

tzpl_SErr u_fxMatrixDelay_init(u_fxMatrixDelay* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in0 = p->bin0; (void)in0;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;
	static f32 z2[1] = {}; f32* in2 = z2; (void)in2;
	static f32 z3[1] = {}; f32* in3 = z3; (void)in3;
	static f32 z4[1] = {}; f32* in4 = z4; (void)in4;
	static f32 z5[1] = {}; f32* in5 = z5; (void)in5;

	// LOOP  1 [] Init 1
	p->v2 = (f32)(p->fs); // 2 Rate
	f32 v8 = (5.0f / p->v2); // 3 FanOut
	p->v10 = std::pow(0.01f, v8); // 4 Rate
	p->v27 = std::pow(0.01f, v8); // 9 Rate
	p->v45 = std::pow(0.01f, (10.0f / p->v2)); // 14 Rate
	p->v68 = (p->v2 * p->v10); // 18 Rate
	p->v74 = (2.0f * p->v2); // 20 Rate
	p->v81 = (p->v2 * p->v27); // 23 Rate
	p->v87 = (2.0f * p->v2); // 25 Rate

	p->d3_wrpos = 0;
	u64 d3_size = nextPowerOfTwo(4+u64(ceil(((2.0f * (f32)(p->fs)) + 4.0f)))+u64(p->maxBlock));
	p->d3_mask = d3_size - 1;
	p->d3 = (f32*)calloc(d3_size, sizeof(f32));
	p->d4_wrpos = 0;
	u64 d4_size = nextPowerOfTwo(4+u64(ceil(((2.0f * (f32)(p->fs)) + 4.0f)))+u64(p->maxBlock));
	p->d4_mask = d4_size - 1;
	p->d4 = (f32*)calloc(d4_size, sizeof(f32));
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	memset(p->pgv4, 0xff, sizeof(p->pgv4));
	memset(p->pgv3, 0xff, sizeof(p->pgv3));
	memset(p->pgv5, 0xff, sizeof(p->pgv5));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_fxMatrixDelay_uninit(u_fxMatrixDelay* p) {
	free(p->d3); p->d3 = nullptr;
	free(p->d4); p->d4 = nullptr;
	return tzpl_errNone;
}

tzpl_SErr u_fxMatrixDelay_reset(u_fxMatrixDelay* p) {
	u_fxMatrixDelay_uninit(p);
	u_fxMatrixDelay_init(p);
	return tzpl_errNone;
}

void u_fxMatrixDelay_process(u_fxMatrixDelay* p, i32 off, i32 n) {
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
	u8 pgd3 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[3].isConst[c];
		u32 v = p->ins[3].version[c];
		u8 d = !k ? 2 : (v != p->pgv3[c] ? 1 : 0);
		if (d > pgd3) pgd3 = d;
		p->pgv3[c] = k ? v : 0xffffffffu;
	}
	u8 pgd5 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[5].isConst[c];
		u32 v = p->ins[5].version[c];
		u8 d = !k ? 2 : (v != p->pgv5[c] ? 1 : 0);
		if (d > pgd5) pgd5 = d;
		p->pgv5[c] = k ? v : 0xffffffffu;
	}
	u8 pg0 = std::max<u8>({p->pg_first, pgd1});
	u8 pg1 = std::max<u8>({p->pg_first, pgd2});
	u8 pg2 = std::max<u8>({p->pg_first, pgd4});
	u8 pg3 = std::max<u8>({p->pg_first, pgd3});
	u8 pg4 = std::max<u8>({p->pg_first, pgd5});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	i32 pgS2 = pg2 == 2;
	i32 pgS3 = pg3 == 2;
	i32 pgS4 = pg4 == 2;
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[0].chans[c];
		for (i32 i = off; i < off + n; ++i) p->bin0[i * 4 + c] = src[i];
	}
	if (pg0 == 2) {
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv13 = p->bk13;
	f32* __restrict r_bv70 = p->bk70;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv13 = r_bv13[(bi) * pgS0];
		f32& bv70 = r_bv70[(bi) * pgS0];

		// LOOP  0 [1] Block 1
		bv13 = -in1[0]; // 5 Rate
		bv70 = (p->v2 * in1[0]); // 19 Rate

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv13 = p->bk13;
	f32* __restrict r_bv70 = p->bk70;
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv13 = r_bv13[(bi) * pgS0];
		f32& bv70 = r_bv70[(bi) * pgS0];

		// LOOP  0 [1] Block 1
		bv13 = -in1[0]; // 5 Rate
		bv70 = (p->v2 * in1[0]); // 19 Rate

	}
	if (pg1 == 2) {
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_bv30 = p->bk30;
	f32* __restrict r_bv83 = p->bk83;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in2 = r_in2 + (bi) * 1;
		f32& bv30 = r_bv30[(bi) * pgS1];
		f32& bv83 = r_bv83[(bi) * pgS1];

		// LOOP  3 [1] Block 1
		bv30 = -in2[0]; // 10 Rate
		bv83 = (p->v2 * in2[0]); // 24 Rate

		}
	} else if (pg1 == 1) {
		i32 bi = off;
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_bv30 = p->bk30;
	f32* __restrict r_bv83 = p->bk83;
		f32* in2 = r_in2 + (bi) * 1;
		f32& bv30 = r_bv30[(bi) * pgS1];
		f32& bv83 = r_bv83[(bi) * pgS1];

		// LOOP  3 [1] Block 1
		bv30 = -in2[0]; // 10 Rate
		bv83 = (p->v2 * in2[0]); // 24 Rate

	}
	if (pg2 == 2) {
	f32* __restrict r_in4 = (f32*)p->ins[4].chans[0];
	f32* __restrict r_bv48 = p->bk48;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in4 = r_in4 + (bi) * 1;
		f32& bv48 = r_bv48[(bi) * pgS2];

		// LOOP  5 [] Block 1
		bv48 = -in4[0]; // 15 Rate

		}
	} else if (pg2 == 1) {
		i32 bi = off;
	f32* __restrict r_in4 = (f32*)p->ins[4].chans[0];
	f32* __restrict r_bv48 = p->bk48;
		f32* in4 = r_in4 + (bi) * 1;
		f32& bv48 = r_bv48[(bi) * pgS2];

		// LOOP  5 [] Block 1
		bv48 = -in4[0]; // 15 Rate

	}
	{ // recurrence 2: block form (affine)
	f32* __restrict r_x = p->rc2_x;
	f32* __restrict r_a = p->rc2_a;
	f32* __restrict r_b = p->rc2_b;
	f32* __restrict r_w = p->rc2_w + 1;
	{
	f32* __restrict r_in4 = (f32*)p->ins[4].chans[0];
	f32* __restrict r_bv48 = p->bk48;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in4 = r_in4 + (bi) * 1;
		f32& bv48 = r_bv48[(bi) * pgS2];
		r_a[bi] = (p->v45);
		r_b[bi] = ((in4[0]) + ((bv48) * (p->v45)));
	}
	}
	f32 s = p->d2;
	r_w[off - 1] = s;
	tzpl::dsp::scanAffineBlock(r_a + off, 1, r_b + off, 1, r_w + off, n, s);
	{
	f32* __restrict r_in4 = (f32*)p->ins[4].chans[0];
	f32* __restrict r_bv48 = p->bk48;
	f32* __restrict r_v51 = p->bt51;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in4 = r_in4 + (bi) * 1;
		f32& bv48 = r_bv48[(bi) * pgS2];
		f32& v51 = r_v51[bi];
		f32 rv = r_w[bi - 1];

		// LOOP  6 [1 5] Audio 1
		v51 = (in4[0] + (p->v45 * (bv48 + rv))); // 16 FanOut

	}
	}
	p->d2 = s;
	}
	{ // recurrence 1: block form (affine)
	f32* __restrict r_x = p->rc1_x;
	f32* __restrict r_a = p->rc1_a;
	f32* __restrict r_b = p->rc1_b;
	f32* __restrict r_w = p->rc1_w + 1;
	{
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_bv30 = p->bk30;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in2 = r_in2 + (bi) * 1;
		f32& bv30 = r_bv30[(bi) * pgS1];
		r_a[bi] = (p->v27);
		r_b[bi] = ((in2[0]) + ((bv30) * (p->v27)));
	}
	}
	f32 s = p->d1;
	r_w[off - 1] = s;
	tzpl::dsp::scanAffineBlock(r_a + off, 1, r_b + off, 1, r_w + off, n, s);
	{
	f32* __restrict r_bv30 = p->bk30;
	f32* __restrict r_v31 = p->bt31;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32& bv30 = r_bv30[(bi) * pgS1];
		f32& v31 = r_v31[bi];
		f32 rv = r_w[bi - 1];

		// LOOP  4 [1 3] Audio 1
		v31 = (bv30 + rv); // 11 FanOut

	}
	}
	p->d1 = s;
	}
	{ // recurrence 0: block form (affine)
	f32* __restrict r_x = p->rc0_x;
	f32* __restrict r_a = p->rc0_a;
	f32* __restrict r_b = p->rc0_b;
	f32* __restrict r_w = p->rc0_w + 1;
	{
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv13 = p->bk13;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv13 = r_bv13[(bi) * pgS0];
		r_a[bi] = (p->v10);
		r_b[bi] = ((in1[0]) + ((bv13) * (p->v10)));
	}
	}
	f32 s = p->d0;
	r_w[off - 1] = s;
	tzpl::dsp::scanAffineBlock(r_a + off, 1, r_b + off, 1, r_w + off, n, s);
	{
	f32* __restrict r_bv13 = p->bk13;
	f32* __restrict r_v14 = p->bt14;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32& bv13 = r_bv13[(bi) * pgS0];
		f32& v14 = r_v14[bi];
		f32 rv = r_w[bi - 1];

		// LOOP  2 [0 1] Audio 1
		v14 = (bv13 + rv); // 6 FanOut

	}
	}
	p->d0 = s;
	}
	{
	auto const l_v68 = p->v68;
	auto const l_v74 = p->v74;
	auto const l_v81 = p->v81;
	auto const l_v87 = p->v87;
	f32* __restrict r_in0 = p->bin0;
	f32* __restrict r_in3 = (f32*)p->ins[3].chans[0];
	f32* __restrict r_bv70 = p->bk70;
	f32* __restrict r_bv83 = p->bk83;
	f32* __restrict r_v51 = p->bt51;
	f32* __restrict r_v31 = p->bt31;
	f32* __restrict r_v14 = p->bt14;
	f32* __restrict r_v78 = p->bt78;
	f32* __restrict r_v91 = p->bt91;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 4;
		f32* in3 = r_in3 + (bi) * 1;
		f32& bv70 = r_bv70[(bi) * pgS0];
		f32& bv83 = r_bv83[(bi) * pgS1];
		f32& v51 = r_v51[bi];
		f32& v31 = r_v31[bi];
		f32& v14 = r_v14[bi];
		f32& v78 = r_v78[bi];
		f32& v91 = r_v91[bi];

		// LOOP  7 [0 1 2 3 4 6] Audio 1
		v78 = tzpl_delay_linear_z(p->d3, p->d3_wrpos, p->d3_mask, std::min(std::max(((l_v68 * v14) + bv70), 2.0f), l_v74)); // 21 Temp
		v91 = tzpl_delay_linear_z(p->d4, p->d4_wrpos, p->d4_mask, std::min(std::max(((l_v81 * v31) + bv83), 2.0f), l_v87)); // 26 Temp
		f32 v92 = std::cos(v51); // 30 FanOut
		f32 v93 = std::sin(v51); // 31 FanOut


		// LOOP  8 [] Audio 2
		for (usize i = 0; i < 2; ++i) {
		}


		// LOOP 10 [7 8 9] Audio 1
		p->d3[p->d3_wrpos & p->d3_mask] = (in0[0] + (in3[0] * ((v92 * v78) - (v93 * v91)))); // 32
		p->d4[p->d4_wrpos & p->d4_mask] = (in0[mod(isize(1), 2)] + (in3[0] * ((v93 * v78) + (v92 * v91)))); // 33

		++p->d3_wrpos;
		++p->d4_wrpos;
	}
	}
	{
	f32* __restrict r_in0 = p->bin0;
	f32* __restrict r_in5 = (f32*)p->ins[5].chans[0];
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f32* __restrict r_v78 = p->bt78;
	f32* __restrict r_v91 = p->bt91;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 4;
		f32* in5 = r_in5 + (bi) * 1;
		f32& v78 = r_v78[bi];
		f32& v91 = r_v91[bi];

		// LOOP 12 [7] Audio 2
	f32 v110[2];

		v110[0] = v78;
		v110[1] = v91;

		// LOOP 13 [8 11 12] Audio 2
		for (usize i = 0; i < 2; ++i) {
			r_out0[i][bi] = (in0[i] + (in5[0] * (v110[i] - in0[i]))); // 36 Sink outlet
		}

	}
	}
	u_fxMatrixDelay_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_fxMatrixDelay_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_fxMatrixDelay_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_fxMatrixDelay_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_fxMatrixDelay_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_fxMatrixDelay_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_fxMatrixDelay_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_fxMatrixDelay_process,
};

static tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_fxMatrixDelay";
	def.funs = u_fxMatrixDelay_funs;
	def.num_ins = 6;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"in", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"timeL", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.02, 2.0, 0.375, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"timeR", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.02, 2.0, 0.5, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"feedback", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 0.95, 0.6, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"angle", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.5707963, 0.5, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"mix", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.35, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}


static tzpl_TagList loadTags() {
	static const char* tags[] = {"fx"};
	tzpl_TagList list;
	list.num_tags = 1;
	list.tags = tags;
	return list;
}


extern "C" const tzpl_StaticPlugin tzplp_u_fxMatrixDelay = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	loadTags,
	nullptr,
	nullptr,
};
