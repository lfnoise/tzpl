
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

// ---- variant 0: u_osc(1)
namespace tzplv_u_osc_0 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_osc_v0_funs;

typedef struct u_osc_v0 {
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
	f64 v5;
	f32 v18;

	// block buffers (maxBlock rows)
	f64* rc0_x;
	f64* rc0_a;
	f64* rc0_b;
	f64* rc0_w;
	f64* bk6;
	f64* bk30;
	f64* bk31;
	f64* bk50;
	f64* bk36;
	f64* bk42;
	f64* bk58;
	f64* bk12;
	f64* bt2;

	// delays
	f64 d0;

	u64 d0_mask;
	tzpl_Buffer* buf0;
	// parameter groups: cached source versions
	u32 pgv0[1];
	u32 pgv1[1];
	u8 pg_first;

} u_osc_v0;

u_osc_v0* u_osc_v0_alloc(int32_t maxBlock) {
	u_osc_v0* p = (u_osc_v0*)calloc(1, sizeof(u_osc_v0));
	p->funs = u_osc_v0_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bk6 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->bk30 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->bk31 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->bk50 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->bk36 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->bk42 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->bk58 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->bk12 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->bt2 = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc0_x = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc0_a = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc0_b = (f64*)calloc((size_t)maxBlock * 1, sizeof(f64));
	p->rc0_w = (f64*)calloc((size_t)maxBlock * 1 + 1, sizeof(f64));
	return p;
}

tzpl_SErr u_osc_v0_free(u_osc_v0* p) {
	tzpl_SErr u_osc_v0_uninit(u_osc_v0* p);
	u_osc_v0_uninit(p);
	free(p->bk6);
	free(p->bk30);
	free(p->bk31);
	free(p->bk50);
	free(p->bk36);
	free(p->bk42);
	free(p->bk58);
	free(p->bk12);
	free(p->bt2);
	free(p->rc0_x);
	free(p->rc0_a);
	free(p->rc0_b);
	free(p->rc0_w);
	free(p);
	return tzpl_errNone;
}

static inline void u_osc_v0_gather(u_osc_v0* p, i32 from, i32 count) {
}

static inline void u_osc_v0_scatter(u_osc_v0* p, i32 from, i32 count) {
}

