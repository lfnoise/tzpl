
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

// ---- variant 0: u_bufRdL(1)
namespace tzplv_u_bufRdL_0 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_bufRdL_v0_funs;

typedef struct u_bufRdL_v0 {
	tzpl_SynthFuns funs;
	struct tzpl_Engine* engine;
	struct tzpl_Node* node;
	int32_t num_ins;
	int32_t num_outs;
	int32_t maxBlock;
	tzpl_InPort* ins;
	tzpl_OutPort* outs;
	double fs, sd; // sample rate, sample dur

	tzpl_Buffer* buf0;
} u_bufRdL_v0;

u_bufRdL_v0* u_bufRdL_v0_alloc(int32_t maxBlock) {
	u_bufRdL_v0* p = (u_bufRdL_v0*)calloc(1, sizeof(u_bufRdL_v0));
	p->funs = u_bufRdL_v0_funs;
	if (maxBlock < 1) maxBlock = 1;
	return p;
}

tzpl_SErr u_bufRdL_v0_free(u_bufRdL_v0* p) {
	tzpl_SErr u_bufRdL_v0_uninit(u_bufRdL_v0* p);
	u_bufRdL_v0_uninit(p);
	free(p);
	return tzpl_errNone;
}

static inline void u_bufRdL_v0_gather(u_bufRdL_v0* p, i32 from, i32 count) {
}

static inline void u_bufRdL_v0_scatter(u_bufRdL_v0* p, i32 from, i32 count) {
}

tzpl_SErr u_bufRdL_v0_init(u_bufRdL_v0* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z0[1] = {}; f32* in0 = z0; (void)in0;
	p->buf0 = nullptr;
	return tzpl_errNone;
}

tzpl_SErr u_bufRdL_v0_uninit(u_bufRdL_v0* p) {
	return tzpl_errNone;
}

tzpl_SErr u_bufRdL_v0_reset(u_bufRdL_v0* p) {
	tzpl_Buffer* save_buf0 = p->buf0;
	u_bufRdL_v0_uninit(p);
	u_bufRdL_v0_init(p);
	p->buf0 = save_buf0;
	return tzpl_errNone;
}

void u_bufRdL_v0_process(u_bufRdL_v0* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	{
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_out0 = (f32*)p->outs[0].chans[0];
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32* out0 = r_out0 + (bi) * 1;

		// LOOP  0 [] Audio 1
		out0[0] = f32((p->buf0 ? tzpl_buf_linear(p->buf0->data[0], p->buf0->length, f64(in0[0])) : 0.0)); // 2 Sink outlet

	}
	}
	u_bufRdL_v0_scatter(p, off, n);
}

tzpl_Buffer* u_bufRdL_v0_swapBuffer(u_bufRdL_v0* p, i64 bufID, tzpl_Buffer* newBuf) {
	tzpl_Buffer* old = nullptr;
	switch (bufID) {
		case 0: old = p->buf0; p->buf0 = newBuf; break;
	}
	return old;
}

tzpl_SynthFuns u_bufRdL_v0_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_bufRdL_v0_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_bufRdL_v0_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_bufRdL_v0_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_bufRdL_v0_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_bufRdL_v0_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_bufRdL_v0_process,
	.swapBuffer = (tzpl_Buffer* (*)(tzpl_SynthData*, int64_t, tzpl_Buffer*))u_bufRdL_v0_swapBuffer,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_bufRdL_v0";
	def.funs = u_bufRdL_v0_funs;
	def.num_ins = 1;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"index", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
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




} // namespace tzplv_u_bufRdL_0

// ---- variant 1: u_bufRdL(2)
namespace tzplv_u_bufRdL_1 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_bufRdL_v1_funs;

typedef struct u_bufRdL_v1 {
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

	tzpl_Buffer* buf0;
} u_bufRdL_v1;

u_bufRdL_v1* u_bufRdL_v1_alloc(int32_t maxBlock) {
	u_bufRdL_v1* p = (u_bufRdL_v1*)calloc(1, sizeof(u_bufRdL_v1));
	p->funs = u_bufRdL_v1_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bin0 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	return p;
}

tzpl_SErr u_bufRdL_v1_free(u_bufRdL_v1* p) {
	tzpl_SErr u_bufRdL_v1_uninit(u_bufRdL_v1* p);
	u_bufRdL_v1_uninit(p);
	free(p->bin0);
	free(p);
	return tzpl_errNone;
}

static inline void u_bufRdL_v1_gather(u_bufRdL_v1* p, i32 from, i32 count) {
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[0].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin0[i * 4 + c] = src[i];
	}
}

static inline void u_bufRdL_v1_scatter(u_bufRdL_v1* p, i32 from, i32 count) {
}

