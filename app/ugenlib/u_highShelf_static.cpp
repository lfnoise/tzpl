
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

// ---- variant 0: u_highShelf(1)
namespace tzplv_u_highShelf_0 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_highShelf_v0_funs;

typedef struct u_highShelf_v0 {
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
	f32 v11;

	// block buffers (maxBlock rows)
	f32* rc0_x;
	f32* rc0_a;
	f32* rc0_b;
	f32* rc0_w;
	tzpl::dsp::BlockStateSpaceIO<f32, 2, 1, 1> ss0[1];
	u8 ssv0;
	f32* bk6;
	f32* bk27;
	f32* bk23;
	f32* bk12;
	f32* bk14;
	f32* bk34;
	f32* bk28;
	f32* bk42;
	f32* bk29;
	f32* bk21;
	f32* bk52;
	f32* bk54;
	f32* bk56;
	f32* bk53;
	f32* bk55;
	f32* bk57;
	f32* bt60;

	// delays
	f32 d0;
	f32 d1;

	u64 d0_mask;
	u64 d1_mask;
	// parameter groups: cached source versions
	u32 pgv2[1];
	u32 pgv1[1];
	u32 pgv3[1];
	u8 pg_first;

} u_highShelf_v0;

u_highShelf_v0* u_highShelf_v0_alloc(int32_t maxBlock) {
	u_highShelf_v0* p = (u_highShelf_v0*)calloc(1, sizeof(u_highShelf_v0));
	p->funs = u_highShelf_v0_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bk6 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk27 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk23 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk12 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk14 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk34 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk28 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk42 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk29 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk21 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk52 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk54 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk56 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk53 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk55 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bk57 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->bt60 = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_x = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_a = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_b = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_w = (f32*)calloc((size_t)maxBlock * 1 + 1, sizeof(f32));
	return p;
}

tzpl_SErr u_highShelf_v0_free(u_highShelf_v0* p) {
	tzpl_SErr u_highShelf_v0_uninit(u_highShelf_v0* p);
	u_highShelf_v0_uninit(p);
	free(p->bk6);
	free(p->bk27);
	free(p->bk23);
	free(p->bk12);
	free(p->bk14);
	free(p->bk34);
	free(p->bk28);
	free(p->bk42);
	free(p->bk29);
	free(p->bk21);
	free(p->bk52);
	free(p->bk54);
	free(p->bk56);
	free(p->bk53);
	free(p->bk55);
	free(p->bk57);
	free(p->bt60);
	free(p->rc0_x);
	free(p->rc0_a);
	free(p->rc0_b);
	free(p->rc0_w);
	free(p);
	return tzpl_errNone;
}

static inline void u_highShelf_v0_gather(u_highShelf_v0* p, i32 from, i32 count) {
}

static inline void u_highShelf_v0_scatter(u_highShelf_v0* p, i32 from, i32 count) {
}