tzpl_SErr u_osc_v0_init(u_osc_v0* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z0[1] = {}; f32* in0 = z0; (void)in0;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;

	// LOOP  2 [] Init 1
	p->v5 = f64((f32)(p->sd)); // 3 Rate
	p->v18 = ((f32)(p->fs) * 0.5f); // 7 Rate

	p->buf0 = nullptr;
	memset(p->pgv0, 0xff, sizeof(p->pgv0));
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_osc_v0_uninit(u_osc_v0* p) {
	return tzpl_errNone;
}

tzpl_SErr u_osc_v0_reset(u_osc_v0* p) {
	tzpl_Buffer* save_buf0 = p->buf0;
	u_osc_v0_uninit(p);
	u_osc_v0_init(p);
	p->buf0 = save_buf0;
	return tzpl_errNone;
}

void u_osc_v0_process(u_osc_v0* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	// parameter groups: 0 cached, 1 compute once, 2 every sample
	u8 pgd0 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[0].isConst[c];
		u32 v = p->ins[0].version[c];
		u8 d = !k ? 2 : (v != p->pgv0[c] ? 1 : 0);
		if (d > pgd0) pgd0 = d;
		p->pgv0[c] = k ? v : 0xffffffffu;
	}
	u8 pgd1 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[1].isConst[c];
		u32 v = p->ins[1].version[c];
		u8 d = !k ? 2 : (v != p->pgv1[c] ? 1 : 0);
		if (d > pgd1) pgd1 = d;
		p->pgv1[c] = k ? v : 0xffffffffu;
	}
	u8 pg0 = std::max<u8>({p->pg_first, pgd0});
	u8 pg1 = std::max<u8>({p->pg_first, pgd1});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	if (pg0 == 2) {
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f64* __restrict r_bv6 = p->bk6;
	f64* __restrict r_bv30 = p->bk30;
	f64* __restrict r_bv31 = p->bk31;
	f64* __restrict r_bv50 = p->bk50;
	f64* __restrict r_bv36 = p->bk36;
	f64* __restrict r_bv42 = p->bk42;
	f64* __restrict r_bv58 = p->bk58;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f64& bv6 = r_bv6[(bi) * pgS0];
		f64& bv30 = r_bv30[(bi) * pgS0];
		f64& bv31 = r_bv31[(bi) * pgS0];
		f64& bv50 = r_bv50[(bi) * pgS0];
		f64& bv36 = r_bv36[(bi) * pgS0];
		f64& bv42 = r_bv42[(bi) * pgS0];
		f64& bv58 = r_bv58[(bi) * pgS0];

		// LOOP  1 [2] Block 1
		bv6 = (f64(in0[0]) * p->v5); // 4 Rate
		bv30 = f64(std::min(std::max((3.0f * std::log2((p->v18 / std::max(std::abs(in0[0]), 1e-06f)))), 0.0f), 29.0f)); // 8 Rate
		bv31 = std::floor(bv30); // 9 Rate
		bv50 = (1.0 + (bv31 * 16388.0)); // 10 Rate
		bv36 = std::min(std::max((bv30 - bv31), 0.0), 1.0); // 16 Rate
		bv42 = ((bv36 * bv36) * (3.0 - (2.0 * bv36))); // 17 Rate
		bv58 = (1.0 + ((bv31 + 1.0) * 16388.0)); // 18 Rate

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f64* __restrict r_bv6 = p->bk6;
	f64* __restrict r_bv30 = p->bk30;
	f64* __restrict r_bv31 = p->bk31;
	f64* __restrict r_bv50 = p->bk50;
	f64* __restrict r_bv36 = p->bk36;
	f64* __restrict r_bv42 = p->bk42;
	f64* __restrict r_bv58 = p->bk58;
		f32* in0 = r_in0 + (bi) * 1;
		f64& bv6 = r_bv6[(bi) * pgS0];
		f64& bv30 = r_bv30[(bi) * pgS0];
		f64& bv31 = r_bv31[(bi) * pgS0];
		f64& bv50 = r_bv50[(bi) * pgS0];
		f64& bv36 = r_bv36[(bi) * pgS0];
		f64& bv42 = r_bv42[(bi) * pgS0];
		f64& bv58 = r_bv58[(bi) * pgS0];

		// LOOP  1 [2] Block 1
		bv6 = (f64(in0[0]) * p->v5); // 4 Rate
		bv30 = f64(std::min(std::max((3.0f * std::log2((p->v18 / std::max(std::abs(in0[0]), 1e-06f)))), 0.0f), 29.0f)); // 8 Rate
		bv31 = std::floor(bv30); // 9 Rate
		bv50 = (1.0 + (bv31 * 16388.0)); // 10 Rate
		bv36 = std::min(std::max((bv30 - bv31), 0.0), 1.0); // 16 Rate
		bv42 = ((bv36 * bv36) * (3.0 - (2.0 * bv36))); // 17 Rate
		bv58 = (1.0 + ((bv31 + 1.0) * 16388.0)); // 18 Rate

	}
	if (pg1 == 2) {
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f64* __restrict r_bv12 = p->bk12;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f64& bv12 = r_bv12[(bi) * pgS1];

		// LOOP  3 [] Block 1
		bv12 = f64(in1[0]); // 12 Rate

		}
	} else if (pg1 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f64* __restrict r_bv12 = p->bk12;
		f32* in1 = r_in1 + (bi) * 1;
		f64& bv12 = r_bv12[(bi) * pgS1];

		// LOOP  3 [] Block 1
		bv12 = f64(in1[0]); // 12 Rate

	}
	{ // recurrence 0: block form (scan+wrap)
	f64* __restrict r_x = p->rc0_x;
	f64* __restrict r_a = p->rc0_a;
	f64* __restrict r_b = p->rc0_b;
	f64* __restrict r_w = p->rc0_w + 1;
	{
	f64* __restrict r_bv6 = p->bk6;
	for (i32 bi = off; bi < off + n; ++bi) {
		f64& bv6 = r_bv6[(bi) * pgS0];
		r_x[bi] = bv6;
	}
	}
	f64 s = p->d0;
	r_w[off - 1] = s;
	tzpl::dsp::scanSumWrapBlock(r_x + off, r_w + off, n, s);
	{
	f64* __restrict r_bv6 = p->bk6;
	f64* __restrict r_v2 = p->bt2;
	for (i32 bi = off; bi < off + n; ++bi) {
		f64& bv6 = r_bv6[(bi) * pgS0];
		f64& v2 = r_v2[bi];
		f64 rv = r_w[bi - 1];

		// LOOP  0 [1] Audio 1
		v2 = rv; // 1 FanOut
		f64 v7 = (v2 + bv6); // 5 FanOut

	}
	}
	p->d0 = s;
	}
	{
	f32* __restrict r_out0 = (f32*)p->outs[0].chans[0];
	f64* __restrict r_bv50 = p->bk50;
	f64* __restrict r_bv42 = p->bk42;
	f64* __restrict r_bv58 = p->bk58;
	f64* __restrict r_bv12 = p->bk12;
	f64* __restrict r_v2 = p->bt2;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* out0 = r_out0 + (bi) * 1;
		f64& bv50 = r_bv50[(bi) * pgS0];
		f64& bv42 = r_bv42[(bi) * pgS0];
		f64& bv58 = r_bv58[(bi) * pgS0];
		f64& bv12 = r_bv12[(bi) * pgS1];
		f64& v2 = r_v2[bi];

		// LOOP  4 [0 1 3] Audio 1
		f64 v13 = (v2 + bv12); // 13 FanOut
		f64 v44 = ((v13 - std::floor(v13)) * 16384.0); // 14 FanOut
		f64 v52 = (p->buf0 ? tzpl_buf_linear(p->buf0->data[0], p->buf0->length, f64((bv50 + v44))) : 0.0); // 15 FanOut
		out0[0] = f32((v52 + (bv42 * ((p->buf0 ? tzpl_buf_linear(p->buf0->data[0], p->buf0->length, f64((bv58 + v44))) : 0.0) - v52)))); // 19 Sink outlet

	}
	}
	u_osc_v0_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_Buffer* u_osc_v0_swapBuffer(u_osc_v0* p, i64 bufID, tzpl_Buffer* newBuf) {
	tzpl_Buffer* old = nullptr;
	switch (bufID) {
		case 0: old = p->buf0; p->buf0 = newBuf; break;
	}
	return old;
}

