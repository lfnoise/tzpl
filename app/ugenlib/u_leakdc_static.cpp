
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

// ---- variant 0: u_leakdc(1)
namespace tzplv_u_leakdc_0 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_leakdc_v0_funs;

typedef struct u_leakdc_v0 {
	tzpl_SynthFuns funs;
	struct tzpl_Engine* engine;
	struct tzpl_Node* node;
	int32_t num_ins;
	int32_t num_outs;
	int32_t maxBlock;
	tzpl_InPort* ins;
	tzpl_OutPort* outs;
	double fs, sd; // sample rate, sample dur

	// block buffers (maxBlock rows)
	f32* rc0_x;
	f32* rc0_a;
	f32* rc0_b;
	f32* rc0_w;
	tzpl::dsp::BlockStateSpaceIO<f32, 2, 1, 1> ss0[1];
	u8 ssv0;
	f32* bt7;

	// delays
	f32 d0;
	f32 d1;

	u64 d0_mask;
	u64 d1_mask;
	// parameter groups: cached source versions
	u32 pgv1[1];
	u8 pg_first;

} u_leakdc_v0;

u_leakdc_v0* u_leakdc_v0_alloc(int32_t maxBlock) {
	u_leakdc_v0* p = (u_leakdc_v0*)calloc(1, sizeof(u_leakdc_v0));
	p->funs = u_leakdc_v0_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bt7 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_x = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_a = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_b = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_w = (f32*)calloc((size_t)maxBlock * 1 + 1, sizeof(f32));
	return p;
}

tzpl_SErr u_leakdc_v0_free(u_leakdc_v0* p) {
	tzpl_SErr u_leakdc_v0_uninit(u_leakdc_v0* p);
	u_leakdc_v0_uninit(p);
	free(p->bt7);
	free(p->rc0_x);
	free(p->rc0_a);
	free(p->rc0_b);
	free(p->rc0_w);
	free(p);
	return tzpl_errNone;
}

static inline void u_leakdc_v0_gather(u_leakdc_v0* p, i32 from, i32 count) {
}

static inline void u_leakdc_v0_scatter(u_leakdc_v0* p, i32 from, i32 count) {
}

tzpl_SErr u_leakdc_v0_init(u_leakdc_v0* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z0[1] = {}; f32* in0 = z0; (void)in0;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_leakdc_v0_uninit(u_leakdc_v0* p) {
	return tzpl_errNone;
}

tzpl_SErr u_leakdc_v0_reset(u_leakdc_v0* p) {
	u_leakdc_v0_uninit(p);
	u_leakdc_v0_init(p);
	return tzpl_errNone;
}

void u_leakdc_v0_process(u_leakdc_v0* p, i32 off, i32 n) {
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
	{ // recurrence 0: block state space (2 states, 1 in, 1 out, 1 chans)
	if (pgS0) {
	{
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_v7 = p->bt7;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32* in1 = r_in1 + (bi) * 1;
		f32& v7 = r_v7[bi];

		// LOOP  0 [1] Audio 1
		v7 = ((in0[0] - p->d0) + (in1[0] * p->d1)); // 4 FanOut
		p->d0 = in0[0]; // 2
		p->d1 = v7; // 5

	}
	}
	} else {
	{
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
		i32 bi = off;
		f32* in1 = r_in1 + (bi) * 1;
		bool rebuild = !p->ssv0 || pg0 == 1;
		auto step = [&](auto* s, auto const* x, auto* y) {
			using W = std::remove_pointer_t<decltype(s)>;
			(void)x;
			W n0 = W(((x[0] - s[1]) + ((in1[0]) * s[0])));
			W n1 = W(x[0]);
			y[0] = W(((x[0] - s[1]) + ((in1[0]) * s[0])));
			s[0] = n0;
			s[1] = n1;
		};
		if (rebuild) p->ss0[0] = tzpl::dsp::BlockStateSpaceIO<f32, 2, 1, 1>::build(step);
		f32 s[2] = {p->d1, p->d0};
		f32 const* xin[1] = {(f32*)p->ins[0].chans[0] + off * 1};
		int xinc[1] = {1};
		f32* yout[1] = {p->bt7 + off * 1};
		int yinc[1] = {1};
		tzpl::dsp::runStateSpaceIO(p->ss0[0], step, s, xin, xinc, yout, yinc, n);
		p->d1 = s[0];
		p->d0 = s[1];
		p->ssv0 = 1;
	}
	}
	}
	{
	f32* __restrict r_out0 = (f32*)p->outs[0].chans[0];
	f32* __restrict r_v7 = p->bt7;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* out0 = r_out0 + (bi) * 1;
		f32& v7 = r_v7[bi];

		// LOOP  2 [0] Audio 1
		out0[0] = v7; // 6 Sink outlet

	}
	}
	u_leakdc_v0_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_leakdc_v0_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_leakdc_v0_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_leakdc_v0_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_leakdc_v0_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_leakdc_v0_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_leakdc_v0_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_leakdc_v0_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_leakdc_v0";
	def.funs = u_leakdc_v0_funs;
	def.num_ins = 2;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"k", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.995, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_leakdc_0