tzpl_SErr u_highShelf_v0_init(u_highShelf_v0* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z0[1] = {}; f32* in0 = z0; (void)in0;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;
	static f32 z2[1] = {}; f32* in2 = z2; (void)in2;
	static f32 z3[1] = {}; f32* in3 = z3; (void)in3;

	// LOOP  1 [] Init 1
	p->v11 = (6.2831855f * (f32)(p->sd)); // 5 Rate

	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	memset(p->pgv3, 0xff, sizeof(p->pgv3));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_highShelf_v0_uninit(u_highShelf_v0* p) {
	return tzpl_errNone;
}

tzpl_SErr u_highShelf_v0_reset(u_highShelf_v0* p) {
	u_highShelf_v0_uninit(p);
	u_highShelf_v0_init(p);
	return tzpl_errNone;
}

void u_highShelf_v0_process(u_highShelf_v0* p, i32 off, i32 n) {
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
	u8 pg2 = std::max<u8>({p->pg_first, pgd2, pgd1});
	u8 pg3 = std::max<u8>({p->pg_first, pgd3});
	u8 pg4 = std::max<u8>({p->pg_first, pgd1, pgd3});
	u8 pg5 = std::max<u8>({p->pg_first, pgd2, pgd1, pgd3});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	i32 pgS2 = pg2 == 2;
	i32 pgS3 = pg3 == 2;
	i32 pgS4 = pg4 == 2;
	i32 pgS5 = pg5 == 2;
	if (pg0 == 2) {
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_bv6 = p->bk6;
	f32* __restrict r_bv27 = p->bk27;
	f32* __restrict r_bv23 = p->bk23;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in2 = r_in2 + (bi) * 1;
		f32& bv6 = r_bv6[(bi) * pgS0];
		f32& bv27 = r_bv27[(bi) * pgS0];
		f32& bv23 = r_bv23[(bi) * pgS0];

		// LOOP  0 [] Block 1
		bv6 = tzpl_exp10((in2[0] * 0.025f)); // 2 Rate
		bv27 = (-1.0f + bv6); // 3 Rate
		bv23 = (bv6 + 1.0f); // 4 Rate

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_bv6 = p->bk6;
	f32* __restrict r_bv27 = p->bk27;
	f32* __restrict r_bv23 = p->bk23;
		f32* in2 = r_in2 + (bi) * 1;
		f32& bv6 = r_bv6[(bi) * pgS0];
		f32& bv27 = r_bv27[(bi) * pgS0];
		f32& bv23 = r_bv23[(bi) * pgS0];

		// LOOP  0 [] Block 1
		bv6 = tzpl_exp10((in2[0] * 0.025f)); // 2 Rate
		bv27 = (-1.0f + bv6); // 3 Rate
		bv23 = (bv6 + 1.0f); // 4 Rate

	}
	if (pg1 == 2) {
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv12 = p->bk12;
	f32* __restrict r_bv14 = p->bk14;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv12 = r_bv12[(bi) * pgS1];
		f32& bv14 = r_bv14[(bi) * pgS1];

		// LOOP  2 [1] Block 1
		bv12 = (p->v11 * in1[0]); // 7 Rate
		bv14 = std::cos(bv12); // 8 Rate

		}
	} else if (pg1 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_bv12 = p->bk12;
	f32* __restrict r_bv14 = p->bk14;
		f32* in1 = r_in1 + (bi) * 1;
		f32& bv12 = r_bv12[(bi) * pgS1];
		f32& bv14 = r_bv14[(bi) * pgS1];

		// LOOP  2 [1] Block 1
		bv12 = (p->v11 * in1[0]); // 7 Rate
		bv14 = std::cos(bv12); // 8 Rate

	}
	if (pg2 == 2) {
	f32* __restrict r_bv27 = p->bk27;
	f32* __restrict r_bv23 = p->bk23;
	f32* __restrict r_bv14 = p->bk14;
	f32* __restrict r_bv34 = p->bk34;
	f32* __restrict r_bv28 = p->bk28;
	f32* __restrict r_bv42 = p->bk42;
	f32* __restrict r_bv29 = p->bk29;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32& bv27 = r_bv27[(bi) * pgS0];
		f32& bv23 = r_bv23[(bi) * pgS0];
		f32& bv14 = r_bv14[(bi) * pgS1];
		f32& bv34 = r_bv34[(bi) * pgS2];
		f32& bv28 = r_bv28[(bi) * pgS2];
		f32& bv42 = r_bv42[(bi) * pgS2];
		f32& bv29 = r_bv29[(bi) * pgS2];

		// LOOP  3 [0 2] Block 1
		bv34 = (bv23 * bv14); // 9 Rate
		bv28 = (bv27 * bv14); // 10 Rate
		bv42 = (bv23 - bv28); // 11 Rate
		bv29 = (bv23 + bv28); // 18 Rate

		}
	} else if (pg2 == 1) {
		i32 bi = off;
	f32* __restrict r_bv27 = p->bk27;
	f32* __restrict r_bv23 = p->bk23;
	f32* __restrict r_bv14 = p->bk14;
	f32* __restrict r_bv34 = p->bk34;
	f32* __restrict r_bv28 = p->bk28;
	f32* __restrict r_bv42 = p->bk42;
	f32* __restrict r_bv29 = p->bk29;
		f32& bv27 = r_bv27[(bi) * pgS0];
		f32& bv23 = r_bv23[(bi) * pgS0];
		f32& bv14 = r_bv14[(bi) * pgS1];
		f32& bv34 = r_bv34[(bi) * pgS2];
		f32& bv28 = r_bv28[(bi) * pgS2];
		f32& bv42 = r_bv42[(bi) * pgS2];
		f32& bv29 = r_bv29[(bi) * pgS2];

		// LOOP  3 [0 2] Block 1
		bv34 = (bv23 * bv14); // 9 Rate
		bv28 = (bv27 * bv14); // 10 Rate
		bv42 = (bv23 - bv28); // 11 Rate
		bv29 = (bv23 + bv28); // 18 Rate

	}
	if (pg5 == 2) {
	f32* __restrict r_in3 = (f32*)p->ins[3].chans[0];
	f32* __restrict r_bv6 = p->bk6;
	f32* __restrict r_bv27 = p->bk27;
	f32* __restrict r_bv12 = p->bk12;
	f32* __restrict r_bv34 = p->bk34;
	f32* __restrict r_bv42 = p->bk42;
	f32* __restrict r_bv29 = p->bk29;
	f32* __restrict r_bv21 = p->bk21;
	f32* __restrict r_bv52 = p->bk52;
	f32* __restrict r_bv54 = p->bk54;
	f32* __restrict r_bv56 = p->bk56;
	f32* __restrict r_bv53 = p->bk53;
	f32* __restrict r_bv55 = p->bk55;
	f32* __restrict r_bv57 = p->bk57;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in3 = r_in3 + (bi) * 1;
		f32& bv6 = r_bv6[(bi) * pgS0];
		f32& bv27 = r_bv27[(bi) * pgS0];
		f32& bv12 = r_bv12[(bi) * pgS1];
		f32& bv34 = r_bv34[(bi) * pgS2];
		f32& bv42 = r_bv42[(bi) * pgS2];
		f32& bv29 = r_bv29[(bi) * pgS2];
		f32& bv21 = r_bv21[(bi) * pgS5];
		f32& bv52 = r_bv52[(bi) * pgS5];
		f32& bv54 = r_bv54[(bi) * pgS5];
		f32& bv56 = r_bv56[(bi) * pgS5];
		f32& bv53 = r_bv53[(bi) * pgS5];
		f32& bv55 = r_bv55[(bi) * pgS5];
		f32& bv57 = r_bv57[(bi) * pgS5];

		// LOOP  5 [0 2 3 4] Block 1
		bv21 = ((2.0f * std::sqrt(bv6)) * ((std::sin(bv12) * in3[0]) * 0.5f)); // 13 Rate
		bv52 = (1.0f / (bv42 + bv21)); // 14 Rate
		bv54 = (((-2.0f * bv6) * (bv27 + bv34)) * bv52); // 15 Rate
		bv56 = ((2.0f * (bv27 - bv34)) * bv52); // 17 Rate
		bv53 = ((bv6 * (bv29 + bv21)) * bv52); // 19 Rate
		bv55 = ((bv6 * (bv29 - bv21)) * bv52); // 22 Rate
		bv57 = ((bv42 - bv21) * bv52); // 23 Rate

		}
	} else if (pg5 == 1) {
		i32 bi = off;
	f32* __restrict r_in3 = (f32*)p->ins[3].chans[0];
	f32* __restrict r_bv6 = p->bk6;
	f32* __restrict r_bv27 = p->bk27;
	f32* __restrict r_bv12 = p->bk12;
	f32* __restrict r_bv34 = p->bk34;
	f32* __restrict r_bv42 = p->bk42;
	f32* __restrict r_bv29 = p->bk29;
	f32* __restrict r_bv21 = p->bk21;
	f32* __restrict r_bv52 = p->bk52;
	f32* __restrict r_bv54 = p->bk54;
	f32* __restrict r_bv56 = p->bk56;
	f32* __restrict r_bv53 = p->bk53;
	f32* __restrict r_bv55 = p->bk55;
	f32* __restrict r_bv57 = p->bk57;
		f32* in3 = r_in3 + (bi) * 1;
		f32& bv6 = r_bv6[(bi) * pgS0];
		f32& bv27 = r_bv27[(bi) * pgS0];
		f32& bv12 = r_bv12[(bi) * pgS1];
		f32& bv34 = r_bv34[(bi) * pgS2];
		f32& bv42 = r_bv42[(bi) * pgS2];
		f32& bv29 = r_bv29[(bi) * pgS2];
		f32& bv21 = r_bv21[(bi) * pgS5];
		f32& bv52 = r_bv52[(bi) * pgS5];
		f32& bv54 = r_bv54[(bi) * pgS5];
		f32& bv56 = r_bv56[(bi) * pgS5];
		f32& bv53 = r_bv53[(bi) * pgS5];
		f32& bv55 = r_bv55[(bi) * pgS5];
		f32& bv57 = r_bv57[(bi) * pgS5];

		// LOOP  5 [0 2 3 4] Block 1
		bv21 = ((2.0f * std::sqrt(bv6)) * ((std::sin(bv12) * in3[0]) * 0.5f)); // 13 Rate
		bv52 = (1.0f / (bv42 + bv21)); // 14 Rate
		bv54 = (((-2.0f * bv6) * (bv27 + bv34)) * bv52); // 15 Rate
		bv56 = ((2.0f * (bv27 - bv34)) * bv52); // 17 Rate
		bv53 = ((bv6 * (bv29 + bv21)) * bv52); // 19 Rate
		bv55 = ((bv6 * (bv29 - bv21)) * bv52); // 22 Rate
		bv57 = ((bv42 - bv21) * bv52); // 23 Rate

	}
	{ // recurrence 0: block state space (2 states, 1 in, 1 out, 1 chans)
	if (pgS5) {
	{
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_bv54 = p->bk54;
	f32* __restrict r_bv56 = p->bk56;
	f32* __restrict r_bv53 = p->bk53;
	f32* __restrict r_bv55 = p->bk55;
	f32* __restrict r_bv57 = p->bk57;
	f32* __restrict r_v60 = p->bt60;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32& bv54 = r_bv54[(bi) * pgS5];
		f32& bv56 = r_bv56[(bi) * pgS5];
		f32& bv53 = r_bv53[(bi) * pgS5];
		f32& bv55 = r_bv55[(bi) * pgS5];
		f32& bv57 = r_bv57[(bi) * pgS5];
		f32& v60 = r_v60[bi];

		// LOOP  6 [5] Audio 1
		v60 = ((bv53 * in0[0]) + p->d0); // 20 FanOut
		p->d0 = (((bv54 * in0[0]) - (bv56 * v60)) + p->d1); // 21
		p->d1 = ((bv55 * in0[0]) - (bv57 * v60)); // 24

	}
	}
	} else {
	{
	f32* __restrict r_bv54 = p->bk54;
	f32* __restrict r_bv56 = p->bk56;
	f32* __restrict r_bv53 = p->bk53;
	f32* __restrict r_bv55 = p->bk55;
	f32* __restrict r_bv57 = p->bk57;
		i32 bi = off;
		f32& bv54 = r_bv54[(bi) * pgS5];
		f32& bv56 = r_bv56[(bi) * pgS5];
		f32& bv53 = r_bv53[(bi) * pgS5];
		f32& bv55 = r_bv55[(bi) * pgS5];
		f32& bv57 = r_bv57[(bi) * pgS5];
		bool rebuild = !p->ssv0 || pg5 == 1;
		auto step = [&](auto* s, auto const* x, auto* y) {
			using W = std::remove_pointer_t<decltype(s)>;
			(void)x;
			W n0 = W(((((bv54) * x[0]) - ((bv56) * (((bv53) * x[0]) + s[0]))) + s[1]));
			W n1 = W((((bv55) * x[0]) - ((bv57) * (((bv53) * x[0]) + s[0]))));
			y[0] = W((((bv53) * x[0]) + s[0]));
			s[0] = n0;
			s[1] = n1;
		};
		if (rebuild) p->ss0[0] = tzpl::dsp::BlockStateSpaceIO<f32, 2, 1, 1>::build(step);
		f32 s[2] = {p->d0, p->d1};
		f32 const* xin[1] = {(f32*)p->ins[0].chans[0] + off * 1};
		int xinc[1] = {1};
		f32* yout[1] = {p->bt60 + off * 1};
		int yinc[1] = {1};
		tzpl::dsp::runStateSpaceIO(p->ss0[0], step, s, xin, xinc, yout, yinc, n);
		p->d0 = s[0];
		p->d1 = s[1];
		p->ssv0 = 1;
	}
	}
	}
	{
	f32* __restrict r_out0 = (f32*)p->outs[0].chans[0];
	f32* __restrict r_v60 = p->bt60;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* out0 = r_out0 + (bi) * 1;
		f32& v60 = r_v60[bi];

		// LOOP  7 [6] Audio 1
		out0[0] = v60; // 25 Sink outlet

	}
	}
	u_highShelf_v0_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_highShelf_v0_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_highShelf_v0_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_highShelf_v0_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_highShelf_v0_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_highShelf_v0_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_highShelf_v0_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_highShelf_v0_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_highShelf_v0";
	def.funs = u_highShelf_v0_funs;
	def.num_ins = 4;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"in", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"freq", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {10.0, 20000.0, 1000.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"db", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {-48.0, 48.0, 0.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"rq", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 2.0, 0.7071, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_highShelf_0

// ---- variant 1: u_highShelf(2)
namespace tzplv_u_highShelf_1 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_highShelf_v1_funs;

typedef struct u_highShelf_v1 {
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
	f32* bin3;

	// instance variables
	f32 v11;

	// block buffers (maxBlock rows)
	f32* rc0_x;
	f32* rc0_a;
	f32* rc0_b;
	f32* rc0_w;
	tzpl::dsp::BlockStateSpaceIO<f32, 2, 1, 1> ss0[2];
	u8 ssv0;
	f32* bk6;
	f32* bk27;
	f32* bk23;
	f32* bk12;
	f32* bk14;
	f32* bk34;
	f32* bk28;
	f32* bk42;
	f32* bk29;
	f32* bk21;
	f32* bk52;
	f32* bk54;
	f32* bk56;
	f32* bk53;
	f32* bk55;
	f32* bk57;
	f32* bt60;

	// delays
	f32 d0[2];
	f32 d1[2];

	u64 d0_mask;
	u64 d1_mask;
	// parameter groups: cached source versions
	u32 pgv2[2];
	u32 pgv1[2];
	u32 pgv3[2];
	u8 pg_first;

} u_highShelf_v1;

u_highShelf_v1* u_highShelf_v1_alloc(int32_t maxBlock) {
	u_highShelf_v1* p = (u_highShelf_v1*)calloc(1, sizeof(u_highShelf_v1));
	p->funs = u_highShelf_v1_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bin1 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bin2 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bin3 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk6 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk27 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk23 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk12 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk14 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk34 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk28 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk42 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk29 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk21 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk52 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk54 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk56 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk53 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk55 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bk57 = (f32*)calloc((size_t)maxBlock * 4, sizeof(f32));
	p->bt60 = (f32*)calloc((size_t)maxBlock * 2, sizeof(f32));
	p->rc0_x = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_a = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_b = (f32*)calloc((size_t)maxBlock * 1, sizeof(f32));
	p->rc0_w = (f32*)calloc((size_t)maxBlock * 1 + 1, sizeof(f32));
	return p;
}

tzpl_SErr u_highShelf_v1_free(u_highShelf_v1* p) {
	tzpl_SErr u_highShelf_v1_uninit(u_highShelf_v1* p);
	u_highShelf_v1_uninit(p);
	free(p->bin1);
	free(p->bin2);
	free(p->bin3);
	free(p->bk6);
	free(p->bk27);
	free(p->bk23);
	free(p->bk12);
	free(p->bk14);
	free(p->bk34);
	free(p->bk28);
	free(p->bk42);
	free(p->bk29);
	free(p->bk21);
	free(p->bk52);
	free(p->bk54);
	free(p->bk56);
	free(p->bk53);
	free(p->bk55);
	free(p->bk57);
	free(p->bt60);
	free(p->rc0_x);
	free(p->rc0_a);
	free(p->rc0_b);
	free(p->rc0_w);
	free(p);
	return tzpl_errNone;
}

static inline void u_highShelf_v1_gather(u_highShelf_v1* p, i32 from, i32 count) {
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[1].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin1[i * 4 + c] = src[i];
	}
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[2].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin2[i * 4 + c] = src[i];
	}
	for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[3].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin3[i * 4 + c] = src[i];
	}
}