tzpl_SynthFuns u_osc_v0_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_osc_v0_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_osc_v0_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_osc_v0_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_osc_v0_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_osc_v0_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_osc_v0_process,
	.swapBuffer = (tzpl_Buffer* (*)(tzpl_SynthData*, int64_t, tzpl_Buffer*))u_osc_v0_swapBuffer,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_osc_v0";
	def.funs = u_osc_v0_funs;
	def.num_ins = 2;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"fm", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 20000.0, 440.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"pm", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}


tzpl_BufferDefList loadBufferDefs() {
	tzpl_BufferDefList list;
	list.num_buffers = 1;
	list.buffers = (tzpl_BufferDef*)calloc(list.num_buffers, sizeof(tzpl_BufferDef));
	list.buffers[0] = {"buf0", {{{1, 1, 1, 1}, 1}, tzpl_kF64, tzpl_constRate}, 0};
	return list;
}




} // namespace tzplv_u_osc_0

// ---- variant 1: u_osc(2)
namespace tzplv_u_osc_1 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_osc_v1_funs;

typedef struct u_osc_v1 {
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

	// instance variables
	f64 v5;
	f32 v18;

	// block buffers (maxBlock rows)
	f64* bk6;
	f64* bk30;
	f64* bk31;
	f64* bk50;
	f64* bk36;
	f64* bk42;
	f64* bk58;
	f64* bk12;

	// delays
	f64 d0[2];

	u64 d0_mask;
	tzpl_Buffer* buf0;
	// parameter groups: cached source versions
	u32 pgv0[2];
	u32 pgv1[2];
	u8 pg_first;

} u_osc_v1;

u_osc_v1* u_osc_v1_alloc(int32_t maxBlock) {
	u_osc_v1* p = (u_osc_v1*)calloc(1, sizeof(u_osc_v1));
	p->funs = u_osc_v1_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bin0 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bin1 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk6 = (f64*)calloc((size_t)maxBlock * 4, sizeof(f64));
	p->bk30 = (f64*)calloc((size_t)maxBlock * 4, sizeof(f64));
	p->bk31 = (f64*)calloc((size_t)maxBlock * 4, sizeof(f64));
	p->bk50 = (f64*)calloc((size_t)maxBlock * 4, sizeof(f64));
	p->bk36 = (f64*)calloc((size_t)maxBlock * 4, sizeof(f64));
	p->bk42 = (f64*)calloc((size_t)maxBlock * 4, sizeof(f64));
	p->bk58 = (f64*)calloc((size_t)maxBlock * 4, sizeof(f64));
	p->bk12 = (f64*)calloc((size_t)maxBlock * 4, sizeof(f64));
	return p;
}

tzpl_SErr u_osc_v1_free(u_osc_v1* p) {
	tzpl_SErr u_osc_v1_uninit(u_osc_v1* p);
	u_osc_v1_uninit(p);
	free(p->bin0);
	free(p->bin1);
	free(p->bk6);
	free(p->bk30);
	free(p->bk31);
	free(p->bk50);
	free(p->bk36);
	free(p->bk42);
	free(p->bk58);
	free(p->bk12);
	free(p);
	return tzpl_errNone;
}

static inline void u_osc_v1_gather(u_osc_v1* p, i32 from, i32 count) {
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[0].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin0[i * 4 + c] = src[i];
	}
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[1].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin1[i * 4 + c] = src[i];
	}
}

static inline void u_osc_v1_scatter(u_osc_v1* p, i32 from, i32 count) {
}