// ---- variant 1: u_leakdc(2)
namespace tzplv_u_leakdc_1 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_leakdc_v1_funs;

typedef struct u_leakdc_v1 {
	tzpl_SynthFuns funs;
	struct tzpl_Engine* engine;
	struct tzpl_Node* node;
	int32_t num_ins;
	int32_t num_outs;
	int32_t maxBlock;
	tzpl_InPort* ins;
	tzpl_OutPort* outs;
	double fs, sd; // sample rate, sample dur

	// block buffers (maxBlock rows)
	f32* rc0_x;
	f32* rc0_a;
	f32* rc0_b;
	f32* rc0_w;
	tzpl::dsp::BlockStateSpaceIO<f32, 2, 1, 1> ss0[2];
	u8 ssv0;
	f32* bt7;

	// delays
	f32 d0[2];
	f32 d1[2];

	u64 d0_mask;
	u64 d1_mask;
	// parameter groups: cached source versions
	u32 pgv1[2];
	u8 pg_first;

} u_leakdc_v1;

u_leakdc_v1* u_leakdc_v1_alloc(int32_t maxBlock) {
	u_leakdc_v1* p = (u_leakdc_v1*)calloc(1, sizeof(u_leakdc_v1));
	p->funs = u_leakdc_v1_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bt7 = (f32*)calloc((size_t)maxBlock * 2, sizeof(f32));
	p->rc0_x = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_a = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_b = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_w = (f32*)calloc((size_t)maxBlock * 1 + 1, sizeof(f32));
	return p;
}

tzpl_SErr u_leakdc_v1_free(u_leakdc_v1* p) {
	tzpl_SErr u_leakdc_v1_uninit(u_leakdc_v1* p);
	u_leakdc_v1_uninit(p);
	free(p->bt7);
	free(p->rc0_x);
	free(p->rc0_a);
	free(p->rc0_b);
	free(p->rc0_w);
	free(p);
	return tzpl_errNone;
}

static inline void u_leakdc_v1_gather(u_leakdc_v1* p, i32 from, i32 count) {
}

static inline void u_leakdc_v1_scatter(u_leakdc_v1* p, i32 from, i32 count) {
}