static inline void u_highShelf_v1_scatter(u_highShelf_v1* p, i32 from, i32 count) {
}

tzpl_SErr u_highShelf_v1_init(u_highShelf_v1* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in1 = p->bin1; (void)in1;
	f32* in2 = p->bin2; (void)in2;
	f32* in3 = p->bin3; (void)in3;

	// LOOP  1 [] Init 1
	p->v11 = (6.2831855f * (f32)(p->sd)); // 5 Rate

	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	memset(p->pgv3, 0xff, sizeof(p->pgv3));
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_highShelf_v1_uninit(u_highShelf_v1* p) {
	return tzpl_errNone;
}

tzpl_SErr u_highShelf_v1_reset(u_highShelf_v1* p) {
	u_highShelf_v1_uninit(p);
	u_highShelf_v1_init(p);
	return tzpl_errNone;
}

void u_highShelf_v1_process(u_highShelf_v1* p, i32 off, i32 n) {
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
	u8 pg2 = std::max<u8>({p->pg_first, pgd2, pgd1});
	u8 pg3 = std::max<u8>({p->pg_first, pgd3});
	u8 pg4 = std::max<u8>({p->pg_first, pgd1, pgd3});
	u8 pg5 = std::max<u8>({p->pg_first, pgd2, pgd1, pgd3});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	i32 pgS2 = pg2 == 2;
	i32 pgS3 = pg3 == 2;
	i32 pgS4 = pg4 == 2;
	i32 pgS5 = pg5 == 2;
	if (p->pg_first || pgd1) for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[1].chans[c];
		for (i32 i = off; i < off + n; ++i) p->bin1[i * 4 + c] = src[i];
	}
	if (p->pg_first || pgd2) for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[2].chans[c];
		for (i32 i = off; i < off + n; ++i) p->bin2[i * 4 + c] = src[i];
	}
	if (p->pg_first || pgd3) for (int c = 0; c < 2; ++c) {
		const f32* src = (const f32*)p->ins[3].chans[c];
		for (i32 i = off; i < off + n; ++i) p->bin3[i * 4 + c] = src[i];
	}
	if (pg0 == 2) {
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_bv6 = p->bk6;
	f32* __restrict r_bv27 = p->bk27;
	f32* __restrict r_bv23 = p->bk23;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in2 = r_in2 + (bi) * 4;
		f32* bv6 = r_bv6 + (bi) * pgS0 * 4;
		f32* bv27 = r_bv27 + (bi) * pgS0 * 4;
		f32* bv23 = r_bv23 + (bi) * pgS0 * 4;

		// LOOP  0 [] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv6[i] = tzpl_exp10((in2[i] * 0.025f)); // 2 Rate
			bv27[i] = (-1.0f + bv6[i]); // 3 Rate
			bv23[i] = (bv6[i] + 1.0f); // 4 Rate
		}

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_bv6 = p->bk6;
	f32* __restrict r_bv27 = p->bk27;
	f32* __restrict r_bv23 = p->bk23;
		f32* in2 = r_in2 + (bi) * 4;
		f32* bv6 = r_bv6 + (bi) * pgS0 * 4;
		f32* bv27 = r_bv27 + (bi) * pgS0 * 4;
		f32* bv23 = r_bv23 + (bi) * pgS0 * 4;

		// LOOP  0 [] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv6[i] = tzpl_exp10((in2[i] * 0.025f)); // 2 Rate
			bv27[i] = (-1.0f + bv6[i]); // 3 Rate
			bv23[i] = (bv6[i] + 1.0f); // 4 Rate
		}

	}
	if (pg1 == 2) {
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv12 = p->bk12;
	f32* __restrict r_bv14 = p->bk14;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * 4;
		f32* bv12 = r_bv12 + (bi) * pgS1 * 4;
		f32* bv14 = r_bv14 + (bi) * pgS1 * 4;

		// LOOP  2 [1] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv12[i] = (p->v11 * in1[i]); // 7 Rate
			bv14[i] = std::cos(bv12[i]); // 8 Rate
		}

		}
	} else if (pg1 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv12 = p->bk12;
	f32* __restrict r_bv14 = p->bk14;
		f32* in1 = r_in1 + (bi) * 4;
		f32* bv12 = r_bv12 + (bi) * pgS1 * 4;
		f32* bv14 = r_bv14 + (bi) * pgS1 * 4;

		// LOOP  2 [1] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv12[i] = (p->v11 * in1[i]); // 7 Rate
			bv14[i] = std::cos(bv12[i]); // 8 Rate
		}

	}
	if (pg2 == 2) {
	f32* __restrict r_bv27 = p->bk27;
	f32* __restrict r_bv23 = p->bk23;
	f32* __restrict r_bv14 = p->bk14;
	f32* __restrict r_bv34 = p->bk34;
	f32* __restrict r_bv28 = p->bk28;
	f32* __restrict r_bv42 = p->bk42;
	f32* __restrict r_bv29 = p->bk29;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* bv27 = r_bv27 + (bi) * pgS0 * 4;
		f32* bv23 = r_bv23 + (bi) * pgS0 * 4;
		f32* bv14 = r_bv14 + (bi) * pgS1 * 4;
		f32* bv34 = r_bv34 + (bi) * pgS2 * 4;
		f32* bv28 = r_bv28 + (bi) * pgS2 * 4;
		f32* bv42 = r_bv42 + (bi) * pgS2 * 4;
		f32* bv29 = r_bv29 + (bi) * pgS2 * 4;

		// LOOP  3 [0 2] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv34[i] = (bv23[i] * bv14[i]); // 9 Rate
			bv28[i] = (bv27[i] * bv14[i]); // 10 Rate
			bv42[i] = (bv23[i] - bv28[i]); // 11 Rate
			bv29[i] = (bv23[i] + bv28[i]); // 18 Rate
		}

		}
	} else if (pg2 == 1) {
		i32 bi = off;
	f32* __restrict r_bv27 = p->bk27;
	f32* __restrict r_bv23 = p->bk23;
	f32* __restrict r_bv14 = p->bk14;
	f32* __restrict r_bv34 = p->bk34;
	f32* __restrict r_bv28 = p->bk28;
	f32* __restrict r_bv42 = p->bk42;
	f32* __restrict r_bv29 = p->bk29;
		f32* bv27 = r_bv27 + (bi) * pgS0 * 4;
		f32* bv23 = r_bv23 + (bi) * pgS0 * 4;
		f32* bv14 = r_bv14 + (bi) * pgS1 * 4;
		f32* bv34 = r_bv34 + (bi) * pgS2 * 4;
		f32* bv28 = r_bv28 + (bi) * pgS2 * 4;
		f32* bv42 = r_bv42 + (bi) * pgS2 * 4;
		f32* bv29 = r_bv29 + (bi) * pgS2 * 4;

		// LOOP  3 [0 2] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv34[i] = (bv23[i] * bv14[i]); // 9 Rate
			bv28[i] = (bv27[i] * bv14[i]); // 10 Rate
			bv42[i] = (bv23[i] - bv28[i]); // 11 Rate
			bv29[i] = (bv23[i] + bv28[i]); // 18 Rate
		}

	}
	if (pg5 == 2) {
	f32* __restrict r_in3 = p->bin3;
	f32* __restrict r_bv6 = p->bk6;
	f32* __restrict r_bv27 = p->bk27;
	f32* __restrict r_bv12 = p->bk12;
	f32* __restrict r_bv34 = p->bk34;
	f32* __restrict r_bv42 = p->bk42;
	f32* __restrict r_bv29 = p->bk29;
	f32* __restrict r_bv21 = p->bk21;
	f32* __restrict r_bv52 = p->bk52;
	f32* __restrict r_bv54 = p->bk54;
	f32* __restrict r_bv56 = p->bk56;
	f32* __restrict r_bv53 = p->bk53;
	f32* __restrict r_bv55 = p->bk55;
	f32* __restrict r_bv57 = p->bk57;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in3 = r_in3 + (bi) * 4;
		f32* bv6 = r_bv6 + (bi) * pgS0 * 4;
		f32* bv27 = r_bv27 + (bi) * pgS0 * 4;
		f32* bv12 = r_bv12 + (bi) * pgS1 * 4;
		f32* bv34 = r_bv34 + (bi) * pgS2 * 4;
		f32* bv42 = r_bv42 + (bi) * pgS2 * 4;
		f32* bv29 = r_bv29 + (bi) * pgS2 * 4;
		f32* bv21 = r_bv21 + (bi) * pgS5 * 4;
		f32* bv52 = r_bv52 + (bi) * pgS5 * 4;
		f32* bv54 = r_bv54 + (bi) * pgS5 * 4;
		f32* bv56 = r_bv56 + (bi) * pgS5 * 4;
		f32* bv53 = r_bv53 + (bi) * pgS5 * 4;
		f32* bv55 = r_bv55 + (bi) * pgS5 * 4;
		f32* bv57 = r_bv57 + (bi) * pgS5 * 4;

		// LOOP  5 [0 2 3 4] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv21[i] = ((2.0f * std::sqrt(bv6[i])) * ((std::sin(bv12[i]) * in3[i]) * 0.5f)); // 13 Rate
			bv52[i] = (1.0f / (bv42[i] + bv21[i])); // 14 Rate
			bv54[i] = (((-2.0f * bv6[i]) * (bv27[i] + bv34[i])) * bv52[i]); // 15 Rate
			bv56[i] = ((2.0f * (bv27[i] - bv34[i])) * bv52[i]); // 17 Rate
			bv53[i] = ((bv6[i] * (bv29[i] + bv21[i])) * bv52[i]); // 19 Rate
			bv55[i] = ((bv6[i] * (bv29[i] - bv21[i])) * bv52[i]); // 22 Rate
			bv57[i] = ((bv42[i] - bv21[i]) * bv52[i]); // 23 Rate
		}

		}
	} else if (pg5 == 1) {
		i32 bi = off;
	f32* __restrict r_in3 = p->bin3;
	f32* __restrict r_bv6 = p->bk6;
	f32* __restrict r_bv27 = p->bk27;
	f32* __restrict r_bv12 = p->bk12;
	f32* __restrict r_bv34 = p->bk34;
	f32* __restrict r_bv42 = p->bk42;
	f32* __restrict r_bv29 = p->bk29;
	f32* __restrict r_bv21 = p->bk21;
	f32* __restrict r_bv52 = p->bk52;
	f32* __restrict r_bv54 = p->bk54;
	f32* __restrict r_bv56 = p->bk56;
	f32* __restrict r_bv53 = p->bk53;
	f32* __restrict r_bv55 = p->bk55;
	f32* __restrict r_bv57 = p->bk57;
		f32* in3 = r_in3 + (bi) * 4;
		f32* bv6 = r_bv6 + (bi) * pgS0 * 4;
		f32* bv27 = r_bv27 + (bi) * pgS0 * 4;
		f32* bv12 = r_bv12 + (bi) * pgS1 * 4;
		f32* bv34 = r_bv34 + (bi) * pgS2 * 4;
		f32* bv42 = r_bv42 + (bi) * pgS2 * 4;
		f32* bv29 = r_bv29 + (bi) * pgS2 * 4;
		f32* bv21 = r_bv21 + (bi) * pgS5 * 4;
		f32* bv52 = r_bv52 + (bi) * pgS5 * 4;
		f32* bv54 = r_bv54 + (bi) * pgS5 * 4;
		f32* bv56 = r_bv56 + (bi) * pgS5 * 4;
		f32* bv53 = r_bv53 + (bi) * pgS5 * 4;
		f32* bv55 = r_bv55 + (bi) * pgS5 * 4;
		f32* bv57 = r_bv57 + (bi) * pgS5 * 4;

		// LOOP  5 [0 2 3 4] Block 2
		for (usize i = 0; i < 2; ++i) {
			bv21[i] = ((2.0f * std::sqrt(bv6[i])) * ((std::sin(bv12[i]) * in3[i]) * 0.5f)); // 13 Rate
			bv52[i] = (1.0f / (bv42[i] + bv21[i])); // 14 Rate
			bv54[i] = (((-2.0f * bv6[i]) * (bv27[i] + bv34[i])) * bv52[i]); // 15 Rate
			bv56[i] = ((2.0f * (bv27[i] - bv34[i])) * bv52[i]); // 17 Rate
			bv53[i] = ((bv6[i] * (bv29[i] + bv21[i])) * bv52[i]); // 19 Rate
			bv55[i] = ((bv6[i] * (bv29[i] - bv21[i])) * bv52[i]); // 22 Rate
			bv57[i] = ((bv42[i] - bv21[i]) * bv52[i]); // 23 Rate
		}

	}
	{ // recurrence 0: block state space (2 states, 1 in, 1 out, 2 chans)
	if (pgS5) {
	{
	f32* const* __restrict r_in0 = (f32* const*)p->ins[0].chans;
	f32* __restrict r_bv54 = p->bk54;
	f32* __restrict r_bv56 = p->bk56;
	f32* __restrict r_bv53 = p->bk53;
	f32* __restrict r_bv55 = p->bk55;
	f32* __restrict r_bv57 = p->bk57;
	f32* __restrict r_v60 = p->bt60;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* bv54 = r_bv54 + (bi) * pgS5 * 4;
		f32* bv56 = r_bv56 + (bi) * pgS5 * 4;
		f32* bv53 = r_bv53 + (bi) * pgS5 * 4;
		f32* bv55 = r_bv55 + (bi) * pgS5 * 4;
		f32* bv57 = r_bv57 + (bi) * pgS5 * 4;
		f32* v60 = r_v60 + (bi);

		// LOOP  6 [5] Audio 2
		for (usize i = 0; i < 2; ++i) {
			v60[(i) * mb] = ((bv53[i] * r_in0[i][bi]) + p->d0[i]); // 20 FanOut
			p->d0[i] = (((bv54[i] * r_in0[i][bi]) - (bv56[i] * v60[(i) * mb])) + p->d1[i]); // 21
			p->d1[i] = ((bv55[i] * r_in0[i][bi]) - (bv57[i] * v60[(i) * mb])); // 24
		}

	}
	}
	} else {
	{
	f32* __restrict r_bv54 = p->bk54;
	f32* __restrict r_bv56 = p->bk56;
	f32* __restrict r_bv53 = p->bk53;
	f32* __restrict r_bv55 = p->bk55;
	f32* __restrict r_bv57 = p->bk57;
		i32 bi = off;
		f32* bv54 = r_bv54 + (bi) * pgS5 * 4;
		f32* bv56 = r_bv56 + (bi) * pgS5 * 4;
		f32* bv53 = r_bv53 + (bi) * pgS5 * 4;
		f32* bv55 = r_bv55 + (bi) * pgS5 * 4;
		f32* bv57 = r_bv57 + (bi) * pgS5 * 4;
		bool rebuild = !p->ssv0 || pg5 == 1;
		for (int c = 0; c < 2; ++c) {
			auto step = [&](auto* s, auto const* x, auto* y) {
			using W = std::remove_pointer_t<decltype(s)>;
			(void)x;
			W n0 = W(((((bv54[c]) * x[0]) - ((bv56[c]) * (((bv53[c]) * x[0]) + s[0]))) + s[1]));
			W n1 = W((((bv55[c]) * x[0]) - ((bv57[c]) * (((bv53[c]) * x[0]) + s[0]))));
			y[0] = W((((bv53[c]) * x[0]) + s[0]));
			s[0] = n0;
			s[1] = n1;
			};
			if (rebuild) p->ss0[c] = tzpl::dsp::BlockStateSpaceIO<f32, 2, 1, 1>::build(step);
			f32 s[2] = {p->d0[c], p->d1[c]};
			f32 const* xin[1] = {(f32*)p->ins[0].chans[c] + off};
			int xinc[1] = {1};
			f32* yout[1] = {p->bt60 + c * mb + off};
			int yinc[1] = {1};
			tzpl::dsp::runStateSpaceIO(p->ss0[c], step, s, xin, xinc, yout, yinc, n);
			p->d0[c] = s[0];
			p->d1[c] = s[1];
		}
		p->ssv0 = 1;
	}
	}
	}
	{
	f32* const* __restrict r_out0 = (f32* const*)p->outs[0].chans;
	f32* __restrict r_v60 = p->bt60;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* v60 = r_v60 + (bi);

		// LOOP  7 [6] Audio 2
		for (usize i = 0; i < 2; ++i) {
			r_out0[i][bi] = v60[(i) * mb]; // 25 Sink outlet
		}

	}
	}
	u_highShelf_v1_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_highShelf_v1_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_highShelf_v1_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_highShelf_v1_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_highShelf_v1_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_highShelf_v1_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_highShelf_v1_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_highShelf_v1_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_highShelf_v1";
	def.funs = u_highShelf_v1_funs;
	def.num_ins = 4;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"in", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"freq", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {10.0, 20000.0, 1000.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"db", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {-48.0, 48.0, 0.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"rq", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 2.0, 0.7071, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 2}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}




} // namespace tzplv_u_highShelf_1