tzpl_SErr u_osc_v1_init(u_osc_v1* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in0 = p->bin0; (void)in0;
	f32* in1 = p->bin1; (void)in1;

	// LOOP  2 [] Init 1
	p->v5 = f64((f32)(p->sd)); // 3 Rate
	p->v18 = ((f32)(p->fs) * 0.5f); // 7 Rate

	p->buf0 = nullptr;
	memset(p->pgv0, 0xff, sizeof(p->pgv0));
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_osc_v1_uninit(u_osc_v1* p) {
	return tzpl_errNone;
}

tzpl_SErr u_osc_v1_reset(u_osc_v1* p) {
	tzpl_Buffer* save_buf0 = p->buf0;
	u_osc_v1_uninit(p);
	u_osc_v1_init(p);
	p->buf0 = save_buf0;
	return tzpl_errNone;
}

void u_osc_v1_process(u_osc_v1* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	// parameter groups: 0 cached, 1 compute once, 2 every sample
	u8 pgd0 = 0;
	for (int c = 0; c < 2; ++c) {
		bool k = p->ins[0].isConst[c];
		u32 v = p->ins[0].version[c];
		u8 d = !k ? 2 : (v != p->pgv0[c] ? 1 : 0);
		if (d > pgd0) pgd0 = d;
		p->pgv0[c] = k ? v : 0xffffffffu;
	}
	u8 pgd1 = 0;
	for (int c = 0; c < 2; ++c) {
		bool k = p->ins[1].isConst[c];
		u32 v = p->ins[1].version[c];
		u8 d = !k ? 2 : (v != p->pgv1[c] ? 1 : 0);
		if (d > pgd1) pgd1 = d;
		p->pgv1[c] = k ? v : 0xffffffffu;
	}
	u8 pg0 = std::max<u8>({p->pg_first, pgd0});
	u8 pg1 = std::max<u8>({p->pg_first, pgd1});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	if (p->pg_first || pgd0) for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[0].chans[c];
		for (i32 i = off; i < off + n; ++i) p->bin0[i * 4 + c] = src[i];
	}
	if (p->pg_first || pgd1) for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[1].chans[c];
		for (i32 i = off; i < off + n; ++i) p->bin1[i * 4 + c] = src[i];
	}
	if (pg0 == 2) {
	f32* __restrict r_in0 = p->bin0;
	f64* __restrict r_bv6 = p->bk6;
	f64* __restrict r_bv30 = p->bk30;
	f64* __restrict r_bv31 = p->bk31;
	f64* __restrict r_bv50 = p->bk50;
	f64* __restrict r_bv36 = p->bk36;
	f64* __restrict r_bv42 = p->bk42;
	f64* __restrict r_bv58 = p->bk58;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 4;
		f64* bv6 = r_bv6 + (bi) * pgS0 * 4;
		f64* bv30 = r_bv30 + (bi) * pgS0 * 4;
		f64* bv31 = r_bv31 + (bi) * pgS0 * 4;
		f64* bv50 = r_bv50 + (bi) * pgS0 * 4;
		f64* bv36 = r_bv36 + (bi) * pgS0 * 4;
		f64* bv42 = r_bv42 + (bi) * pgS0 * 4;
		f64* bv58 = r_bv58 + (bi) * pgS0 * 4;

		// LOOP  1 [2] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv6[i] = (f64(in0[i]) * p->v5); // 4 Rate
			bv30[i] = f64(std::min(std::max((3.0f * std::log2((p->v18 / std::max(std::abs(in0[i]), 1e-06f)))), 0.0f), 29.0f)); // 8 Rate
			bv31[i] = std::floor(bv30[i]); // 9 Rate
			bv50[i] = (1.0 + (bv31[i] * 16388.0)); // 10 Rate
			bv36[i] = std::min(std::max((bv30[i] - bv31[i]), 0.0), 1.0); // 16 Rate
			bv42[i] = ((bv36[i] * bv36[i]) * (3.0 - (2.0 * bv36[i]))); // 17 Rate
			bv58[i] = (1.0 + ((bv31[i] + 1.0) * 16388.0)); // 18 Rate
		}

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in0 = p->bin0;
	f64* __restrict r_bv6 = p->bk6;
	f64* __restrict r_bv30 = p->bk30;
	f64* __restrict r_bv31 = p->bk31;
	f64* __restrict r_bv50 = p->bk50;
	f64* __restrict r_bv36 = p->bk36;
	f64* __restrict r_bv42 = p->bk42;
	f64* __restrict r_bv58 = p->bk58;
		f32* in0 = r_in0 + (bi) * 4;
		f64* bv6 = r_bv6 + (bi) * pgS0 * 4;
		f64* bv30 = r_bv30 + (bi) * pgS0 * 4;
		f64* bv31 = r_bv31 + (bi) * pgS0 * 4;
		f64* bv50 = r_bv50 + (bi) * pgS0 * 4;
		f64* bv36 = r_bv36 + (bi) * pgS0 * 4;
		f64* bv42 = r_bv42 + (bi) * pgS0 * 4;
		f64* bv58 = r_bv58 + (bi) * pgS0 * 4;

		// LOOP  1 [2] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv6[i] = (f64(in0[i]) * p->v5); // 4 Rate
			bv30[i] = f64(std::min(std::max((3.0f * std::log2((p->v18 / std::max(std::abs(in0[i]), 1e-06f)))), 0.0f), 29.0f)); // 8 Rate
			bv31[i] = std::floor(bv30[i]); // 9 Rate
			bv50[i] = (1.0 + (bv31[i] * 16388.0)); // 10 Rate
			bv36[i] = std::min(std::max((bv30[i] - bv31[i]), 0.0), 1.0); // 16 Rate
			bv42[i] = ((bv36[i] * bv36[i]) * (3.0 - (2.0 * bv36[i]))); // 17 Rate
			bv58[i] = (1.0 + ((bv31[i] + 1.0) * 16388.0)); // 18 Rate
		}

	}
	if (pg1 == 2) {
	f32* __restrict r_in1 = p->bin1;
	f64* __restrict r_bv12 = p->bk12;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 4;
		f64* bv12 = r_bv12 + (bi) * pgS1 * 4;

		// LOOP  3 [] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv12[i] = f64(in1[i]); // 12 Rate
		}

		}
	} else if (pg1 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = p->bin1;
	f64* __restrict r_bv12 = p->bk12;
		f32* in1 = r_in1 + (bi) * 4;
		f64* bv12 = r_bv12 + (bi) * pgS1 * 4;

		// LOOP  3 [] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv12[i] = f64(in1[i]); // 12 Rate
		}

	}
	{
	alignas(32) f64 l_d0[2]; std::memcpy(l_d0, p->d0, sizeof l_d0);
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f64* __restrict r_bv6 = p->bk6;
	f64* __restrict r_bv50 = p->bk50;
	f64* __restrict r_bv42 = p->bk42;
	f64* __restrict r_bv58 = p->bk58;
	f64* __restrict r_bv12 = p->bk12;
	for (i32 bi = off; bi < off + n; ++bi) {
		f64* bv6 = r_bv6 + (bi) * pgS0 * 4;
		f64* bv50 = r_bv50 + (bi) * pgS0 * 4;
		f64* bv42 = r_bv42 + (bi) * pgS0 * 4;
		f64* bv58 = r_bv58 + (bi) * pgS0 * 4;
		f64* bv12 = r_bv12 + (bi) * pgS1 * 4;

		// LOOP  0 [1 3] Audio 2
		for (usize i = 0; i < 2; ++i) {
			f64 v2 = l_d0[i]; // 1 FanOut
			f64 v7 = (v2 + bv6[i]); // 5 FanOut
			l_d0[i] = (v7 - std::floor(v7)); // 6
			f64 v13 = (v2 + bv12[i]); // 13 FanOut
			f64 v44 = ((v13 - std::floor(v13)) * 16384.0); // 14 FanOut
			f64 v52 = (p->buf0 ? tzpl_buf_linear(p->buf0->data[0], p->buf0->length, f64((bv50[i] + v44))) : 0.0); // 15 FanOut
			r_out0[i][bi] = f32((v52 + (bv42[i] * ((p->buf0 ? tzpl_buf_linear(p->buf0->data[0], p->buf0->length, f64((bv58[i] + v44))) : 0.0) - v52)))); // 19 Sink outlet
		}

	}
	std::memcpy(p->d0, l_d0, sizeof l_d0);
	}
	u_osc_v1_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_Buffer* u_osc_v1_swapBuffer(u_osc_v1* p, i64 bufID, tzpl_Buffer* newBuf) {
	tzpl_Buffer* old = nullptr;
	switch (bufID) {
		case 0: old = p->buf0; p->buf0 = newBuf; break;
	}
	return old;
}

