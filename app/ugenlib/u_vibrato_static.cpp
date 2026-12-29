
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

// ---- variant 0: u_vibrato(1)
namespace tzplv_u_vibrato_0 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_vibrato_v0_funs;

typedef struct u_vibrato_v0 {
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
	f32 v3;
	f64 v30;

	// block buffers (maxBlock rows)
	f64* rc0_x;
	f64* rc0_a;
	f64* rc0_b;
	f64* rc0_w;
	f64* bk31;
	f32* bk45;
	f32* bk51;
	f64* bt27;

	// delays
	f32 *d0;
	f64 d1;

	u64 d0_wrpos;
	u64 d0_mask;
	u64 d1_mask;
	// parameter groups: cached source versions
	u32 pgv2[1];
	u32 pgv1[1];
	u8 pg_first;

} u_vibrato_v0;

u_vibrato_v0* u_vibrato_v0_alloc(int32_t maxBlock) {
	u_vibrato_v0* p = (u_vibrato_v0*)calloc(1, sizeof(u_vibrato_v0));
	p->funs = u_vibrato_v0_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bk31 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->bk45 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk51 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt27 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc0_x = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc0_a = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc0_b = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc0_w = (f64*)calloc((size_t)maxBlock * 1 + 1, sizeof(f64));
	return p;
}

tzpl_SErr u_vibrato_v0_free(u_vibrato_v0* p) {
	tzpl_SErr u_vibrato_v0_uninit(u_vibrato_v0* p);
	u_vibrato_v0_uninit(p);
	free(p->bk31);
	free(p->bk45);
	free(p->bk51);
	free(p->bt27);
	free(p->rc0_x);
	free(p->rc0_a);
	free(p->rc0_b);
	free(p->rc0_w);
	free(p);
	return tzpl_errNone;
}

static inline void u_vibrato_v0_gather(u_vibrato_v0* p, i32 from, i32 count) {
}

static inline void u_vibrato_v0_scatter(u_vibrato_v0* p, i32 from, i32 count) {
}