// ---- the general body: any other arguments
namespace tzplv_u_highShelf_g {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_highShelf_g_funs;

typedef struct u_highShelf_g {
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
	f32* bin3;
	f32* bout0;

	// instance variables
	f32 v11;

	// block buffers (maxBlock rows)
	f32* bk6;
	f32* bk27;
	f32* bk23;
	f32* bk12;
	f32* bk14;
	f32* bk34;
	f32* bk28;
	f32* bk42;
	f32* bk29;
	f32* bk21;
	f32* bk52;
	f32* bk54;
	f32* bk56;
	f32* bk53;
	f32* bk55;
	f32* bk57;

	// delays
	f32* d0;
	f32* d1;

	u64 d0_mask;
	u64 d1_mask;
	// parameter groups: cached source versions
	u32* pgv2;
	u32* pgv1;
	u32* pgv3;
	u8 pg_first;

	// sizes that depend on the arguments, and each rounded up to 4
	i32 nd0, nd0p; // chans

} u_highShelf_g;

static void u_highShelf_g_release(u_highShelf_g* p) {
	free(p->bin0);
	free(p->bin1);
	free(p->bin2);
	free(p->bin3);
	free(p->bout0);
	free(p->bk6);
	free(p->bk27);
	free(p->bk23);
	free(p->bk12);
	free(p->bk14);
	free(p->bk34);
	free(p->bk28);
	free(p->bk42);
	free(p->bk29);
	free(p->bk21);
	free(p->bk52);
	free(p->bk54);
	free(p->bk56);
	free(p->bk53);
	free(p->bk55);
	free(p->bk57);
	free(p->d0);
	free(p->d1);
	free(p->pgv2);
	free(p->pgv1);
	free(p->pgv3);
	free(p);
}

u_highShelf_g* u_highShelf_g_allocArgs(int32_t maxBlock, const int64_t* a) {
	u_highShelf_g* p = (u_highShelf_g*)calloc(1, sizeof(u_highShelf_g));
	if (!p) return nullptr;
	p->funs = u_highShelf_g_funs;
	p->nd0 = (i32)(a[0]); p->nd0p = (p->nd0 + 3) & ~3; // chans
	if (maxBlock < 1) maxBlock = 1;
	bool ok = true;
	ok &= (p->bin0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin1 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin2 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bin3 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bout0 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk6 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk27 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk23 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk12 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk14 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk34 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk28 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk42 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk29 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk21 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk52 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk54 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk56 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk53 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk55 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->bk57 = (f32*)calloc((size_t)maxBlock * p->nd0p, sizeof(f32))) != nullptr;
	ok &= (p->d0 = (decltype(p->d0))voice_calloc((size_t)(p->nd0p), sizeof(*p->d0))) != nullptr;
	ok &= (p->d1 = (decltype(p->d1))voice_calloc((size_t)(p->nd0p), sizeof(*p->d1))) != nullptr;
	ok &= (p->pgv2 = (decltype(p->pgv2))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv2))) != nullptr;
	ok &= (p->pgv1 = (decltype(p->pgv1))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv1))) != nullptr;
	ok &= (p->pgv3 = (decltype(p->pgv3))voice_calloc((size_t)(p->nd0), sizeof(*p->pgv3))) != nullptr;
	if (!ok) { u_highShelf_g_release(p); return nullptr; }
	return p;
}