tzpl_SynthFuns u_osc_v1_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_osc_v1_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_osc_v1_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_osc_v1_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_osc_v1_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_osc_v1_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_osc_v1_process,
	.swapBuffer = (tzpl_Buffer* (*)(tzpl_SynthData*, int64_t, tzpl_Buffer*))u_osc_v1_swapBuffer,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_osc_v1";
	def.funs = u_osc_v1_funs;
	def.num_ins = 2;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"fm", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 20000.0, 440.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"pm", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}


tzpl_BufferDefList loadBufferDefs() {
	tzpl_BufferDefList list;
	list.num_buffers = 1;
	list.buffers = (tzpl_BufferDef*)calloc(list.num_buffers, sizeof(tzpl_BufferDef));
	list.buffers[0] = {"buf0", {{{1, 1, 1, 1}, 1}, tzpl_kF64, tzpl_constRate}, 0};
	return list;
}




} // namespace tzplv_u_osc_1

// ---- the general body: any other arguments
namespace tzplv_u_osc_g {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_osc_g_funs;

typedef struct u_osc_g {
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
	f64 v5;
	f32 v18;

	// block buffers (maxBlock rows)
	f64* bk6;
	f64* bk30;
	f64* bk31;
	f64* bk50;
	f64* bk36;
	f64* bk42;
	f64* bk58;
	f64* bk12;

	// delays
	f64* d0;

	u64 d0_mask;
	tzpl_Buffer* buf0;
	// parameter groups: cached source versions
	u32* pgv0;
	u32* pgv1;
	u8 pg_first;

	// sizes that depend on the arguments, and each rounded up to 4
	i32 nd0, nd0p; // chans

} u_osc_g;

static void u_osc_g_release(u_osc_g* p) {
	free(p->bin0);
	free(p->bin1);
	free(p->bout0);
	free(p->bk6);
	free(p->bk30);
	free(p->bk31);
	free(p->bk50);
	free(p->bk36);
	free(p->bk42);
	free(p->bk58);
	free(p->bk12);
	free(p->d0);
	free(p->pgv0);
	free(p->pgv1);
	free(p);
}

u_osc_g* u_osc_g_allocArgs(int32_t maxBlock, const int64_t* a) {
	u_osc_g* p = (u_osc_g*)calloc(1, sizeof(u_osc_g));
	if (!p) return nullptr;
	p->funs = u_osc_g_funs;
	p->nd0 = (i32)(a[0]); p->nd0p = (p->nd0 + 3) & ~3; // chans
	if (maxBlock < 1) maxBlock = 1;
	bool ok = true;
	ok &= (p->bin0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin1 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bout0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk6 = (f64*)calloc((size_t)maxBlock * p->nd0p, sizeof(f64))) != nullptr;
	ok &= (p->bk30 = (f64*)calloc((size_t)maxBlock * p->nd0p, sizeof(f64))) != nullptr;
	ok &= (p->bk31 = (f64*)calloc((size_t)maxBlock * p->nd0p, sizeof(f64))) != nullptr;
	ok &= (p->bk50 = (f64*)calloc((size_t)maxBlock * p->nd0p, sizeof(f64))) != nullptr;
	ok &= (p->bk36 = (f64*)calloc((size_t)maxBlock * p->nd0p, sizeof(f64))) != nullptr;
	ok &= (p->bk42 = (f64*)calloc((size_t)maxBlock * p->nd0p, sizeof(f64))) != nullptr;
	ok &= (p->bk58 = (f64*)calloc((size_t)maxBlock * p->nd0p, sizeof(f64))) != nullptr;
	ok &= (p->bk12 = (f64*)calloc((size_t)maxBlock * p->nd0p, sizeof(f64))) != nullptr;
	ok &= (p->d0 = (decltype(p->d0))voice_calloc((size_t)(p->nd0p), sizeof(*p->d0))) != nullptr;
	ok &= (p->pgv0 = (decltype(p->pgv0))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv0))) != nullptr;
	ok &= (p->pgv1 = (decltype(p->pgv1))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv1))) != nullptr;
	if (!ok) { u_osc_g_release(p); return nullptr; }
	return p;
}