tzpl_SErr u_vibrato_v0_init(u_vibrato_v0* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z0[1] = {}; f32* in0 = z0; (void)in0;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;
	static f32 z2[1] = {}; f32* in2 = z2; (void)in2;

	// LOOP  0 [] Init 1
	p->v3 = (f32)(p->fs); // 1 Rate
	p->v30 = f64((f32)(p->sd)); // 10 Rate

	p->d0_wrpos = 0;
	u64 d0_size = nextPowerOfTwo(4+u64(ceil((0.102f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d0_mask = d0_size - 1;
	p->d0 = (f32*)calloc(d0_size, sizeof(f32));
	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_vibrato_v0_uninit(u_vibrato_v0* p) {
	free(p->d0); p->d0 = nullptr;
	return tzpl_errNone;
}

tzpl_SErr u_vibrato_v0_reset(u_vibrato_v0* p) {
	u_vibrato_v0_uninit(p);
	u_vibrato_v0_init(p);
	return tzpl_errNone;
}

void u_vibrato_v0_process(u_vibrato_v0* p, i32 off, i32 n) {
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
	if (pg1 == 2) {
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f64* __restrict r_bv31 = p->bk31;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f64& bv31 = r_bv31[(bi) * pgS1];

		// LOOP  2 [0] Block 1
		bv31 = (f64(in1[0]) * p->v30); // 11 Rate

		}
	} else if (pg1 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f64* __restrict r_bv31 = p->bk31;
		f32* in1 = r_in1 + (bi) * 1;
		f64& bv31 = r_bv31[(bi) * pgS1];

		// LOOP  2 [0] Block 1
		bv31 = (f64(in1[0]) * p->v30); // 11 Rate

	}
	if (pg2 == 2) {
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_bv45 = p->bk45;
	f32* __restrict r_bv51 = p->bk51;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f32* in2 = r_in2 + (bi) * 1;
		f32& bv45 = r_bv45[(bi) * pgS2];
		f32& bv51 = r_bv51[(bi) * pgS2];

		// LOOP  3 [0 1 2] Block 1
		bv45 = (p->v3 * std::min((std::max((-1.0f + std::exp2((0.083333336f * in2[0]))), 0.0f) / (6.2831855f * std::max(in1[0], 0.01f))), 0.05f)); // 4 Rate
		bv51 = (bv45 + 2.0f); // 5 Rate

		}
	} else if (pg2 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_bv45 = p->bk45;
	f32* __restrict r_bv51 = p->bk51;
		f32* in1 = r_in1 + (bi) * 1;
		f32* in2 = r_in2 + (bi) * 1;
		f32& bv45 = r_bv45[(bi) * pgS2];
		f32& bv51 = r_bv51[(bi) * pgS2];

		// LOOP  3 [0 1 2] Block 1
		bv45 = (p->v3 * std::min((std::max((-1.0f + std::exp2((0.083333336f * in2[0]))), 0.0f) / (6.2831855f * std::max(in1[0], 0.01f))), 0.05f)); // 4 Rate
		bv51 = (bv45 + 2.0f); // 5 Rate

	}
	{ // recurrence 0: block form (scan+wrap)
	f64* __restrict r_x = p->rc0_x;
	f64* __restrict r_a = p->rc0_a;
	f64* __restrict r_b = p->rc0_b;
	f64* __restrict r_w = p->rc0_w + 1;
	{
	f64* __restrict r_bv31 = p->bk31;
	for (i32 bi = off; bi < off + n; ++bi) {
		f64& bv31 = r_bv31[(bi) * pgS1];
		r_x[bi] = bv31;
	}
	}
	f64 s = p->d1;
	r_w[off - 1] = s;
	tzpl::dsp::scanSumWrapBlock(r_x + off, r_w + off, n, s);
	{
	f64* __restrict r_bv31 = p->bk31;
	f64* __restrict r_v27 = p->bt27;
	for (i32 bi = off; bi < off + n; ++bi) {
		f64& bv31 = r_bv31[(bi) * pgS1];
		f64& v27 = r_v27[bi];
		f64 rv = r_w[bi - 1];

		// LOOP  4 [2] Audio 1
		v27 = rv; // 6 FanOut
		f64 v32 = (v27 + bv31); // 12 FanOut

	}
	}
	p->d1 = s;
	}
	{
	double _mt53 = 1e300;
	{
	f32* __restrict r_bv45 = p->bk45;
	f32* __restrict r_bv51 = p->bk51;
	f64* __restrict r_v27 = p->bt27;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32& bv45 = r_bv45[(bi) * pgS2];
		f32& bv51 = r_bv51[(bi) * pgS2];
		f64& v27 = r_v27[bi];
		_mt53 = std::min(_mt53, double((bv51 + (bv45 * tzpl_sinpi((2.0f * f32(v27)))))));
	}
	}
	if (_mt53 >= double(n + 1)) {
	{
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_out0 = (f32*)p->outs[0].chans[0];
	f32* __restrict r_bv45 = p->bk45;
	f32* __restrict r_bv51 = p->bk51;
	f64* __restrict r_v27 = p->bt27;
	i32 bi = off;
	for (; bi + 4 <= off + n; bi += 4) {
		f32* in0 = r_in0 + (bi) * 1;
		f32* out0 = r_out0 + (bi) * 1;
		f32& bv45 = r_bv45[(bi) * pgS2];
		f32& bv51 = r_bv51[(bi) * pgS2];
		f64* v27 = r_v27 + (bi);

		// LOOP  5 [3 4] Audio 1
		*(f32x4u*)out0 = [&]() -> f32x4 { auto _off = ((pgS2 ? *(f32x4u*)(&bv51) : (f32x4)(bv51)) + ((pgS2 ? *(f32x4u*)(&bv45) : (f32x4)(bv45)) * sinpi(((f32x4)(2.0f) * convert<f32>(*(f64x4u*)(v27)))))); _off[0] = tzpl_delay_time(_off[0]); u64 _di0 = u64(_off[0]); _off[1] = tzpl_delay_time(_off[1]); u64 _di1 = u64(_off[1]); _off[2] = tzpl_delay_time(_off[2]); u64 _di2 = u64(_off[2]); _off[3] = tzpl_delay_time(_off[3]); u64 _di3 = u64(_off[3]); f32x4 _s0 = f32x4{p->d0[(p->d0_wrpos - _di0 + 1) & p->d0_mask], p->d0[((p->d0_wrpos + 1) - _di1 + 1) & p->d0_mask], p->d0[((p->d0_wrpos + 2) - _di2 + 1) & p->d0_mask], p->d0[((p->d0_wrpos + 3) - _di3 + 1) & p->d0_mask]}; f32x4 _s1 = f32x4{p->d0[(p->d0_wrpos - _di0) & p->d0_mask], p->d0[((p->d0_wrpos + 1) - _di1) & p->d0_mask], p->d0[((p->d0_wrpos + 2) - _di2) & p->d0_mask], p->d0[((p->d0_wrpos + 3) - _di3) & p->d0_mask]}; f32x4 _s2 = f32x4{p->d0[(p->d0_wrpos - _di0 - 1) & p->d0_mask], p->d0[((p->d0_wrpos + 1) - _di1 - 1) & p->d0_mask], p->d0[((p->d0_wrpos + 2) - _di2 - 1) & p->d0_mask], p->d0[((p->d0_wrpos + 3) - _di3 - 1) & p->d0_mask]}; f32x4 _s3 = f32x4{p->d0[(p->d0_wrpos - _di0 - 2) & p->d0_mask], p->d0[((p->d0_wrpos + 1) - _di1 - 2) & p->d0_mask], p->d0[((p->d0_wrpos + 2) - _di2 - 2) & p->d0_mask], p->d0[((p->d0_wrpos + 3) - _di3 - 2) & p->d0_mask]}; f32x4 _frac = _off - trunc(_off); f32x4 _r = tzpl_interp_cubic(_s0, _s1, _s2, _s3, _frac); if (p->d0_wrpos < _di0 + 2) _r[0] = 0; if ((p->d0_wrpos + 1) < _di1 + 2) _r[1] = 0; if ((p->d0_wrpos + 2) < _di2 + 2) _r[2] = 0; if ((p->d0_wrpos + 3) < _di3 + 2) _r[3] = 0; return _r; }(); // 14 Sink outlet
		{ f32x4 _dw = *(f32x4u*)(in0); p->d0[(p->d0_wrpos + 0) & p->d0_mask] = _dw[0]; p->d0[(p->d0_wrpos + 1) & p->d0_mask] = _dw[1]; p->d0[(p->d0_wrpos + 2) & p->d0_mask] = _dw[2]; p->d0[(p->d0_wrpos + 3) & p->d0_mask] = _dw[3]; } // 9 DelayWrite

		p->d0_wrpos += 4;
	}
	for (; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32* out0 = r_out0 + (bi) * 1;
		f32& bv45 = r_bv45[(bi) * pgS2];
		f32& bv51 = r_bv51[(bi) * pgS2];
		f64& v27 = r_v27[bi];

		// LOOP  5 [3 4] Audio 1
		out0[0] = tzpl_delay_cubic_z(p->d0, p->d0_wrpos, p->d0_mask, (bv51 + (bv45 * tzpl_sinpi((2.0f * f32(v27)))))); // 14 Sink outlet
		p->d0[p->d0_wrpos & p->d0_mask] = in0[0]; // 9

		++p->d0_wrpos;
	}
	}
	} else {
	{
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_out0 = (f32*)p->outs[0].chans[0];
	f32* __restrict r_bv45 = p->bk45;
	f32* __restrict r_bv51 = p->bk51;
	f64* __restrict r_v27 = p->bt27;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32* out0 = r_out0 + (bi) * 1;
		f32& bv45 = r_bv45[(bi) * pgS2];
		f32& bv51 = r_bv51[(bi) * pgS2];
		f64& v27 = r_v27[bi];

		// LOOP  5 [3 4] Audio 1
		out0[0] = tzpl_delay_cubic_z(p->d0, p->d0_wrpos, p->d0_mask, (bv51 + (bv45 * tzpl_sinpi((2.0f * f32(v27)))))); // 14 Sink outlet
		p->d0[p->d0_wrpos & p->d0_mask] = in0[0]; // 9

		++p->d0_wrpos;
	}
	}
	}
	}
	u_vibrato_v0_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_vibrato_v0_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_vibrato_v0_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_vibrato_v0_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_vibrato_v0_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_vibrato_v0_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_vibrato_v0_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_vibrato_v0_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_vibrato_v0";
	def.funs = u_vibrato_v0_funs;
	def.num_ins = 3;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"rate", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 1000.0, 5.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"depth", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.3, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_vibrato_0

// ---- variant 1: u_vibrato(2)
namespace tzplv_u_vibrato_1 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_vibrato_v1_funs;

typedef struct u_vibrato_v1 {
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
	f32 v3;
	f64 v30;

	// block buffers (maxBlock rows)
	f64* bk31;
	f32* bk45;
	f32* bk51;

	// delays
	f32 *d0[2];
	f64 d1[2];

	u64 d0_wrpos;
	u64 d0_mask;
	u64 d1_mask;
	// parameter groups: cached source versions
	u32 pgv2[2];
	u32 pgv1[2];
	u8 pg_first;

} u_vibrato_v1;

u_vibrato_v1* u_vibrato_v1_alloc(int32_t maxBlock) {
	u_vibrato_v1* p = (u_vibrato_v1*)calloc(1, sizeof(u_vibrato_v1));
	p->funs = u_vibrato_v1_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bin1 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bin2 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk31 = (f64*)calloc((size_t)maxBlock * 4, sizeof(f64));
	p->bk45 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk51 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	return p;
}

tzpl_SErr u_vibrato_v1_free(u_vibrato_v1* p) {
	tzpl_SErr u_vibrato_v1_uninit(u_vibrato_v1* p);
	u_vibrato_v1_uninit(p);
	free(p->bin1);
	free(p->bin2);
	free(p->bk31);
	free(p->bk45);
	free(p->bk51);
	free(p);
	return tzpl_errNone;
}

static inline void u_vibrato_v1_gather(u_vibrato_v1* p, i32 from, i32 count) {
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[1].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin1[i * 4 + c] = src[i];
	}
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[2].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin2[i * 4 + c] = src[i];
	}
}