tzpl_SErr u_bufRdL_v1_init(u_bufRdL_v1* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in0 = p->bin0; (void)in0;
	p->buf0 = nullptr;
	return tzpl_errNone;
}

tzpl_SErr u_bufRdL_v1_uninit(u_bufRdL_v1* p) {
	return tzpl_errNone;
}

tzpl_SErr u_bufRdL_v1_reset(u_bufRdL_v1* p) {
	tzpl_Buffer* save_buf0 = p->buf0;
	u_bufRdL_v1_uninit(p);
	u_bufRdL_v1_init(p);
	p->buf0 = save_buf0;
	return tzpl_errNone;
}

void u_bufRdL_v1_process(u_bufRdL_v1* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[0].chans[c];
		for (i32 i = off; i < off + n; ++i) p->bin0[i * 4 + c] = src[i];
	}
	{
	f32* __restrict r_in0 = p->bin0;
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 4;

		// LOOP  0 [] Audio 2
		for (usize i = 0; i < 2; ++i) {
			r_out0[i][bi] = f32((p->buf0 ? tzpl_buf_linear(p->buf0->data[0], p->buf0->length, f64(in0[i])) : 0.0)); // 2 Sink outlet
		}

	}
	}
	u_bufRdL_v1_scatter(p, off, n);
}

tzpl_Buffer* u_bufRdL_v1_swapBuffer(u_bufRdL_v1* p, i64 bufID, tzpl_Buffer* newBuf) {
	tzpl_Buffer* old = nullptr;
	switch (bufID) {
		case 0: old = p->buf0; p->buf0 = newBuf; break;
	}
	return old;
}

tzpl_SynthFuns u_bufRdL_v1_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_bufRdL_v1_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_bufRdL_v1_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_bufRdL_v1_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_bufRdL_v1_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_bufRdL_v1_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_bufRdL_v1_process,
	.swapBuffer = (tzpl_Buffer* (*)(tzpl_SynthData*, int64_t, tzpl_Buffer*))u_bufRdL_v1_swapBuffer,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_bufRdL_v1";
	def.funs = u_bufRdL_v1_funs;
	def.num_ins = 1;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"index", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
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




} // namespace tzplv_u_bufRdL_1

// ---- the general body: any other arguments
namespace tzplv_u_bufRdL_g {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_bufRdL_g_funs;

typedef struct u_bufRdL_g {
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

	tzpl_Buffer* buf0;
	// sizes that depend on the arguments, and each rounded up to 4
	i32 nd0, nd0p; // chans

} u_bufRdL_g;

static void u_bufRdL_g_release(u_bufRdL_g* p) {
	free(p->bin0);
	free(p->bout0);
	free(p);
}

u_bufRdL_g* u_bufRdL_g_allocArgs(int32_t maxBlock, const int64_t* a) {
	u_bufRdL_g* p = (u_bufRdL_g*)calloc(1, sizeof(u_bufRdL_g));
	if (!p) return nullptr;
	p->funs = u_bufRdL_g_funs;
	p->nd0 = (i32)(a[0]); p->nd0p = (p->nd0 + 3) & ~3; // chans
	if (maxBlock < 1) maxBlock = 1;
	bool ok = true;
	ok &= (p->bin0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bout0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	if (!ok) { u_bufRdL_g_release(p); return nullptr; }
	return p;
}

u_bufRdL_g* u_bufRdL_g_alloc(int32_t maxBlock) {
	const int64_t a[1] = {1};
	return u_bufRdL_g_allocArgs(maxBlock, a);
}

tzpl_SErr u_bufRdL_g_free(u_bufRdL_g* p) {
	tzpl_SErr u_bufRdL_g_uninit(u_bufRdL_g* p);
	u_bufRdL_g_uninit(p);
	u_bufRdL_g_release(p);
	return tzpl_errNone;
}

static inline void u_bufRdL_g_gather(u_bufRdL_g* p, i32 from, i32 count) {
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, from, count, p->bin0);
}

static inline void u_bufRdL_g_scatter(u_bufRdL_g* p, i32 from, i32 count) {
	tzpl::dsp::blockToPort(p->bout0, p->nd0, p->nd0p, (f32* const*)p->outs[0].chans, from, count);
}

tzpl_SErr u_bufRdL_g_init(u_bufRdL_g* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in0 = p->bin0; (void)in0;
	p->buf0 = nullptr;
	return tzpl_errNone;
}

tzpl_SErr u_bufRdL_g_uninit(u_bufRdL_g* p) {
	return tzpl_errNone;
}

tzpl_SErr u_bufRdL_g_reset(u_bufRdL_g* p) {
	tzpl_Buffer* save_buf0 = p->buf0;
	u_bufRdL_g_uninit(p);
	u_bufRdL_g_init(p);
	p->buf0 = save_buf0;
	return tzpl_errNone;
}

void u_bufRdL_g_process(u_bufRdL_g* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, off, n, p->bin0);
	{
	f32* __restrict r_in0 = p->bin0;
	f32* __restrict r_out0 = p->bout0;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * p->nd0p;
		f32* out0 = r_out0 + (bi) * p->nd0p;

		// LOOP  0 [] Audio chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)&out0[i] = convert<f32>([&]() -> f64x4 { auto _b = p->buf0; return f64x4{(_b ? tzpl_buf_linear(_b->data[0], _b->length, f64((*(f32x4*)(&in0[i]))[0])) : 0.0), (_b ? tzpl_buf_linear(_b->data[0], _b->length, f64((*(f32x4*)(&in0[i]))[1])) : 0.0), (_b ? tzpl_buf_linear(_b->data[0], _b->length, f64((*(f32x4*)(&in0[i]))[2])) : 0.0), (_b ? tzpl_buf_linear(_b->data[0], _b->length, f64((*(f32x4*)(&in0[i]))[3])) : 0.0)}; }()); // 2 Sink outlet
		}

	}
	}
	u_bufRdL_g_scatter(p, off, n);
}