u_osc_g* u_osc_g_alloc(int32_t maxBlock) {
	const int64_t a[1] = {1};
	return u_osc_g_allocArgs(maxBlock, a);
}

tzpl_SErr u_osc_g_free(u_osc_g* p) {
	tzpl_SErr u_osc_g_uninit(u_osc_g* p);
	u_osc_g_uninit(p);
	u_osc_g_release(p);
	return tzpl_errNone;
}

static inline void u_osc_g_gather(u_osc_g* p, i32 from, i32 count) {
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, from, count, p->bin0);
	tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd0, p->nd0p, from, count, p->bin1);
}

static inline void u_osc_g_scatter(u_osc_g* p, i32 from, i32 count) {
	tzpl::dsp::blockToPort(p->bout0, p->nd0, p->nd0p, (f32* const*)p->outs[0].chans, from, count);
}

tzpl_SErr u_osc_g_init(u_osc_g* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in0 = p->bin0; (void)in0;
	f32* in1 = p->bin1; (void)in1;

	// LOOP  2 [] Init 1
	p->v5 = f64((f32)(p->sd)); // 3 Rate
	p->v18 = ((f32)(p->fs) * 0.5f); // 7 Rate

	p->buf0 = nullptr;
	memset(p->pgv0, 0xff, sizeof(u32) * (size_t)p->nd0);
	memset(p->pgv1, 0xff, sizeof(u32) * (size_t)p->nd0);
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_osc_g_uninit(u_osc_g* p) {
	return tzpl_errNone;
}

tzpl_SErr u_osc_g_reset(u_osc_g* p) {
	tzpl_Buffer* save_buf0 = p->buf0;
	u_osc_g_uninit(p);
	u_osc_g_init(p);
	p->buf0 = save_buf0;
	return tzpl_errNone;
}

void u_osc_g_process(u_osc_g* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	// parameter groups: 0 cached, 1 compute once, 2 every sample
	u8 pgd0 = 0;
	for (int c = 0; c < p->nd0; ++c) {
		bool k = p->ins[0].isConst[c];
		u32 v = p->ins[0].version[c];
		u8 d = !k ? 2 : (v != p->pgv0[c] ? 1 : 0);
		if (d > pgd0) pgd0 = d;
		p->pgv0[c] = k ? v : 0xffffffffu;
	}
	u8 pgd1 = 0;
	for (int c = 0; c < p->nd0; ++c) {
		bool k = p->ins[1].isConst[c];
		u32 v = p->ins[1].version[c];
		u8 d = !k ? 2 : (v != p->pgv1[c] ? 1 : 0);
		if (d > pgd1) pgd1 = d;
		p->pgv1[c] = k ? v : 0xffffffffu;
	}
	u8 pg0 = std::max<u8>({p->pg_first, pgd0});
	u8 pg1 = std::max<u8>({p->pg_first, pgd1});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	if (p->pg_first || pgd0) tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, off, n, p->bin0);
	if (p->pg_first || pgd1) tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd0, p->nd0p, off, n, p->bin1);
	if (pg0 == 2) {
	f32* __restrict r_in0 = p->bin0;
	f64* __restrict r_bv6 = p->bk6;
	f64* __restrict r_bv30 = p->bk30;
	f64* __restrict r_bv31 = p->bk31;
	f64* __restrict r_bv50 = p->bk50;
	f64* __restrict r_bv36 = p->bk36;
	f64* __restrict r_bv42 = p->bk42;
	f64* __restrict r_bv58 = p->bk58;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * p->nd0p;
		f64* bv6 = r_bv6 + (bi) * pgS0 * p->nd0p;
		f64* bv30 = r_bv30 + (bi) * pgS0 * p->nd0p;
		f64* bv31 = r_bv31 + (bi) * pgS0 * p->nd0p;
		f64* bv50 = r_bv50 + (bi) * pgS0 * p->nd0p;
		f64* bv36 = r_bv36 + (bi) * pgS0 * p->nd0p;
		f64* bv42 = r_bv42 + (bi) * pgS0 * p->nd0p;
		f64* bv58 = r_bv58 + (bi) * pgS0 * p->nd0p;

		// LOOP  1 [2] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f64x4*)(&bv6[i]) = (convert<f64>(*(f32x4*)(&in0[i])) * (f64x4)(p->v5)); // 4 Rate
			*(f64x4*)(&bv30[i]) = convert<f64>(min(max(((f32x4)(3.0f) * log2(((f32x4)(p->v18) / max(abs(*(f32x4*)(&in0[i])), (f32x4)(1e-06f))))), (f32x4)(0.0f)), (f32x4)(29.0f))); // 8 Rate
			*(f64x4*)(&bv31[i]) = floor(*(f64x4*)(&bv30[i])); // 9 Rate
			*(f64x4*)(&bv50[i]) = ((f64x4)(1.0) + (*(f64x4*)(&bv31[i]) * (f64x4)(16388.0))); // 10 Rate
			*(f64x4*)(&bv36[i]) = min(max((*(f64x4*)(&bv30[i]) - *(f64x4*)(&bv31[i])), (f64x4)(0.0)), (f64x4)(1.0)); // 16 Rate
			*(f64x4*)(&bv42[i]) = ((*(f64x4*)(&bv36[i]) * *(f64x4*)(&bv36[i])) * ((f64x4)(3.0) - ((f64x4)(2.0) * *(f64x4*)(&bv36[i])))); // 17 Rate
			*(f64x4*)(&bv58[i]) = ((f64x4)(1.0) + ((*(f64x4*)(&bv31[i]) + (f64x4)(1.0)) * (f64x4)(16388.0))); // 18 Rate
		}

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in0 = p->bin0;
	f64* __restrict r_bv6 = p->bk6;
	f64* __restrict r_bv30 = p->bk30;
	f64* __restrict r_bv31 = p->bk31;
	f64* __restrict r_bv50 = p->bk50;
	f64* __restrict r_bv36 = p->bk36;
	f64* __restrict r_bv42 = p->bk42;
	f64* __restrict r_bv58 = p->bk58;
		f32* in0 = r_in0 + (bi) * p->nd0p;
		f64* bv6 = r_bv6 + (bi) * pgS0 * p->nd0p;
		f64* bv30 = r_bv30 + (bi) * pgS0 * p->nd0p;
		f64* bv31 = r_bv31 + (bi) * pgS0 * p->nd0p;
		f64* bv50 = r_bv50 + (bi) * pgS0 * p->nd0p;
		f64* bv36 = r_bv36 + (bi) * pgS0 * p->nd0p;
		f64* bv42 = r_bv42 + (bi) * pgS0 * p->nd0p;
		f64* bv58 = r_bv58 + (bi) * pgS0 * p->nd0p;

		// LOOP  1 [2] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f64x4*)(&bv6[i]) = (convert<f64>(*(f32x4*)(&in0[i])) * (f64x4)(p->v5)); // 4 Rate
			*(f64x4*)(&bv30[i]) = convert<f64>(min(max(((f32x4)(3.0f) * log2(((f32x4)(p->v18) / max(abs(*(f32x4*)(&in0[i])), (f32x4)(1e-06f))))), (f32x4)(0.0f)), (f32x4)(29.0f))); // 8 Rate
			*(f64x4*)(&bv31[i]) = floor(*(f64x4*)(&bv30[i])); // 9 Rate
			*(f64x4*)(&bv50[i]) = ((f64x4)(1.0) + (*(f64x4*)(&bv31[i]) * (f64x4)(16388.0))); // 10 Rate
			*(f64x4*)(&bv36[i]) = min(max((*(f64x4*)(&bv30[i]) - *(f64x4*)(&bv31[i])), (f64x4)(0.0)), (f64x4)(1.0)); // 16 Rate
			*(f64x4*)(&bv42[i]) = ((*(f64x4*)(&bv36[i]) * *(f64x4*)(&bv36[i])) * ((f64x4)(3.0) - ((f64x4)(2.0) * *(f64x4*)(&bv36[i])))); // 17 Rate
			*(f64x4*)(&bv58[i]) = ((f64x4)(1.0) + ((*(f64x4*)(&bv31[i]) + (f64x4)(1.0)) * (f64x4)(16388.0))); // 18 Rate
		}

	}
	if (pg1 == 2) {
	f32* __restrict r_in1 = p->bin1;
	f64* __restrict r_bv12 = p->bk12;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * p->nd0p;
		f64* bv12 = r_bv12 + (bi) * pgS1 * p->nd0p;

		// LOOP  3 [] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f64x4*)(&bv12[i]) = convert<f64>(*(f32x4*)(&in1[i])); // 12 Rate
		}

		}
	} else if (pg1 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = p->bin1;
	f64* __restrict r_bv12 = p->bk12;
		f32* in1 = r_in1 + (bi) * p->nd0p;
		f64* bv12 = r_bv12 + (bi) * pgS1 * p->nd0p;

		// LOOP  3 [] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f64x4*)(&bv12[i]) = convert<f64>(*(f32x4*)(&in1[i])); // 12 Rate
		}

	}
	{
	f32* __restrict r_out0 = p->bout0;
	f64* __restrict r_bv6 = p->bk6;
	f64* __restrict r_bv50 = p->bk50;
	f64* __restrict r_bv42 = p->bk42;
	f64* __restrict r_bv58 = p->bk58;
	f64* __restrict r_bv12 = p->bk12;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* out0 = r_out0 + (bi) * p->nd0p;
		f64* bv6 = r_bv6 + (bi) * pgS0 * p->nd0p;
		f64* bv50 = r_bv50 + (bi) * pgS0 * p->nd0p;
		f64* bv42 = r_bv42 + (bi) * pgS0 * p->nd0p;
		f64* bv58 = r_bv58 + (bi) * pgS0 * p->nd0p;
		f64* bv12 = r_bv12 + (bi) * pgS1 * p->nd0p;

		// LOOP  0 [1 3] Audio chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			f64x4 v2 = *(f64x4*)(&p->d0[i]); // 1 FanOut
			f64x4 v7 = (v2 + *(f64x4*)(&bv6[i])); // 5 FanOut
			*(f64x4*)(&p->d0[i]) = (v7 - floor(v7)); // 6 DelayWrite
			f64x4 v13 = (v2 + *(f64x4*)(&bv12[i])); // 13 FanOut
			f64x4 v44 = ((v13 - floor(v13)) * (f64x4)(16384.0)); // 14 FanOut
			f64x4 v52 = [&]() -> f64x4 { auto _b = p->buf0; return f64x4{(_b ? tzpl_buf_linear(_b->data[0], _b->length, f64(((*(f64x4*)(&bv50[i]) + v44))[0])) : 0.0), (_b ? tzpl_buf_linear(_b->data[0], _b->length, f64(((*(f64x4*)(&bv50[i]) + v44))[1])) : 0.0), (_b ? tzpl_buf_linear(_b->data[0], _b->length, f64(((*(f64x4*)(&bv50[i]) + v44))[2])) : 0.0), (_b ? tzpl_buf_linear(_b->data[0], _b->length, f64(((*(f64x4*)(&bv50[i]) + v44))[3])) : 0.0)}; }(); // 15 FanOut
			*(f32x4*)&out0[i] = convert<f32>((v52 + (*(f64x4*)(&bv42[i]) * ([&]() -> f64x4 { auto _b = p->buf0; return f64x4{(_b ? tzpl_buf_linear(_b->data[0], _b->length, f64(((*(f64x4*)(&bv58[i]) + v44))[0])) : 0.0), (_b ? tzpl_buf_linear(_b->data[0], _b->length, f64(((*(f64x4*)(&bv58[i]) + v44))[1])) : 0.0), (_b ? tzpl_buf_linear(_b->data[0], _b->length, f64(((*(f64x4*)(&bv58[i]) + v44))[2])) : 0.0), (_b ? tzpl_buf_linear(_b->data[0], _b->length, f64(((*(f64x4*)(&bv58[i]) + v44))[3])) : 0.0)}; }() - v52)))); // 19 Sink outlet
		}

	}
	}
	u_osc_g_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_Buffer* u_osc_g_swapBuffer(u_osc_g* p, i64 bufID, tzpl_Buffer* newBuf) {
	tzpl_Buffer* old = nullptr;
	switch (bufID) {
		case 0: old = p->buf0; p->buf0 = newBuf; break;
	}
	return old;
}