static inline void u_vibrato_v1_scatter(u_vibrato_v1* p, i32 from, i32 count) {
}

tzpl_SErr u_vibrato_v1_init(u_vibrato_v1* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in1 = p->bin1; (void)in1;
	f32* in2 = p->bin2; (void)in2;

	// LOOP  0 [] Init 1
	p->v3 = (f32)(p->fs); // 1 Rate
	p->v30 = f64((f32)(p->sd)); // 10 Rate

	p->d0_wrpos = 0;
	u64 d0_size = nextPowerOfTwo(4+u64(ceil((0.102f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d0_mask = d0_size - 1;
	p->d0[0] = (f32*)calloc(d0_size, sizeof(f32));
	p->d0[1] = (f32*)calloc(d0_size, sizeof(f32));
	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_vibrato_v1_uninit(u_vibrato_v1* p) {
	free(p->d0[0]); p->d0[0] = nullptr;
	free(p->d0[1]); p->d0[1] = nullptr;
	return tzpl_errNone;
}

tzpl_SErr u_vibrato_v1_reset(u_vibrato_v1* p) {
	u_vibrato_v1_uninit(p);
	u_vibrato_v1_init(p);
	return tzpl_errNone;
}

void u_vibrato_v1_process(u_vibrato_v1* p, i32 off, i32 n) {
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
	if (pg1 == 2) {
	f32* __restrict r_in1 = p->bin1;
	f64* __restrict r_bv31 = p->bk31;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 4;
		f64* bv31 = r_bv31 + (bi) * pgS1 * 4;

		// LOOP  2 [0] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv31[i] = (f64(in1[i]) * p->v30); // 11 Rate
		}

		}
	} else if (pg1 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = p->bin1;
	f64* __restrict r_bv31 = p->bk31;
		f32* in1 = r_in1 + (bi) * 4;
		f64* bv31 = r_bv31 + (bi) * pgS1 * 4;

		// LOOP  2 [0] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv31[i] = (f64(in1[i]) * p->v30); // 11 Rate
		}

	}
	if (pg2 == 2) {
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_bv45 = p->bk45;
	f32* __restrict r_bv51 = p->bk51;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 4;
		f32* in2 = r_in2 + (bi) * 4;
		f32* bv45 = r_bv45 + (bi) * pgS2 * 4;
		f32* bv51 = r_bv51 + (bi) * pgS2 * 4;

		// LOOP  3 [0 1 2] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv45[i] = (p->v3 * std::min((std::max((-1.0f + std::exp2((0.083333336f * in2[i]))), 0.0f) / (6.2831855f * std::max(in1[i], 0.01f))), 0.05f)); // 4 Rate
			bv51[i] = (bv45[i] + 2.0f); // 5 Rate
		}

		}
	} else if (pg2 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_bv45 = p->bk45;
	f32* __restrict r_bv51 = p->bk51;
		f32* in1 = r_in1 + (bi) * 4;
		f32* in2 = r_in2 + (bi) * 4;
		f32* bv45 = r_bv45 + (bi) * pgS2 * 4;
		f32* bv51 = r_bv51 + (bi) * pgS2 * 4;

		// LOOP  3 [0 1 2] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv45[i] = (p->v3 * std::min((std::max((-1.0f + std::exp2((0.083333336f * in2[i]))), 0.0f) / (6.2831855f * std::max(in1[i], 0.01f))), 0.05f)); // 4 Rate
			bv51[i] = (bv45[i] + 2.0f); // 5 Rate
		}

	}
	{
	alignas(32) f64 l_d1[2]; std::memcpy(l_d1, p->d1, sizeof l_d1);
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f64* __restrict r_bv31 = p->bk31;
	f32* __restrict r_bv45 = p->bk45;
	f32* __restrict r_bv51 = p->bk51;
	for (i32 bi = off; bi < off + n; ++bi) {
		f64* bv31 = r_bv31 + (bi) * pgS1 * 4;
		f32* bv45 = r_bv45 + (bi) * pgS2 * 4;
		f32* bv51 = r_bv51 + (bi) * pgS2 * 4;

		// LOOP  4 [2 3] Audio 2
		for (usize i = 0; i < 2; ++i) {
			f64 v27 = l_d1[i]; // 6 FanOut
			r_out0[i][bi] = tzpl_delay_cubic_z(p->d0[i], p->d0_wrpos, p->d0_mask, (bv51[i] + (bv45[i] * tzpl_sinpi((2.0f * f32(v27)))))); // 14 Sink outlet
			p->d0[i][p->d0_wrpos & p->d0_mask] = r_in0[i][bi]; // 9
			f64 v32 = (v27 + bv31[i]); // 12 FanOut
			l_d1[i] = (v32 - std::floor(v32)); // 13
		}

		++p->d0_wrpos;
	}
	std::memcpy(p->d1, l_d1, sizeof l_d1);
	}
	u_vibrato_v1_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_vibrato_v1_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_vibrato_v1_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_vibrato_v1_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_vibrato_v1_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_vibrato_v1_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_vibrato_v1_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_vibrato_v1_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_vibrato_v1";
	def.funs = u_vibrato_v1_funs;
	def.num_ins = 3;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"rate", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 1000.0, 5.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"depth", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.3, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_vibrato_1