tzpl_Buffer* u_bufRdL_g_swapBuffer(u_bufRdL_g* p, i64 bufID, tzpl_Buffer* newBuf) {
	tzpl_Buffer* old = nullptr;
	switch (bufID) {
		case 0: old = p->buf0; p->buf0 = newBuf; break;
	}
	return old;
}

tzpl_SynthFuns u_bufRdL_g_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_bufRdL_g_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_bufRdL_g_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_bufRdL_g_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_bufRdL_g_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_bufRdL_g_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_bufRdL_g_process,
	.swapBuffer = (tzpl_Buffer* (*)(tzpl_SynthData*, int64_t, tzpl_Buffer*))u_bufRdL_g_swapBuffer,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_bufRdL_g";
	def.funs = u_bufRdL_g_funs;
	def.num_ins = 1;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"index", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}


static tzpl_SErr u_bufRdL_g_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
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
	tzpl_ArgDefList list = {1, args, u_bufRdL_g_shapes, (tzpl_SynthData* (*)(int32_t, const int64_t*))u_bufRdL_g_allocArgs};
	return list;
}

tzpl_BufferDefList loadBufferDefs() {
	tzpl_BufferDefList list;
	list.num_buffers = 1;
	list.buffers = (tzpl_BufferDef*)calloc(list.num_buffers, sizeof(tzpl_BufferDef));
	list.buffers[0] = {"buf0", {{{1, 1, 1, 1}, 1}, tzpl_kF64, tzpl_constRate}, 0};
	return list;
}




} // namespace tzplv_u_bufRdL_g

namespace {
struct u_bufRdL_Variants {
	tzpl_SynthDef defs[2];
	u_bufRdL_Variants() {
		defs[0] = tzplv_u_bufRdL_0::load();
		defs[1] = tzplv_u_bufRdL_1::load();
	}
};
u_bufRdL_Variants const& u_bufRdL_variants() { static u_bufRdL_Variants v; return v; }
const int64_t u_bufRdL_variantArgs[2][1] = {
	{1},
	{2},
};
int u_bufRdL_findVariant(const int64_t* a) {
	for (int k = 0; k < 2; ++k) {
		bool same = true;
		for (int i = 0; i < 1; ++i) same = same && a[i] == u_bufRdL_variantArgs[k][i];
		if (same) return k;
	}
	return -1;
}
} // namespace

static tzpl_SErr u_bufRdL_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
	return tzplv_u_bufRdL_g::loadArgDefs().shapes(a, ins, outs);
}

static tzpl_SynthData* u_bufRdL_allocArgs(int32_t maxBlock, const int64_t* a) {
	int k = u_bufRdL_findVariant(a);
	if (k < 0) return tzplv_u_bufRdL_g::loadArgDefs().alloc(maxBlock, a);
	tzpl_SynthDef const& d = u_bufRdL_variants().defs[k];
	tzpl_SynthData* p = d.funs.alloc(maxBlock);
	if (p) p->funs = d.funs;
	return p;
}

static tzpl_SynthDef load() {
	tzpl_SynthDef def = u_bufRdL_variants().defs[0];
	def.name = "u_bufRdL";
	return def;
}

static tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = {
		{"chans", 1},
	};
	tzpl_ArgDefList list = {1, args, u_bufRdL_shapes, u_bufRdL_allocArgs};
	return list;
}

static tzpl_BufferDefList loadBufferDefs() { return tzplv_u_bufRdL_0::loadBufferDefs(); }

extern "C" const tzpl_StaticPlugin tzplp_u_bufRdL = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	loadBufferDefs,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	loadArgDefs,
};