u_highShelf_g* u_highShelf_g_alloc(int32_t maxBlock) {
	const int64_t a[1] = {1};
	return u_highShelf_g_allocArgs(maxBlock, a);
}

tzpl_SErr u_highShelf_g_free(u_highShelf_g* p) {
	tzpl_SErr u_highShelf_g_uninit(u_highShelf_g* p);
	u_highShelf_g_uninit(p);
	u_highShelf_g_release(p);
	return tzpl_errNone;
}

static inline void u_highShelf_g_gather(u_highShelf_g* p, i32 from, i32 count) {
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, from, count, p->bin0);
	tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd0, p->nd0p, from, count, p->bin1);
	tzpl::dsp::portToBlock((f32* const*)p->ins[2].chans, p->nd0, p->nd0p, from, count, p->bin2);
	tzpl::dsp::portToBlock((f32* const*)p->ins[3].chans, p->nd0, p->nd0p, from, count, p->bin3);
}

static inline void u_highShelf_g_scatter(u_highShelf_g* p, i32 from, i32 count) {
	tzpl::dsp::blockToPort(p->bout0, p->nd0, p->nd0p, (f32* const*)p->outs[0].chans, from, count);
}

tzpl_SErr u_highShelf_g_init(u_highShelf_g* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	f32* in0 = p->bin0; (void)in0;
	f32* in1 = p->bin1; (void)in1;
	f32* in2 = p->bin2; (void)in2;
	f32* in3 = p->bin3; (void)in3;

	// LOOP  1 [] Init 1
	p->v11 = (6.2831855f * (f32)(p->sd)); // 5 Rate

	memset(p->pgv2, 0xff, sizeof(u32) * (size_t)p->nd0);
	memset(p->pgv1, 0xff, sizeof(u32) * (size_t)p->nd0);
	memset(p->pgv3, 0xff, sizeof(u32) * (size_t)p->nd0);
	p->pg_first = 1;
	return tzpl_errNone;
}