// ---- the general body: any other arguments
namespace tzplv_u_vibrato_g {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_vibrato_g_funs;

typedef struct u_vibrato_g {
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
	f32 v3;
	f64 v30;

	// block buffers (maxBlock rows)
	f64* bk31;
	f32* bk45;
	f32* bk51;

	// delays
	f32** d0;
	f64* d1;

	u64 d0_wrpos;
	u64 d0_mask;
	u64 d1_mask;
	// parameter groups: cached source versions
	u32* pgv2;
	u32* pgv1;
	u8 pg_first;

	// sizes that depend on the arguments, and each rounded up to 4
	i32 nd0, nd0p; // chans

} u_vibrato_g;

static void u_vibrato_g_release(u_vibrato_g* p) {
	free(p->bin0);
	free(p->bin1);
	free(p->bin2);
	free(p->bout0);
	free(p->bk31);
	free(p->bk45);
	free(p->bk51);
	free(p->d0);
	free(p->d1);
	free(p->pgv2);
	free(p->pgv1);
	free(p);
}

u_vibrato_g* u_vibrato_g_allocArgs(int32_t maxBlock, const int64_t* a) {
	u_vibrato_g* p = (u_vibrato_g*)calloc(1, sizeof(u_vibrato_g));
	if (!p) return nullptr;
	p->funs = u_vibrato_g_funs;
	p->nd0 = (i32)(a[0]); p->nd0p = (p->nd0 + 3) & ~3; // chans
	if (maxBlock < 1) maxBlock = 1;
	bool ok = true;
	ok &= (p->bin0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin1 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin2 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bout0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk31 = (f64*)calloc((size_t)maxBlock * p->nd0p, sizeof(f64))) != nullptr;
	ok &= (p->bk45 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk51 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->d0 = (decltype(p->d0))voice_calloc((size_t)(p->nd0p), sizeof(*p->d0))) != nullptr;
	ok &= (p->d1 = (decltype(p->d1))voice_calloc((size_t)(p->nd0p), sizeof(*p->d1))) != nullptr;
	ok &= (p->pgv2 = (decltype(p->pgv2))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv2))) != nullptr;
	ok &= (p->pgv1 = (decltype(p->pgv1))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv1))) != nullptr;
	if (!ok) { u_vibrato_g_release(p); return nullptr; }
	return p;
}