tzpl_SynthFuns u_osc_g_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_osc_g_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_osc_g_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_osc_g_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_osc_g_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_osc_g_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_osc_g_process,
	.swapBuffer = (tzpl_Buffer* (*)(tzpl_SynthData*, int64_t, tzpl_Buffer*))u_osc_g_swapBuffer,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_osc_g";
	def.funs = u_osc_g_funs;
	def.num_ins = 2;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"fm", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 20000.0, 440.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"pm", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}


static tzpl_SErr u_osc_g_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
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
	tzpl_ArgDefList list = {1, args, u_osc_g_shapes, (tzpl_SynthData* (*)(int32_t, const int64_t*))u_osc_g_allocArgs};
	return list;
}

tzpl_BufferDefList loadBufferDefs() {
	tzpl_BufferDefList list;
	list.num_buffers = 1;
	list.buffers = (tzpl_BufferDef*)calloc(list.num_buffers, sizeof(tzpl_BufferDef));
	list.buffers[0] = {"buf0", {{{1, 1, 1, 1}, 1}, tzpl_kF64, tzpl_constRate}, 0};
	return list;
}




} // namespace tzplv_u_osc_g

namespace {
struct u_osc_Variants {
	tzpl_SynthDef defs[2];
	u_osc_Variants() {
		defs[0] = tzplv_u_osc_0::load();
		defs[1] = tzplv_u_osc_1::load();
	}
};
u_osc_Variants const& u_osc_variants() { static u_osc_Variants v; return v; }
const int64_t u_osc_variantArgs[2][1] = {
	{1},
	{2},
};
int u_osc_findVariant(const int64_t* a) {
	for (int k = 0; k < 2; ++k) {
		bool same = true;
		for (int i = 0; i < 1; ++i) same = same && a[i] == u_osc_variantArgs[k][i];
		if (same) return k;
	}
	return -1;
}
} // namespace

static tzpl_SErr u_osc_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
	return tzplv_u_osc_g::loadArgDefs().shapes(a, ins, outs);
}

static tzpl_SynthData* u_osc_allocArgs(int32_t maxBlock, const int64_t* a) {
	int k = u_osc_findVariant(a);
	if (k < 0) return tzplv_u_osc_g::loadArgDefs().alloc(maxBlock, a);
	tzpl_SynthDef const& d = u_osc_variants().defs[k];
	tzpl_SynthData* p = d.funs.alloc(maxBlock);
	if (p) p->funs = d.funs;
	return p;
}

static tzpl_SynthDef load() {
	tzpl_SynthDef def = u_osc_variants().defs[0];
	def.name = "u_osc";
	return def;
}

static tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = {
		{"chans", 1},
	};
	tzpl_ArgDefList list = {1, args, u_osc_shapes, u_osc_allocArgs};
	return list;
}

static tzpl_BufferDefList loadBufferDefs() { return tzplv_u_osc_0::loadBufferDefs(); }

extern "C" const tzpl_StaticPlugin tzplp_u_osc = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	loadBufferDefs,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	loadArgDefs,
};