tzpl_SErr u_highShelf_g_uninit(u_highShelf_g* p) {
	return tzpl_errNone;
}

tzpl_SErr u_highShelf_g_reset(u_highShelf_g* p) {
	u_highShelf_g_uninit(p);
	u_highShelf_g_init(p);
	return tzpl_errNone;
}

void u_highShelf_g_process(u_highShelf_g* p, i32 off, i32 n) {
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
	u8 pgd3 = 0;
	for (int c = 0; c < p->nd0; ++c) {
		bool k = p->ins[3].isConst[c];
		u32 v = p->ins[3].version[c];
		u8 d = !k ? 2 : (v != p->pgv3[c] ? 1 : 0);
		if (d > pgd3) pgd3 = d;
		p->pgv3[c] = k ? v : 0xffffffffu;
	}
	u8 pg0 = std::max<u8>({p->pg_first, pgd2});
	u8 pg1 = std::max<u8>({p->pg_first, pgd1});
	u8 pg2 = std::max<u8>({p->pg_first, pgd2, pgd1});
	u8 pg3 = std::max<u8>({p->pg_first, pgd3});
	u8 pg4 = std::max<u8>({p->pg_first, pgd1, pgd3});
	u8 pg5 = std::max<u8>({p->pg_first, pgd2, pgd1, pgd3});
	i32 pgS0 = pg0 == 2;
	i32 pgS1 = pg1 == 2;
	i32 pgS2 = pg2 == 2;
	i32 pgS3 = pg3 == 2;
	i32 pgS4 = pg4 == 2;
	i32 pgS5 = pg5 == 2;
	tzpl::dsp::portToBlock((f32* const*)p->ins[0].chans, p->nd0, p->nd0p, off, n, p->bin0);
	if (p->pg_first || pgd1) tzpl::dsp::portToBlock((f32* const*)p->ins[1].chans, p->nd0, p->nd0p, off, n, p->bin1);
	if (p->pg_first || pgd2) tzpl::dsp::portToBlock((f32* const*)p->ins[2].chans, p->nd0, p->nd0p, off, n, p->bin2);
	if (p->pg_first || pgd3) tzpl::dsp::portToBlock((f32* const*)p->ins[3].chans, p->nd0, p->nd0p, off, n, p->bin3);
	if (pg0 == 2) {
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_bv6 = p->bk6;
	f32* __restrict r_bv27 = p->bk27;
	f32* __restrict r_bv23 = p->bk23;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in2 = r_in2 + (bi) * p->nd0p;
		f32* bv6 = r_bv6 + (bi) * pgS0 * p->nd0p;
		f32* bv27 = r_bv27 + (bi) * pgS0 * p->nd0p;
		f32* bv23 = r_bv23 + (bi) * pgS0 * p->nd0p;

		// LOOP  0 [] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv6[i]) = exp10((*(f32x4*)(&in2[i]) * (f32x4)(0.025f))); // 2 Rate
			*(f32x4*)(&bv27[i]) = ((f32x4)(-1.0f) + *(f32x4*)(&bv6[i])); // 3 Rate
			*(f32x4*)(&bv23[i]) = (*(f32x4*)(&bv6[i]) + (f32x4)(1.0f)); // 4 Rate
		}

		}
	} else if (pg0 == 1) {
		i32 bi = off;
	f32* __restrict r_in2 = p->bin2;
	f32* __restrict r_bv6 = p->bk6;
	f32* __restrict r_bv27 = p->bk27;
	f32* __restrict r_bv23 = p->bk23;
		f32* in2 = r_in2 + (bi) * p->nd0p;
		f32* bv6 = r_bv6 + (bi) * pgS0 * p->nd0p;
		f32* bv27 = r_bv27 + (bi) * pgS0 * p->nd0p;
		f32* bv23 = r_bv23 + (bi) * pgS0 * p->nd0p;

		// LOOP  0 [] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv6[i]) = exp10((*(f32x4*)(&in2[i]) * (f32x4)(0.025f))); // 2 Rate
			*(f32x4*)(&bv27[i]) = ((f32x4)(-1.0f) + *(f32x4*)(&bv6[i])); // 3 Rate
			*(f32x4*)(&bv23[i]) = (*(f32x4*)(&bv6[i]) + (f32x4)(1.0f)); // 4 Rate
		}

	}
	if (pg1 == 2) {
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv12 = p->bk12;
	f32* __restrict r_bv14 = p->bk14;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in1 = r_in1 + (bi) * p->nd0p;
		f32* bv12 = r_bv12 + (bi) * pgS1 * p->nd0p;
		f32* bv14 = r_bv14 + (bi) * pgS1 * p->nd0p;

		// LOOP  2 [1] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv12[i]) = ((f32x4)(p->v11) * *(f32x4*)(&in1[i])); // 7 Rate
			*(f32x4*)(&bv14[i]) = cos(*(f32x4*)(&bv12[i])); // 8 Rate
		}

		}
	} else if (pg1 == 1) {
		i32 bi = off;
	f32* __restrict r_in1 = p->bin1;
	f32* __restrict r_bv12 = p->bk12;
	f32* __restrict r_bv14 = p->bk14;
		f32* in1 = r_in1 + (bi) * p->nd0p;
		f32* bv12 = r_bv12 + (bi) * pgS1 * p->nd0p;
		f32* bv14 = r_bv14 + (bi) * pgS1 * p->nd0p;

		// LOOP  2 [1] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv12[i]) = ((f32x4)(p->v11) * *(f32x4*)(&in1[i])); // 7 Rate
			*(f32x4*)(&bv14[i]) = cos(*(f32x4*)(&bv12[i])); // 8 Rate
		}

	}
	if (pg2 == 2) {
	f32* __restrict r_bv27 = p->bk27;
	f32* __restrict r_bv23 = p->bk23;
	f32* __restrict r_bv14 = p->bk14;
	f32* __restrict r_bv34 = p->bk34;
	f32* __restrict r_bv28 = p->bk28;
	f32* __restrict r_bv42 = p->bk42;
	f32* __restrict r_bv29 = p->bk29;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* bv27 = r_bv27 + (bi) * pgS0 * p->nd0p;
		f32* bv23 = r_bv23 + (bi) * pgS0 * p->nd0p;
		f32* bv14 = r_bv14 + (bi) * pgS1 * p->nd0p;
		f32* bv34 = r_bv34 + (bi) * pgS2 * p->nd0p;
		f32* bv28 = r_bv28 + (bi) * pgS2 * p->nd0p;
		f32* bv42 = r_bv42 + (bi) * pgS2 * p->nd0p;
		f32* bv29 = r_bv29 + (bi) * pgS2 * p->nd0p;

		// LOOP  3 [0 2] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv34[i]) = (*(f32x4*)(&bv23[i]) * *(f32x4*)(&bv14[i])); // 9 Rate
			*(f32x4*)(&bv28[i]) = (*(f32x4*)(&bv27[i]) * *(f32x4*)(&bv14[i])); // 10 Rate
			*(f32x4*)(&bv42[i]) = (*(f32x4*)(&bv23[i]) - *(f32x4*)(&bv28[i])); // 11 Rate
			*(f32x4*)(&bv29[i]) = (*(f32x4*)(&bv23[i]) + *(f32x4*)(&bv28[i])); // 18 Rate
		}

		}
	} else if (pg2 == 1) {
		i32 bi = off;
	f32* __restrict r_bv27 = p->bk27;
	f32* __restrict r_bv23 = p->bk23;
	f32* __restrict r_bv14 = p->bk14;
	f32* __restrict r_bv34 = p->bk34;
	f32* __restrict r_bv28 = p->bk28;
	f32* __restrict r_bv42 = p->bk42;
	f32* __restrict r_bv29 = p->bk29;
		f32* bv27 = r_bv27 + (bi) * pgS0 * p->nd0p;
		f32* bv23 = r_bv23 + (bi) * pgS0 * p->nd0p;
		f32* bv14 = r_bv14 + (bi) * pgS1 * p->nd0p;
		f32* bv34 = r_bv34 + (bi) * pgS2 * p->nd0p;
		f32* bv28 = r_bv28 + (bi) * pgS2 * p->nd0p;
		f32* bv42 = r_bv42 + (bi) * pgS2 * p->nd0p;
		f32* bv29 = r_bv29 + (bi) * pgS2 * p->nd0p;

		// LOOP  3 [0 2] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv34[i]) = (*(f32x4*)(&bv23[i]) * *(f32x4*)(&bv14[i])); // 9 Rate
			*(f32x4*)(&bv28[i]) = (*(f32x4*)(&bv27[i]) * *(f32x4*)(&bv14[i])); // 10 Rate
			*(f32x4*)(&bv42[i]) = (*(f32x4*)(&bv23[i]) - *(f32x4*)(&bv28[i])); // 11 Rate
			*(f32x4*)(&bv29[i]) = (*(f32x4*)(&bv23[i]) + *(f32x4*)(&bv28[i])); // 18 Rate
		}

	}
	if (pg5 == 2) {
	f32* __restrict r_in3 = p->bin3;
	f32* __restrict r_bv6 = p->bk6;
	f32* __restrict r_bv27 = p->bk27;
	f32* __restrict r_bv12 = p->bk12;
	f32* __restrict r_bv34 = p->bk34;
	f32* __restrict r_bv42 = p->bk42;
	f32* __restrict r_bv29 = p->bk29;
	f32* __restrict r_bv21 = p->bk21;
	f32* __restrict r_bv52 = p->bk52;
	f32* __restrict r_bv54 = p->bk54;
	f32* __restrict r_bv56 = p->bk56;
	f32* __restrict r_bv53 = p->bk53;
	f32* __restrict r_bv55 = p->bk55;
	f32* __restrict r_bv57 = p->bk57;
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in3 = r_in3 + (bi) * p->nd0p;
		f32* bv6 = r_bv6 + (bi) * pgS0 * p->nd0p;
		f32* bv27 = r_bv27 + (bi) * pgS0 * p->nd0p;
		f32* bv12 = r_bv12 + (bi) * pgS1 * p->nd0p;
		f32* bv34 = r_bv34 + (bi) * pgS2 * p->nd0p;
		f32* bv42 = r_bv42 + (bi) * pgS2 * p->nd0p;
		f32* bv29 = r_bv29 + (bi) * pgS2 * p->nd0p;
		f32* bv21 = r_bv21 + (bi) * pgS5 * p->nd0p;
		f32* bv52 = r_bv52 + (bi) * pgS5 * p->nd0p;
		f32* bv54 = r_bv54 + (bi) * pgS5 * p->nd0p;
		f32* bv56 = r_bv56 + (bi) * pgS5 * p->nd0p;
		f32* bv53 = r_bv53 + (bi) * pgS5 * p->nd0p;
		f32* bv55 = r_bv55 + (bi) * pgS5 * p->nd0p;
		f32* bv57 = r_bv57 + (bi) * pgS5 * p->nd0p;

		// LOOP  5 [0 2 3 4] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv21[i]) = (((f32x4)(2.0f) * sqrt(*(f32x4*)(&bv6[i]))) * ((sin(*(f32x4*)(&bv12[i])) * *(f32x4*)(&in3[i])) * (f32x4)(0.5f))); // 13 Rate
			*(f32x4*)(&bv52[i]) = ((f32x4)(1.0f) / (*(f32x4*)(&bv42[i]) + *(f32x4*)(&bv21[i]))); // 14 Rate
			*(f32x4*)(&bv54[i]) = ((((f32x4)(-2.0f) * *(f32x4*)(&bv6[i])) * (*(f32x4*)(&bv27[i]) + *(f32x4*)(&bv34[i]))) * *(f32x4*)(&bv52[i])); // 15 Rate
			*(f32x4*)(&bv56[i]) = (((f32x4)(2.0f) * (*(f32x4*)(&bv27[i]) - *(f32x4*)(&bv34[i]))) * *(f32x4*)(&bv52[i])); // 17 Rate
			*(f32x4*)(&bv53[i]) = ((*(f32x4*)(&bv6[i]) * (*(f32x4*)(&bv29[i]) + *(f32x4*)(&bv21[i]))) * *(f32x4*)(&bv52[i])); // 19 Rate
			*(f32x4*)(&bv55[i]) = ((*(f32x4*)(&bv6[i]) * (*(f32x4*)(&bv29[i]) - *(f32x4*)(&bv21[i]))) * *(f32x4*)(&bv52[i])); // 22 Rate
			*(f32x4*)(&bv57[i]) = ((*(f32x4*)(&bv42[i]) - *(f32x4*)(&bv21[i])) * *(f32x4*)(&bv52[i])); // 23 Rate
		}

		}
	} else if (pg5 == 1) {
		i32 bi = off;
	f32* __restrict r_in3 = p->bin3;
	f32* __restrict r_bv6 = p->bk6;
	f32* __restrict r_bv27 = p->bk27;
	f32* __restrict r_bv12 = p->bk12;
	f32* __restrict r_bv34 = p->bk34;
	f32* __restrict r_bv42 = p->bk42;
	f32* __restrict r_bv29 = p->bk29;
	f32* __restrict r_bv21 = p->bk21;
	f32* __restrict r_bv52 = p->bk52;
	f32* __restrict r_bv54 = p->bk54;
	f32* __restrict r_bv56 = p->bk56;
	f32* __restrict r_bv53 = p->bk53;
	f32* __restrict r_bv55 = p->bk55;
	f32* __restrict r_bv57 = p->bk57;
		f32* in3 = r_in3 + (bi) * p->nd0p;
		f32* bv6 = r_bv6 + (bi) * pgS0 * p->nd0p;
		f32* bv27 = r_bv27 + (bi) * pgS0 * p->nd0p;
		f32* bv12 = r_bv12 + (bi) * pgS1 * p->nd0p;
		f32* bv34 = r_bv34 + (bi) * pgS2 * p->nd0p;
		f32* bv42 = r_bv42 + (bi) * pgS2 * p->nd0p;
		f32* bv29 = r_bv29 + (bi) * pgS2 * p->nd0p;
		f32* bv21 = r_bv21 + (bi) * pgS5 * p->nd0p;
		f32* bv52 = r_bv52 + (bi) * pgS5 * p->nd0p;
		f32* bv54 = r_bv54 + (bi) * pgS5 * p->nd0p;
		f32* bv56 = r_bv56 + (bi) * pgS5 * p->nd0p;
		f32* bv53 = r_bv53 + (bi) * pgS5 * p->nd0p;
		f32* bv55 = r_bv55 + (bi) * pgS5 * p->nd0p;
		f32* bv57 = r_bv57 + (bi) * pgS5 * p->nd0p;

		// LOOP  5 [0 2 3 4] Block chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			*(f32x4*)(&bv21[i]) = (((f32x4)(2.0f) * sqrt(*(f32x4*)(&bv6[i]))) * ((sin(*(f32x4*)(&bv12[i])) * *(f32x4*)(&in3[i])) * (f32x4)(0.5f))); // 13 Rate
			*(f32x4*)(&bv52[i]) = ((f32x4)(1.0f) / (*(f32x4*)(&bv42[i]) + *(f32x4*)(&bv21[i]))); // 14 Rate
			*(f32x4*)(&bv54[i]) = ((((f32x4)(-2.0f) * *(f32x4*)(&bv6[i])) * (*(f32x4*)(&bv27[i]) + *(f32x4*)(&bv34[i]))) * *(f32x4*)(&bv52[i])); // 15 Rate
			*(f32x4*)(&bv56[i]) = (((f32x4)(2.0f) * (*(f32x4*)(&bv27[i]) - *(f32x4*)(&bv34[i]))) * *(f32x4*)(&bv52[i])); // 17 Rate
			*(f32x4*)(&bv53[i]) = ((*(f32x4*)(&bv6[i]) * (*(f32x4*)(&bv29[i]) + *(f32x4*)(&bv21[i]))) * *(f32x4*)(&bv52[i])); // 19 Rate
			*(f32x4*)(&bv55[i]) = ((*(f32x4*)(&bv6[i]) * (*(f32x4*)(&bv29[i]) - *(f32x4*)(&bv21[i]))) * *(f32x4*)(&bv52[i])); // 22 Rate
			*(f32x4*)(&bv57[i]) = ((*(f32x4*)(&bv42[i]) - *(f32x4*)(&bv21[i])) * *(f32x4*)(&bv52[i])); // 23 Rate
		}

	}
	{
	f32* __restrict r_in0 = p->bin0;
	f32* __restrict r_out0 = p->bout0;
	f32* __restrict r_bv54 = p->bk54;
	f32* __restrict r_bv56 = p->bk56;
	f32* __restrict r_bv53 = p->bk53;
	f32* __restrict r_bv55 = p->bk55;
	f32* __restrict r_bv57 = p->bk57;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * p->nd0p;
		f32* out0 = r_out0 + (bi) * p->nd0p;
		f32* bv54 = r_bv54 + (bi) * pgS5 * p->nd0p;
		f32* bv56 = r_bv56 + (bi) * pgS5 * p->nd0p;
		f32* bv53 = r_bv53 + (bi) * pgS5 * p->nd0p;
		f32* bv55 = r_bv55 + (bi) * pgS5 * p->nd0p;
		f32* bv57 = r_bv57 + (bi) * pgS5 * p->nd0p;

		// LOOP  6 [5] Audio chans
		// SIMD 4x (padded)
		for (usize i = 0; i < (usize)p->nd0p; i += 4) {
			f32x4 v60 = ((*(f32x4*)(&bv53[i]) * *(f32x4*)(&in0[i])) + *(f32x4*)(&p->d0[i])); // 20 FanOut
			*(f32x4*)(&p->d0[i]) = (((*(f32x4*)(&bv54[i]) * *(f32x4*)(&in0[i])) - (*(f32x4*)(&bv56[i]) * v60)) + *(f32x4*)(&p->d1[i])); // 21 DelayWrite
			*(f32x4*)(&p->d1[i]) = ((*(f32x4*)(&bv55[i]) * *(f32x4*)(&in0[i])) - (*(f32x4*)(&bv57[i]) * v60)); // 24 DelayWrite
			*(f32x4*)&out0[i] = v60; // 25 Sink outlet
		}

	}
	}
	u_highShelf_g_scatter(p, off, n);
	p->pg_first = 0;
}