u_vibrato_g* u_vibrato_g_alloc(int32_t maxBlock) {
	const int64_t a[1] = {1};
	return u_vibrato_g_allocArgs(maxBlock, a);
}

tzpl_SErr u_vibrato_g_free(u_vibrato_g* p) {
	tzpl_SErr u_vibrato_g_uninit(u_vibrato_g* p);
	u_vibrato_g_uninit(p);
	u_vibrato_g_release(p);
	return tzpl_errNone;
}

static inline void u_vibrato_g_gather(u_vibrato_g* p, i32 from, i32 count) {
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, from, count, p->bin0);
	tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd0, p->nd0p, from, count, p->bin1);
	tzpl::dsp::portToBlock((f32* const*)p->ins[2].chans, p->nd0, p->nd0p, from, count, p->bin2);
}

static inline void u_vibrato_g_scatter(u_vibrato_g* p, i32 from, i32 count) {
	tzpl::dsp::blockToPort(p->bout0, p->nd0, p->nd0p, (f32* const*)p->outs[0].chans, from, count);
}

tzpl_SErr u_vibrato_g_init(u_vibrato_g* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in0 = p->bin0; (void)in0;
	f32* in1 = p->bin1; (void)in1;
	f32* in2 = p->bin2; (void)in2;

	// LOOP  0 [] Init 1
	p->v3 = (f32)(p->fs); // 1 Rate
	p->v30 = f64((f32)(p->sd)); // 10 Rate

	p->d0_wrpos = 0;
	u64 d0_size = nextPowerOfTwo(4+u64(ceil((0.102f * (f32)(p->fs))))+u64(p->maxBlock));
	p->d0_mask = d0_size - 1;
	for (int c = 0; c < p->nd0p; ++c) p->d0[c] = c <= p->nd0 ? (f32*)calloc(d0_size, sizeof(f32)) : p->d0[p->nd0];
	memset(p->pgv2, 0xff, sizeof(u32) * (size_t)p->nd0);
	memset(p->pgv1, 0xff, sizeof(u32) * (size_t)p->nd0);
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_vibrato_g_uninit(u_vibrato_g* p) {
	for (int c = 0; c < p->nd0p; ++c) { if (c <= p->nd0) free(p->d0[c]); p->d0[c] = nullptr; }
	return tzpl_errNone;
}

tzpl_SErr u_vibrato_g_reset(u_vibrato_g* p) {
	u_vibrato_g_uninit(p);
	u_vibrato_g_init(p);
	return tzpl_errNone;
}

void u_vibrato_g_process(u_vibrato_g* p, i32 off, i32 n) {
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
	if (pg1 == 2) {
	f32* __restrict r_in1 = p->bin1;
	f64* __restrict r_bv31 = p->bk31;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * p->nd0p;
		f64* bv31 = r_bv31 + (bi) * pgS1 * p->nd0p;

		// LOOP  2 [0] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f64x4*)(&bv31[i]) = (convert<f64>(*(f32x4*)(&in1[i])) * (f64x4)(p->v30)); // 11 Rate
		}

		}
	} else if (pg1 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = p->bin1;
	f64* __restrict r_bv31 = p->bk31;
		f32* in1 = r_in1 + (bi) * p->nd0p;
		f64* bv31 = r_bv31 + (bi) * pgS1 * p->nd0p;

		// LOOP  2 [0] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f64x4*)(&bv31[i]) = (convert<f64>(*(f32x4*)(&in1[i])) * (f64x4)(p->v30)); // 11 Rate
		}

	}
	if (pg2 == 2) {
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_bv45 = p->bk45;
	f32* __restrict r_bv51 = p->bk51;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * p->nd0p;
		f32* in2 = r_in2 + (bi) * p->nd0p;
		f32* bv45 = r_bv45 + (bi) * pgS2 * p->nd0p;
		f32* bv51 = r_bv51 + (bi) * pgS2 * p->nd0p;

		// LOOP  3 [0 1 2] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv45[i]) = ((f32x4)(p->v3) * min((max(((f32x4)(-1.0f) + exp2(((f32x4)(0.083333336f) * *(f32x4*)(&in2[i])))), (f32x4)(0.0f)) / ((f32x4)(6.2831855f) * max(*(f32x4*)(&in1[i]), (f32x4)(0.01f)))), (f32x4)(0.05f))); // 4 Rate
			*(f32x4*)(&bv51[i]) = (*(f32x4*)(&bv45[i]) + (f32x4)(2.0f)); // 5 Rate
		}

		}
	} else if (pg2 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_bv45 = p->bk45;
	f32* __restrict r_bv51 = p->bk51;
		f32* in1 = r_in1 + (bi) * p->nd0p;
		f32* in2 = r_in2 + (bi) * p->nd0p;
		f32* bv45 = r_bv45 + (bi) * pgS2 * p->nd0p;
		f32* bv51 = r_bv51 + (bi) * pgS2 * p->nd0p;

		// LOOP  3 [0 1 2] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv45[i]) = ((f32x4)(p->v3) * min((max(((f32x4)(-1.0f) + exp2(((f32x4)(0.083333336f) * *(f32x4*)(&in2[i])))), (f32x4)(0.0f)) / ((f32x4)(6.2831855f) * max(*(f32x4*)(&in1[i]), (f32x4)(0.01f)))), (f32x4)(0.05f))); // 4 Rate
			*(f32x4*)(&bv51[i]) = (*(f32x4*)(&bv45[i]) + (f32x4)(2.0f)); // 5 Rate
		}

	}
	{
	f32* __restrict r_in0 = p->bin0;
	f32* __restrict r_out0 = p->bout0;
	f64* __restrict r_bv31 = p->bk31;
	f32* __restrict r_bv45 = p->bk45;
	f32* __restrict r_bv51 = p->bk51;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * p->nd0p;
		f32* out0 = r_out0 + (bi) * p->nd0p;
		f64* bv31 = r_bv31 + (bi) * pgS1 * p->nd0p;
		f32* bv45 = r_bv45 + (bi) * pgS2 * p->nd0p;
		f32* bv51 = r_bv51 + (bi) * pgS2 * p->nd0p;

		// LOOP  4 [2 3] Audio chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			f64x4 v27 = *(f64x4*)(&p->d1[i]); // 6 FanOut
			*(f32x4*)&out0[i] = [&]() -> f32x4 { auto _off = (*(f32x4*)(&bv51[i]) + (*(f32x4*)(&bv45[i]) * sinpi(((f32x4)(2.0f) * convert<f32>(v27))))); _off[0] = tzpl_delay_time(_off[0]); u64 _di0 = u64(_off[0]); _off[1] = tzpl_delay_time(_off[1]); u64 _di1 = u64(_off[1]); _off[2] = tzpl_delay_time(_off[2]); u64 _di2 = u64(_off[2]); _off[3] = tzpl_delay_time(_off[3]); u64 _di3 = u64(_off[3]); f32x4 _s0 = f32x4{p->d0[i][(p->d0_wrpos - _di0 + 1) & p->d0_mask], p->d0[i + 1][(p->d0_wrpos - _di1 + 1) & p->d0_mask], p->d0[i + 2][(p->d0_wrpos - _di2 + 1) & p->d0_mask], p->d0[i + 3][(p->d0_wrpos - _di3 + 1) & p->d0_mask]}; f32x4 _s1 = f32x4{p->d0[i][(p->d0_wrpos - _di0) & p->d0_mask], p->d0[i + 1][(p->d0_wrpos - _di1) & p->d0_mask], p->d0[i + 2][(p->d0_wrpos - _di2) & p->d0_mask], p->d0[i + 3][(p->d0_wrpos - _di3) & p->d0_mask]}; f32x4 _s2 = f32x4{p->d0[i][(p->d0_wrpos - _di0 - 1) & p->d0_mask], p->d0[i + 1][(p->d0_wrpos - _di1 - 1) & p->d0_mask], p->d0[i + 2][(p->d0_wrpos - _di2 - 1) & p->d0_mask], p->d0[i + 3][(p->d0_wrpos - _di3 - 1) & p->d0_mask]}; f32x4 _s3 = f32x4{p->d0[i][(p->d0_wrpos - _di0 - 2) & p->d0_mask], p->d0[i + 1][(p->d0_wrpos - _di1 - 2) & p->d0_mask], p->d0[i + 2][(p->d0_wrpos - _di2 - 2) & p->d0_mask], p->d0[i + 3][(p->d0_wrpos - _di3 - 2) & p->d0_mask]}; f32x4 _frac = _off - trunc(_off); f32x4 _r = tzpl_interp_cubic(_s0, _s1, _s2, _s3, _frac); if (p->d0_wrpos < _di0 + 2) _r[0] = 0; if (p->d0_wrpos < _di1 + 2) _r[1] = 0; if (p->d0_wrpos < _di2 + 2) _r[2] = 0; if (p->d0_wrpos < _di3 + 2) _r[3] = 0; return _r; }(); // 14 Sink outlet
			f32x4 _dw0 = *(f32x4*)(&in0[i]); // 9 DelayWrite
			p->d0[i + 0][p->d0_wrpos & p->d0_mask] = _dw0[0];
			p->d0[i + 1][p->d0_wrpos & p->d0_mask] = _dw0[1];
			p->d0[i + 2][p->d0_wrpos & p->d0_mask] = _dw0[2];
			p->d0[i + 3][p->d0_wrpos & p->d0_mask] = _dw0[3];
			f64x4 v32 = (v27 + *(f64x4*)(&bv31[i])); // 12 FanOut
			*(f64x4*)(&p->d1[i]) = (v32 - floor(v32)); // 13 DelayWrite
		}

		++p->d0_wrpos;
	}
	}
	u_vibrato_g_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_vibrato_g_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_vibrato_g_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_vibrato_g_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_vibrato_g_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_vibrato_g_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_vibrato_g_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_vibrato_g_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_vibrato_g";
	def.funs = u_vibrato_g_funs;
	def.num_ins = 3;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"rate", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 1000.0, 5.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"depth", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.3, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}