tzpl_SErr u_leakdc_v1_init(u_leakdc_v1* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_leakdc_v1_uninit(u_leakdc_v1* p) {
	return tzpl_errNone;
}

tzpl_SErr u_leakdc_v1_reset(u_leakdc_v1* p) {
	u_leakdc_v1_uninit(p);
	u_leakdc_v1_init(p);
	return tzpl_errNone;
}

void u_leakdc_v1_process(u_leakdc_v1* p, i32 off, i32 n) {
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
	{ // recurrence 0: block state space (2 states, 1 in, 1 out, 2 chans)
	if (pgS0) {
	{
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* const* __restrict r_in1 = (f32* const*)p->ins[1].chans;
	f32* __restrict r_v7 = p->bt7;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* v7 = r_v7 + (bi);

		// LOOP  0 [1] Audio 2
		for (usize i = 0; i < 2; ++i) {
			v7[(i) * mb] = ((r_in0[i][bi] - p->d0[i]) + (r_in1[i][bi] * p->d1[i])); // 4 FanOut
			p->d0[i] = r_in0[i][bi]; // 2
			p->d1[i] = v7[(i) * mb]; // 5
		}

	}
	}
	} else {
	{
	f32* const* __restrict r_in1 = (f32* const*)p->ins[1].chans;
		i32 bi = off;
		bool rebuild = !p->ssv0 || pg0 == 1;
		for (int c = 0; c < 2; ++c) {
			auto step = [&](auto* s, auto const* x, auto* y) {
			using W = std::remove_pointer_t<decltype(s)>;
			(void)x;
			W n0 = W(((x[0] - s[1]) + ((r_in1[c][bi]) * s[0])));
			W n1 = W(x[0]);
			y[0] = W(((x[0] - s[1]) + ((r_in1[c][bi]) * s[0])));
			s[0] = n0;
			s[1] = n1;
			};
			if (rebuild) p->ss0[c] = tzpl::dsp::BlockStateSpaceIO<f32, 2, 1, 1>::build(step);
			f32 s[2] = {p->d1[c], p->d0[c]};
			f32 const* xin[1] = {(f32*)p->ins[0].chans[c] + off};
			int xinc[1] = {1};
			f32* yout[1] = {p->bt7 + c * mb + off};
			int yinc[1] = {1};
			tzpl::dsp::runStateSpaceIO(p->ss0[c], step, s, xin, xinc, yout, yinc, n);
			p->d1[c] = s[0];
			p->d0[c] = s[1];
		}
		p->ssv0 = 1;
	}
	}
	}
	{
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f32* __restrict r_v7 = p->bt7;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* v7 = r_v7 + (bi);

		// LOOP  2 [0] Audio 2
		for (usize i = 0; i < 2; ++i) {
			r_out0[i][bi] = v7[(i) * mb]; // 6 Sink outlet
		}

	}
	}
	u_leakdc_v1_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_leakdc_v1_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_leakdc_v1_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_leakdc_v1_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_leakdc_v1_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_leakdc_v1_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_leakdc_v1_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_leakdc_v1_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_leakdc_v1";
	def.funs = u_leakdc_v1_funs;
	def.num_ins = 2;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"k", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.995, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_leakdc_1

// ---- the general body: any other arguments
namespace tzplv_u_leakdc_g {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_leakdc_g_funs;

typedef struct u_leakdc_g {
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

	// delays
	f32* d0;
	f32* d1;

	u64 d0_mask;
	u64 d1_mask;
	// parameter groups: cached source versions
	u32* pgv1;
	u8 pg_first;

	// sizes that depend on the arguments, and each rounded up to 4
	i32 nd0, nd0p; // chans

} u_leakdc_g;

static void u_leakdc_g_release(u_leakdc_g* p) {
	free(p->bin0);
	free(p->bin1);
	free(p->bout0);
	free(p->d0);
	free(p->d1);
	free(p->pgv1);
	free(p);
}

u_leakdc_g* u_leakdc_g_allocArgs(int32_t maxBlock, const int64_t* a) {
	u_leakdc_g* p = (u_leakdc_g*)calloc(1, sizeof(u_leakdc_g));
	if (!p) return nullptr;
	p->funs = u_leakdc_g_funs;
	p->nd0 = (i32)(a[0]); p->nd0p = (p->nd0 + 3) & ~3; // chans
	if (maxBlock < 1) maxBlock = 1;
	bool ok = true;
	ok &= (p->bin0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin1 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bout0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->d0 = (decltype(p->d0))voice_calloc((size_t)(p->nd0p), sizeof(*p->d0))) != nullptr;
	ok &= (p->d1 = (decltype(p->d1))voice_calloc((size_t)(p->nd0p), sizeof(*p->d1))) != nullptr;
	ok &= (p->pgv1 = (decltype(p->pgv1))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv1))) != nullptr;
	if (!ok) { u_leakdc_g_release(p); return nullptr; }
	return p;
}

u_leakdc_g* u_leakdc_g_alloc(int32_t maxBlock) {
	const int64_t a[1] = {1};
	return u_leakdc_g_allocArgs(maxBlock, a);
}

tzpl_SErr u_leakdc_g_free(u_leakdc_g* p) {
	tzpl_SErr u_leakdc_g_uninit(u_leakdc_g* p);
	u_leakdc_g_uninit(p);
	u_leakdc_g_release(p);
	return tzpl_errNone;
}

static inline void u_leakdc_g_gather(u_leakdc_g* p, i32 from, i32 count) {
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, from, count, p->bin0);
	tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd0, p->nd0p, from, count, p->bin1);
}