tzpl_SynthFuns u_highShelf_g_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_highShelf_g_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_highShelf_g_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_highShelf_g_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_highShelf_g_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_highShelf_g_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_highShelf_g_process,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_highShelf_g";
	def.funs = u_highShelf_g_funs;
	def.num_ins = 4;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"in", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
		{"freq", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {10.0, 20000.0, 1000.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"db", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {-48.0, 48.0, 0.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"rq", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 2.0, 0.7071, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 1}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	return def;
}


static tzpl_SErr u_highShelf_g_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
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
	outs[0].dims[0] = (uint32_t)(1);
	outs[0].dims[1] = (uint32_t)(1);
	outs[0].dims[2] = (uint32_t)(1);
	outs[0].dims[3] = (uint32_t)(a[0]);
	outs[0].rank = 1;
	return tzpl_errNone;
}

tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = { {"chans", 1} };
	tzpl_ArgDefList list = {1, args, u_highShelf_g_shapes, (tzpl_SynthData* (*)(int32_t, const int64_t*))u_highShelf_g_allocArgs};
	return list;
}



} // namespace tzplv_u_highShelf_g

namespace {
struct u_highShelf_Variants {
	tzpl_SynthDef defs[2];
	u_highShelf_Variants() {
		defs[0] = tzplv_u_highShelf_0::load();
		defs[1] = tzplv_u_highShelf_1::load();
	}
};
u_highShelf_Variants const& u_highShelf_variants() { static u_highShelf_Variants v; return v; }
const int64_t u_highShelf_variantArgs[2][1] = {
	{1},
	{2},
};
int u_highShelf_findVariant(const int64_t* a) {
	for (int k = 0; k < 2; ++k) {
		bool same = true;
		for (int i = 0; i < 1; ++i) same = same && a[i] == u_highShelf_variantArgs[k][i];
		if (same) return k;
	}
	return -1;
}
} // namespace

static tzpl_SErr u_highShelf_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
	return tzplv_u_highShelf_g::loadArgDefs().shapes(a, ins, outs);
}

static tzpl_SynthData* u_highShelf_allocArgs(int32_t maxBlock, const int64_t* a) {
	int k = u_highShelf_findVariant(a);
	if (k < 0) return tzplv_u_highShelf_g::loadArgDefs().alloc(maxBlock, a);
	tzpl_SynthDef const& d = u_highShelf_variants().defs[k];
	tzpl_SynthData* p = d.funs.alloc(maxBlock);
	if (p) p->funs = d.funs;
	return p;
}

static tzpl_SynthDef load() {
	tzpl_SynthDef def = u_highShelf_variants().defs[0];
	def.name = "u_highShelf";
	return def;
}

static tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = {
		{"chans", 1},
	};
	tzpl_ArgDefList list = {1, args, u_highShelf_shapes, u_highShelf_allocArgs};
	return list;
}

extern "C" const tzpl_StaticPlugin tzplp_u_highShelf = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	loadArgDefs,
};