static tzpl_SErr u_vibrato_g_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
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
	tzpl_ArgDefList list = {1, args, u_vibrato_g_shapes, (tzpl_SynthData* (*)(int32_t, const int64_t*))u_vibrato_g_allocArgs};
	return list;
}



} // namespace tzplv_u_vibrato_g

namespace {
struct u_vibrato_Variants {
	tzpl_SynthDef defs[2];
	u_vibrato_Variants() {
		defs[0] = tzplv_u_vibrato_0::load();
		defs[1] = tzplv_u_vibrato_1::load();
	}
};
u_vibrato_Variants const& u_vibrato_variants() { static u_vibrato_Variants v; return v; }
const int64_t u_vibrato_variantArgs[2][1] = {
	{1},
	{2},
};
int u_vibrato_findVariant(const int64_t* a) {
	for (int k = 0; k < 2; ++k) {
		bool same = true;
		for (int i = 0; i < 1; ++i) same = same && a[i] == u_vibrato_variantArgs[k][i];
		if (same) return k;
	}
	return -1;
}
} // namespace

static tzpl_SErr u_vibrato_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
	return tzplv_u_vibrato_g::loadArgDefs().shapes(a, ins, outs);
}

static tzpl_SynthData* u_vibrato_allocArgs(int32_t maxBlock, const int64_t* a) {
	int k = u_vibrato_findVariant(a);
	if (k < 0) return tzplv_u_vibrato_g::loadArgDefs().alloc(maxBlock, a);
	tzpl_SynthDef const& d = u_vibrato_variants().defs[k];
	tzpl_SynthData* p = d.funs.alloc(maxBlock);
	if (p) p->funs = d.funs;
	return p;
}

static tzpl_SynthDef load() {
	tzpl_SynthDef def = u_vibrato_variants().defs[0];
	def.name = "u_vibrato";
	return def;
}

static tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = {
		{"chans", 1},
	};
	tzpl_ArgDefList list = {1, args, u_vibrato_shapes, u_vibrato_allocArgs};
	return list;
}

extern "C" const tzpl_StaticPlugin tzplp_u_vibrato = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	loadArgDefs,
};