static inline void u_leakdc_g_scatter(u_leakdc_g* p, i32 from, i32 count) {
	tzpl::dsp::blockToPort(p->bout0, p->nd0, p->nd0p, (f32* const*)p->outs[0].chans, from, count);
}

tzpl_SErr u_leakdc_g_init(u_leakdc_g* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in0 = p->bin0; (void)in0;
	f32* in1 = p->bin1; (void)in1;
	memset(p->pgv1, 0xff, sizeof(u32) * (size_t)p->nd0);
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_leakdc_g_uninit(u_leakdc_g* p) {
	return tzpl_errNone;
}

tzpl_SErr u_leakdc_g_reset(u_leakdc_g* p) {
	u_leakdc_g_uninit(p);
	u_leakdc_g_init(p);
	return tzpl_errNone;
}

void u_leakdc_g_process(u_leakdc_g* p, i32 off, i32 n) {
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
	f32* __restrict r_in0 = p->bin0;
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_out0 = p->bout0;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * p->nd0p;
		f32* in1 = r_in1 + (bi) * p->nd0p;
		f32* out0 = r_out0 + (bi) * p->nd0p;

		// LOOP  0 [1] Audio chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			f32x4 v7 = ((*(f32x4*)(&in0[i]) - *(f32x4*)(&p->d0[i])) + (*(f32x4*)(&in1[i]) * *(f32x4*)(&p->d1[i]))); // 4 FanOut
			*(f32x4*)(&p->d0[i]) = *(f32x4*)(&in0[i]); // 2 DelayWrite
			*(f32x4*)(&p->d1[i]) = v7; // 5 DelayWrite
			*(f32x4*)&out0[i] = v7; // 6 Sink outlet
		}

	}
	}
	u_leakdc_g_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_leakdc_g_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_leakdc_g_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_leakdc_g_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_leakdc_g_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_leakdc_g_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_leakdc_g_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_leakdc_g_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_leakdc_g";
	def.funs = u_leakdc_g_funs;
	def.num_ins = 2;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"x", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"k", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.995, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}


static tzpl_SErr u_leakdc_g_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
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
	tzpl_ArgDefList list = {1, args, u_leakdc_g_shapes, (tzpl_SynthData* (*)(int32_t, const int64_t*))u_leakdc_g_allocArgs};
	return list;
}



} // namespace tzplv_u_leakdc_g

namespace {
struct u_leakdc_Variants {
	tzpl_SynthDef defs[2];
	u_leakdc_Variants() {
		defs[0] = tzplv_u_leakdc_0::load();
		defs[1] = tzplv_u_leakdc_1::load();
	}
};
u_leakdc_Variants const& u_leakdc_variants() { static u_leakdc_Variants v; return v; }
const int64_t u_leakdc_variantArgs[2][1] = {
	{1},
	{2},
};
int u_leakdc_findVariant(const int64_t* a) {
	for (int k = 0; k < 2; ++k) {
		bool same = true;
		for (int i = 0; i < 1; ++i) same = same && a[i] == u_leakdc_variantArgs[k][i];
		if (same) return k;
	}
	return -1;
}
} // namespace

static tzpl_SErr u_leakdc_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
	return tzplv_u_leakdc_g::loadArgDefs().shapes(a, ins, outs);
}

static tzpl_SynthData* u_leakdc_allocArgs(int32_t maxBlock, const int64_t* a) {
	int k = u_leakdc_findVariant(a);
	if (k < 0) return tzplv_u_leakdc_g::loadArgDefs().alloc(maxBlock, a);
	tzpl_SynthDef const& d = u_leakdc_variants().defs[k];
	tzpl_SynthData* p = d.funs.alloc(maxBlock);
	if (p) p->funs = d.funs;
	return p;
}

static tzpl_SynthDef load() {
	tzpl_SynthDef def = u_leakdc_variants().defs[0];
	def.name = "u_leakdc";
	return def;
}

static tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = {
		{"chans", 1},
	};
	tzpl_ArgDefList list = {1, args, u_leakdc_shapes, u_leakdc_allocArgs};
	return list;
}

extern "C" const tzpl_StaticPlugin tzplp_u_leakdc = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	loadArgDefs,
};
