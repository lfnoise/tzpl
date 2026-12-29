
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

// ---- variant 0: u_wtLead(8)
namespace tzplv_u_wtLead_0 {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_wtLead_v0_funs;

typedef struct u_wtLead_v0 {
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
	f32* bin10;

	// block buffers (maxBlock rows)
	f32* bt209;

	f32 voice_v12[8];
	f32 voice_v34[8];
	f32 voice_v42[8];
	f32 voice_v74[8];
	f32 voice_v82[8];
	f32 voice_v13[8];
	f64 voice_v105[8];
	f32 voice_v165[8];
	f32 voice_v98[8];
	f32 voice_v114[8];
	f32 voice_v26[8];
	f32 voice_v30[8];
	f32 voice_v70[8];
	f32 voice_v18[8];
	f32 voice_v24[8];
	f32 voice_v58[8];
	f32 voice_v64[8];
	f32 voice_v10[8];
	f64 voice_v106[8];
	f64 voice_v126[8];
	f64 voice_v127[8];
	f64 voice_v146[8];
	f64 voice_v132[8];
	f64 voice_v138[8];
	f64 voice_v154[8];
	f32 voice_v11[8];
	// per-voice delays (SoA)
	f32 voice_d0[8];
	i32 voice_d1[8];
	f32 voice_d2[8];
	i32 voice_d3[8];
	f64 voice_d4[8];
	f32 voice_d5[8];
	f32 voice_d6[8];

	u64 voice_d0_mask[8];
	u64 voice_d1_mask[8];
	u64 voice_d2_mask[8];
	u64 voice_d3_mask[8];
	u64 voice_d4_mask[8];
	u64 voice_d5_mask[8];
	u64 voice_d6_mask[8];

	// idle voices: skipped until their next note
	u8 vidle[8];
	i64 vsilent[8];
	f32 vdone[8];

	tzpl_Buffer* buf0;
	// parameter groups: cached source versions
	u32 pgv2[1];
	u32 pgv3[1];
	u32 pgv0[1];
	u32 pgv1[1];
	u32 pgv9[1];
	u32 pgv7[1];
	u32 pgv8[1];
	u32 pgv4[1];
	u32 pgv5[1];
	u32 pgv6[1];
	u32 pgv10[24];
	u8 pg_first;
	u8 pg_vforce[8];

} u_wtLead_v0;

u_wtLead_v0* u_wtLead_v0_alloc(int32_t maxBlock) {
	u_wtLead_v0* p = (u_wtLead_v0*)calloc(1, sizeof(u_wtLead_v0));
	p->funs = u_wtLead_v0_funs;
	if (maxBlock < 1) maxBlock = 1;
	p->bin10 = (f32*)calloc((size_t)maxBlock * 24, sizeof(f32));
	p->bt209 = (f32*)calloc((size_t)maxBlock * 8, sizeof(f32));
	return p;
}

tzpl_SErr u_wtLead_v0_free(u_wtLead_v0* p) {
	tzpl_SErr u_wtLead_v0_uninit(u_wtLead_v0* p);
	u_wtLead_v0_uninit(p);
	free(p->bin10);
	free(p->bt209);
	free(p);
	return tzpl_errNone;
}

static inline void u_wtLead_v0_gather(u_wtLead_v0* p, i32 from, i32 count) {
	for (int c = 0; c < 24; ++c) {
		const f32* src = (const f32*)p->ins[10].chans[c];
		for (i32 i = from; i < from + count; ++i) p->bin10[i * 24 + c] = src[i];
	}
}

static inline void u_wtLead_v0_scatter(u_wtLead_v0* p, i32 from, i32 count) {
}

tzpl_SErr u_wtLead_v0_init(u_wtLead_v0* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z0[1] = {}; f32* in0 = z0; (void)in0;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;
	static f32 z2[1] = {}; f32* in2 = z2; (void)in2;
	static f32 z3[1] = {}; f32* in3 = z3; (void)in3;
	static f32 z4[1] = {}; f32* in4 = z4; (void)in4;
	static f32 z5[1] = {}; f32* in5 = z5; (void)in5;
	static f32 z6[1] = {}; f32* in6 = z6; (void)in6;
	static f32 z7[1] = {}; f32* in7 = z7; (void)in7;
	static f32 z8[1] = {}; f32* in8 = z8; (void)in8;
	static f32 z9[1] = {}; f32* in9 = z9; (void)in9;
	f32* in10 = p->bin10; (void)in10;

	// LOOP  4 [] Init 1
	// SIMD 4x (flat voice)
	for (usize i = 0; i < 8; i += 4) {
		*(f32x4*)(&p->voice_v13[i]) = (f32x4)((f32)(p->fs)); // 10 Rate
		f32x4 v104 = (f32x4)((f32)(p->sd)); // 36 FanOut
		*(f64x4*)(&p->voice_v105[i]) = convert<f64>(v104); // 37 Rate
		*(f32x4*)(&p->voice_v165[i]) = ((f32x4)(6.2831855f) * v104); // 41 Rate
		*(f32x4*)(&p->voice_v98[i]) = ((f32x4)(0.45f) * *(f32x4*)(&p->voice_v13[i])); // 44 Rate
		*(f32x4*)(&p->voice_v114[i]) = (*(f32x4*)(&p->voice_v13[i]) * (f32x4)(0.5f)); // 51 Rate
	}

	for (int i = 0; i < 8; ++i) p->voice_d4[i] = 0.0f;
	p->buf0 = nullptr;
	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	memset(p->pgv3, 0xff, sizeof(p->pgv3));
	memset(p->pgv0, 0xff, sizeof(p->pgv0));
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	memset(p->pgv9, 0xff, sizeof(p->pgv9));
	memset(p->pgv7, 0xff, sizeof(p->pgv7));
	memset(p->pgv8, 0xff, sizeof(p->pgv8));
	memset(p->pgv4, 0xff, sizeof(p->pgv4));
	memset(p->pgv5, 0xff, sizeof(p->pgv5));
	memset(p->pgv6, 0xff, sizeof(p->pgv6));
	memset(p->pgv10, 0xff, sizeof(p->pgv10));
	p->pg_first = 1;
	memset(p->pg_vforce, 1, sizeof(p->pg_vforce));
	return tzpl_errNone;
}

tzpl_SErr u_wtLead_v0_uninit(u_wtLead_v0* p) {
	return tzpl_errNone;
}

tzpl_SErr u_wtLead_v0_reset(u_wtLead_v0* p) {
	tzpl_Buffer* save_buf0 = p->buf0;
	u_wtLead_v0_uninit(p);
	u_wtLead_v0_init(p);
	p->buf0 = save_buf0;
	return tzpl_errNone;
}

void u_wtLead_v0_process(u_wtLead_v0* p, i32 off, i32 n) {
	const i32 mb = p->maxBlock; (void)mb;
	// idle voices (copied: resetVoice runs between calls)
	u8 vidle[8];
	std::memcpy(vidle, p->vidle, sizeof vidle);
	f32 vlive[8];
	for (int k = 0; k < 8; ++k) vlive[k] = vidle[k / 1] ? 0.0f : 1.0f;
	u8 vgoff[8];
	for (int v = 0; v < 8; ++v) vgoff[v] = p->ins[10].isConst[v * 3] && ((const f32*)p->ins[10].chans[v * 3])[off + n - 1] <= 0.0f;
	bool vtrack = false;
	for (int v = 0; v < 8; ++v) vtrack |= vgoff[v] && !vidle[v];
	f32 vpeak[8] = {};
	// parameter groups: 0 cached, 1 compute once, 2 every sample
	u8 pgd2 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[2].isConst[c];
		u32 v = p->ins[2].version[c];
		u8 d = !k ? 2 : (v != p->pgv2[c] ? 1 : 0);
		if (d > pgd2) pgd2 = d;
		p->pgv2[c] = k ? v : 0xffffffffu;
	}
	u8 pgd3 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[3].isConst[c];
		u32 v = p->ins[3].version[c];
		u8 d = !k ? 2 : (v != p->pgv3[c] ? 1 : 0);
		if (d > pgd3) pgd3 = d;
		p->pgv3[c] = k ? v : 0xffffffffu;
	}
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
	u8 pgd9 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[9].isConst[c];
		u32 v = p->ins[9].version[c];
		u8 d = !k ? 2 : (v != p->pgv9[c] ? 1 : 0);
		if (d > pgd9) pgd9 = d;
		p->pgv9[c] = k ? v : 0xffffffffu;
	}
	u8 pgd7 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[7].isConst[c];
		u32 v = p->ins[7].version[c];
		u8 d = !k ? 2 : (v != p->pgv7[c] ? 1 : 0);
		if (d > pgd7) pgd7 = d;
		p->pgv7[c] = k ? v : 0xffffffffu;
	}
	u8 pgd8 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[8].isConst[c];
		u32 v = p->ins[8].version[c];
		u8 d = !k ? 2 : (v != p->pgv8[c] ? 1 : 0);
		if (d > pgd8) pgd8 = d;
		p->pgv8[c] = k ? v : 0xffffffffu;
	}
	u8 pgd4 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[4].isConst[c];
		u32 v = p->ins[4].version[c];
		u8 d = !k ? 2 : (v != p->pgv4[c] ? 1 : 0);
		if (d > pgd4) pgd4 = d;
		p->pgv4[c] = k ? v : 0xffffffffu;
	}
	u8 pgd5 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[5].isConst[c];
		u32 v = p->ins[5].version[c];
		u8 d = !k ? 2 : (v != p->pgv5[c] ? 1 : 0);
		if (d > pgd5) pgd5 = d;
		p->pgv5[c] = k ? v : 0xffffffffu;
	}
	u8 pgd6 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[6].isConst[c];
		u32 v = p->ins[6].version[c];
		u8 d = !k ? 2 : (v != p->pgv6[c] ? 1 : 0);
		if (d > pgd6) pgd6 = d;
		p->pgv6[c] = k ? v : 0xffffffffu;
	}
	u8 pgd10[24];
	u8 pgd10_any = 0;
	for (int c = 0; c < 24; ++c) {
		bool k = p->ins[10].isConst[c];
		u32 v = p->ins[10].version[c];
		u8 d = !k ? 2 : (v != p->pgv10[c] ? 1 : 0);
		pgd10[c] = d;
		if (d > pgd10_any) pgd10_any = d;
		p->pgv10[c] = k ? v : 0xffffffffu;
	}
	u8 pg0[8];
	u8 pg0_any = 0;
	for (int v = 0; v < 8; ++v) {
		u8 m = std::max<u8>({p->pg_first, p->pg_vforce[v]});
		m = std::max(m, pgd10[v * 3 + 0]);
		pg0[v] = m;
		if (m > pg0_any) pg0_any = m;
	}
	u8 pg1 = std::max<u8>({p->pg_first, pgd2});
	u8 pg2 = std::max<u8>({p->pg_first, pgd3});
	u8 pg3[8];
	u8 pg3_any = 0;
	for (int v = 0; v < 8; ++v) {
		u8 m = std::max<u8>({p->pg_first, pgd3, p->pg_vforce[v]});
		pg3[v] = m;
		if (m > pg3_any) pg3_any = m;
	}
	u8 pg4 = std::max<u8>({p->pg_first, pgd0});
	u8 pg5[8];
	u8 pg5_any = 0;
	for (int v = 0; v < 8; ++v) {
		u8 m = std::max<u8>({p->pg_first, pgd0, p->pg_vforce[v]});
		pg5[v] = m;
		if (m > pg5_any) pg5_any = m;
	}
	u8 pg6 = std::max<u8>({p->pg_first, pgd1});
	u8 pg7[8];
	u8 pg7_any = 0;
	for (int v = 0; v < 8; ++v) {
		u8 m = std::max<u8>({p->pg_first, pgd1, p->pg_vforce[v]});
		pg7[v] = m;
		if (m > pg7_any) pg7_any = m;
	}
	u8 pg8 = std::max<u8>({p->pg_first, pgd9});
	u8 pg9 = std::max<u8>({p->pg_first, pgd7});
	u8 pg10[8];
	u8 pg10_any = 0;
	for (int v = 0; v < 8; ++v) {
		u8 m = std::max<u8>({p->pg_first, pgd7, p->pg_vforce[v]});
		pg10[v] = m;
		if (m > pg10_any) pg10_any = m;
	}
	u8 pg11 = std::max<u8>({p->pg_first, pgd8});
	u8 pg12[8];
	u8 pg12_any = 0;
	for (int v = 0; v < 8; ++v) {
		u8 m = std::max<u8>({p->pg_first, pgd8, p->pg_vforce[v]});
		pg12[v] = m;
		if (m > pg12_any) pg12_any = m;
	}
	u8 pg13[8];
	u8 pg13_any = 0;
	for (int v = 0; v < 8; ++v) {
		u8 m = std::max<u8>({p->pg_first, p->pg_vforce[v]});
		m = std::max(m, pgd10[v * 3 + 1]);
		pg13[v] = m;
		if (m > pg13_any) pg13_any = m;
	}
	u8 pg14 = std::max<u8>({p->pg_first, pgd4});
	u8 pg15 = std::max<u8>({p->pg_first, pgd5});
	u8 pg16 = std::max<u8>({p->pg_first, pgd6});
	u8 pg17[8];
	u8 pg17_any = 0;
	for (int v = 0; v < 8; ++v) {
		u8 m = std::max<u8>({p->pg_first, p->pg_vforce[v]});
		m = std::max(m, pgd10[v * 3 + 2]);
		pg17[v] = m;
		if (m > pg17_any) pg17_any = m;
	}
	i32 pgS1 = pg1 == 2;
	i32 pgS2 = pg2 == 2;
	i32 pgS4 = pg4 == 2;
	i32 pgS6 = pg6 == 2;
	i32 pgS8 = pg8 == 2;
	i32 pgS9 = pg9 == 2;
	i32 pgS11 = pg11 == 2;
	i32 pgS14 = pg14 == 2;
	i32 pgS15 = pg15 == 2;
	i32 pgS16 = pg16 == 2;
	if (p->pg_first || pgd10_any) for (int c = 0; c < 24; ++c) {
		const f32* src = (const f32*)p->ins[10].chans[c];
		for (i32 i = off; i < off + n; ++i) p->bin10[i * 24 + c] = src[i];
	}
	{
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_in3 = (f32*)p->ins[3].chans[0];
	f32* __restrict r_in4 = (f32*)p->ins[4].chans[0];
	f32* __restrict r_in5 = (f32*)p->ins[5].chans[0];
	f32* __restrict r_in6 = (f32*)p->ins[6].chans[0];
	f32* __restrict r_in7 = (f32*)p->ins[7].chans[0];
	f32* __restrict r_in8 = (f32*)p->ins[8].chans[0];
	f32* __restrict r_in9 = (f32*)p->ins[9].chans[0];
	f32* __restrict r_in10 = p->bin10;
	f32* __restrict r_v209 = p->bt209;
	for (usize G = 0; G < 8; G += 4) {
		if (all_idle<4>(&vidle[G])) {
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* v209 = r_v209 + (bi) * 8;
			for (usize k = G * 1; k < G * 1 + 4; ++k) v209[k] = 0;
		}
		continue;
		}
		const i64 o_v12 = i64(G) * i64(sizeof(p->voice_v12) / sizeof(p->voice_v12[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v12[0])> l_voice_v12[4 * (sizeof(p->voice_v12) / sizeof(p->voice_v12[0]) / 8)];
		std::memcpy(l_voice_v12, &p->voice_v12[o_v12], sizeof l_voice_v12);
		const i64 o_v34 = i64(G) * i64(sizeof(p->voice_v34) / sizeof(p->voice_v34[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v34[0])> l_voice_v34[4 * (sizeof(p->voice_v34) / sizeof(p->voice_v34[0]) / 8)];
		std::memcpy(l_voice_v34, &p->voice_v34[o_v34], sizeof l_voice_v34);
		const i64 o_v42 = i64(G) * i64(sizeof(p->voice_v42) / sizeof(p->voice_v42[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v42[0])> l_voice_v42[4 * (sizeof(p->voice_v42) / sizeof(p->voice_v42[0]) / 8)];
		std::memcpy(l_voice_v42, &p->voice_v42[o_v42], sizeof l_voice_v42);
		const i64 o_v74 = i64(G) * i64(sizeof(p->voice_v74) / sizeof(p->voice_v74[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v74[0])> l_voice_v74[4 * (sizeof(p->voice_v74) / sizeof(p->voice_v74[0]) / 8)];
		std::memcpy(l_voice_v74, &p->voice_v74[o_v74], sizeof l_voice_v74);
		const i64 o_v82 = i64(G) * i64(sizeof(p->voice_v82) / sizeof(p->voice_v82[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v82[0])> l_voice_v82[4 * (sizeof(p->voice_v82) / sizeof(p->voice_v82[0]) / 8)];
		std::memcpy(l_voice_v82, &p->voice_v82[o_v82], sizeof l_voice_v82);
		const i64 o_v26 = i64(G) * i64(sizeof(p->voice_v26) / sizeof(p->voice_v26[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v26[0])> l_voice_v26[4 * (sizeof(p->voice_v26) / sizeof(p->voice_v26[0]) / 8)];
		std::memcpy(l_voice_v26, &p->voice_v26[o_v26], sizeof l_voice_v26);
		const i64 o_v13 = i64(G) * i64(sizeof(p->voice_v13) / sizeof(p->voice_v13[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v13[0])> l_voice_v13[4 * (sizeof(p->voice_v13) / sizeof(p->voice_v13[0]) / 8)];
		std::memcpy(l_voice_v13, &p->voice_v13[o_v13], sizeof l_voice_v13);
		const i64 o_v30 = i64(G) * i64(sizeof(p->voice_v30) / sizeof(p->voice_v30[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v30[0])> l_voice_v30[4 * (sizeof(p->voice_v30) / sizeof(p->voice_v30[0]) / 8)];
		std::memcpy(l_voice_v30, &p->voice_v30[o_v30], sizeof l_voice_v30);
		const i64 o_v70 = i64(G) * i64(sizeof(p->voice_v70) / sizeof(p->voice_v70[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v70[0])> l_voice_v70[4 * (sizeof(p->voice_v70) / sizeof(p->voice_v70[0]) / 8)];
		std::memcpy(l_voice_v70, &p->voice_v70[o_v70], sizeof l_voice_v70);
		const i64 o_v18 = i64(G) * i64(sizeof(p->voice_v18) / sizeof(p->voice_v18[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v18[0])> l_voice_v18[4 * (sizeof(p->voice_v18) / sizeof(p->voice_v18[0]) / 8)];
		std::memcpy(l_voice_v18, &p->voice_v18[o_v18], sizeof l_voice_v18);
		const i64 o_v24 = i64(G) * i64(sizeof(p->voice_v24) / sizeof(p->voice_v24[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v24[0])> l_voice_v24[4 * (sizeof(p->voice_v24) / sizeof(p->voice_v24[0]) / 8)];
		std::memcpy(l_voice_v24, &p->voice_v24[o_v24], sizeof l_voice_v24);
		const i64 o_v58 = i64(G) * i64(sizeof(p->voice_v58) / sizeof(p->voice_v58[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v58[0])> l_voice_v58[4 * (sizeof(p->voice_v58) / sizeof(p->voice_v58[0]) / 8)];
		std::memcpy(l_voice_v58, &p->voice_v58[o_v58], sizeof l_voice_v58);
		const i64 o_v64 = i64(G) * i64(sizeof(p->voice_v64) / sizeof(p->voice_v64[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v64[0])> l_voice_v64[4 * (sizeof(p->voice_v64) / sizeof(p->voice_v64[0]) / 8)];
		std::memcpy(l_voice_v64, &p->voice_v64[o_v64], sizeof l_voice_v64);
		const i64 o_v10 = i64(G) * i64(sizeof(p->voice_v10) / sizeof(p->voice_v10[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v10[0])> l_voice_v10[4 * (sizeof(p->voice_v10) / sizeof(p->voice_v10[0]) / 8)];
		std::memcpy(l_voice_v10, &p->voice_v10[o_v10], sizeof l_voice_v10);
		const i64 o_v106 = i64(G) * i64(sizeof(p->voice_v106) / sizeof(p->voice_v106[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v106[0])> l_voice_v106[4 * (sizeof(p->voice_v106) / sizeof(p->voice_v106[0]) / 8)];
		std::memcpy(l_voice_v106, &p->voice_v106[o_v106], sizeof l_voice_v106);
		const i64 o_v105 = i64(G) * i64(sizeof(p->voice_v105) / sizeof(p->voice_v105[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v105[0])> l_voice_v105[4 * (sizeof(p->voice_v105) / sizeof(p->voice_v105[0]) / 8)];
		std::memcpy(l_voice_v105, &p->voice_v105[o_v105], sizeof l_voice_v105);
		const i64 o_v126 = i64(G) * i64(sizeof(p->voice_v126) / sizeof(p->voice_v126[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v126[0])> l_voice_v126[4 * (sizeof(p->voice_v126) / sizeof(p->voice_v126[0]) / 8)];
		std::memcpy(l_voice_v126, &p->voice_v126[o_v126], sizeof l_voice_v126);
		const i64 o_v114 = i64(G) * i64(sizeof(p->voice_v114) / sizeof(p->voice_v114[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v114[0])> l_voice_v114[4 * (sizeof(p->voice_v114) / sizeof(p->voice_v114[0]) / 8)];
		std::memcpy(l_voice_v114, &p->voice_v114[o_v114], sizeof l_voice_v114);
		const i64 o_v127 = i64(G) * i64(sizeof(p->voice_v127) / sizeof(p->voice_v127[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v127[0])> l_voice_v127[4 * (sizeof(p->voice_v127) / sizeof(p->voice_v127[0]) / 8)];
		std::memcpy(l_voice_v127, &p->voice_v127[o_v127], sizeof l_voice_v127);
		const i64 o_v146 = i64(G) * i64(sizeof(p->voice_v146) / sizeof(p->voice_v146[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v146[0])> l_voice_v146[4 * (sizeof(p->voice_v146) / sizeof(p->voice_v146[0]) / 8)];
		std::memcpy(l_voice_v146, &p->voice_v146[o_v146], sizeof l_voice_v146);
		const i64 o_v132 = i64(G) * i64(sizeof(p->voice_v132) / sizeof(p->voice_v132[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v132[0])> l_voice_v132[4 * (sizeof(p->voice_v132) / sizeof(p->voice_v132[0]) / 8)];
		std::memcpy(l_voice_v132, &p->voice_v132[o_v132], sizeof l_voice_v132);
		const i64 o_v138 = i64(G) * i64(sizeof(p->voice_v138) / sizeof(p->voice_v138[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v138[0])> l_voice_v138[4 * (sizeof(p->voice_v138) / sizeof(p->voice_v138[0]) / 8)];
		std::memcpy(l_voice_v138, &p->voice_v138[o_v138], sizeof l_voice_v138);
		const i64 o_v154 = i64(G) * i64(sizeof(p->voice_v154) / sizeof(p->voice_v154[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v154[0])> l_voice_v154[4 * (sizeof(p->voice_v154) / sizeof(p->voice_v154[0]) / 8)];
		std::memcpy(l_voice_v154, &p->voice_v154[o_v154], sizeof l_voice_v154);
		const i64 o_v11 = i64(G) * i64(sizeof(p->voice_v11) / sizeof(p->voice_v11[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v11[0])> l_voice_v11[4 * (sizeof(p->voice_v11) / sizeof(p->voice_v11[0]) / 8)];
		std::memcpy(l_voice_v11, &p->voice_v11[o_v11], sizeof l_voice_v11);
		const i64 o_d0 = i64(G) * i64(sizeof(p->voice_d0) / sizeof(p->voice_d0[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_d0[0])> l_voice_d0[4 * (sizeof(p->voice_d0) / sizeof(p->voice_d0[0]) / 8)];
		std::memcpy(l_voice_d0, &p->voice_d0[o_d0], sizeof l_voice_d0);
		const i64 o_d1 = i64(G) * i64(sizeof(p->voice_d1) / sizeof(p->voice_d1[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_d1[0])> l_voice_d1[4 * (sizeof(p->voice_d1) / sizeof(p->voice_d1[0]) / 8)];
		std::memcpy(l_voice_d1, &p->voice_d1[o_d1], sizeof l_voice_d1);
		const i64 o_d2 = i64(G) * i64(sizeof(p->voice_d2) / sizeof(p->voice_d2[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_d2[0])> l_voice_d2[4 * (sizeof(p->voice_d2) / sizeof(p->voice_d2[0]) / 8)];
		std::memcpy(l_voice_d2, &p->voice_d2[o_d2], sizeof l_voice_d2);
		const i64 o_d3 = i64(G) * i64(sizeof(p->voice_d3) / sizeof(p->voice_d3[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_d3[0])> l_voice_d3[4 * (sizeof(p->voice_d3) / sizeof(p->voice_d3[0]) / 8)];
		std::memcpy(l_voice_d3, &p->voice_d3[o_d3], sizeof l_voice_d3);
		const i64 o_d4 = i64(G) * i64(sizeof(p->voice_d4) / sizeof(p->voice_d4[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_d4[0])> l_voice_d4[4 * (sizeof(p->voice_d4) / sizeof(p->voice_d4[0]) / 8)];
		std::memcpy(l_voice_d4, &p->voice_d4[o_d4], sizeof l_voice_d4);
		const i64 o_v165 = i64(G) * i64(sizeof(p->voice_v165) / sizeof(p->voice_v165[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v165[0])> l_voice_v165[4 * (sizeof(p->voice_v165) / sizeof(p->voice_v165[0]) / 8)];
		std::memcpy(l_voice_v165, &p->voice_v165[o_v165], sizeof l_voice_v165);
		const i64 o_v98 = i64(G) * i64(sizeof(p->voice_v98) / sizeof(p->voice_v98[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_v98[0])> l_voice_v98[4 * (sizeof(p->voice_v98) / sizeof(p->voice_v98[0]) / 8)];
		std::memcpy(l_voice_v98, &p->voice_v98[o_v98], sizeof l_voice_v98);
		const i64 o_d5 = i64(G) * i64(sizeof(p->voice_d5) / sizeof(p->voice_d5[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_d5[0])> l_voice_d5[4 * (sizeof(p->voice_d5) / sizeof(p->voice_d5[0]) / 8)];
		std::memcpy(l_voice_d5, &p->voice_d5[o_d5], sizeof l_voice_d5);
		const i64 o_d6 = i64(G) * i64(sizeof(p->voice_d6) / sizeof(p->voice_d6[0]) / 8);
		alignas(32) std::remove_reference_t<decltype(p->voice_d6[0])> l_voice_d6[4 * (sizeof(p->voice_d6) / sizeof(p->voice_d6[0]) / 8)];
		std::memcpy(l_voice_d6, &p->voice_d6[o_d6], sizeof l_voice_d6);
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32* in1 = r_in1 + (bi) * 1;
		f32* in2 = r_in2 + (bi) * 1;
		f32* in3 = r_in3 + (bi) * 1;
		f32* in4 = r_in4 + (bi) * 1;
		f32* in5 = r_in5 + (bi) * 1;
		f32* in6 = r_in6 + (bi) * 1;
		f32* in7 = r_in7 + (bi) * 1;
		f32* in8 = r_in8 + (bi) * 1;
		f32* in9 = r_in9 + (bi) * 1;
		f32* in10 = r_in10 + (bi) * 24;
		f32* v209 = r_v209 + (bi) * 8;

			// LOOP 21 [1] Audio 8
			if (pg0_any == 2 || (pg0_any == 1 && bi == off))
			for (usize vi = G; vi < G + 4; ++vi) {
				if (!(pg0[vi] == 2 || (pg0[vi] == 1 && bi == off)) || vidle[vi]) continue;

				// LOOP  0 [] Block 1
				{ int i = vi;
					l_voice_v12[(i) - o_v12] = in10[(i) * 3 + 0]; // 1 Input
					l_voice_v34[(i) - o_v34] = (l_voice_v12[(i) - o_v12] > 0.0f); // 2 Rate
					l_voice_v42[(i) - o_v42] = ((l_voice_v12[(i) - o_v12] > 0.0f) * 2.0f); // 4 Rate
					l_voice_v74[(i) - o_v74] = (l_voice_v12[(i) - o_v12] > 0.0f); // 19 Rate
					l_voice_v82[(i) - o_v82] = ((l_voice_v12[(i) - o_v12] > 0.0f) * 2.0f); // 21 Rate
				}

			}
			if (pg3_any == 2 || (pg3_any == 1 && bi == off))
			for (usize vi = G; vi < G + 4; ++vi) {
				if (!(pg3[vi] == 2 || (pg3[vi] == 1 && bi == off)) || vidle[vi]) continue;

				// LOOP  5 [3 4] Block 1
				{ int i = vi;
					l_voice_v26[(i) - o_v26] = (in3[0] * l_voice_v13[(i) - o_v13]); // 11 Rate
					l_voice_v30[(i) - o_v30] = std::pow(0.01f, (1.0f / l_voice_v26[(i) - o_v26])); // 12 Rate
					l_voice_v70[(i) - o_v70] = std::pow(0.01f, (1.0f / l_voice_v26[(i) - o_v26])); // 26 Rate
				}

			}
			if (pg5_any == 2 || (pg5_any == 1 && bi == off))
			for (usize vi = G; vi < G + 4; ++vi) {
				if (!(pg5[vi] == 2 || (pg5[vi] == 1 && bi == off)) || vidle[vi]) continue;

				// LOOP  7 [4 6] Block 1
				{ int i = vi;
					l_voice_v18[(i) - o_v18] = std::pow(0.01f, (1.0f / (in0[0] * l_voice_v13[(i) - o_v13]))); // 14 Rate
				}

			}
			if (pg7_any == 2 || (pg7_any == 1 && bi == off))
			for (usize vi = G; vi < G + 4; ++vi) {
				if (!(pg7[vi] == 2 || (pg7[vi] == 1 && bi == off)) || vidle[vi]) continue;

				// LOOP  9 [4 8] Block 1
				{ int i = vi;
					l_voice_v24[(i) - o_v24] = std::pow(0.01f, (1.0f / (in1[0] * l_voice_v13[(i) - o_v13]))); // 16 Rate
				}

			}
			if (pg10_any == 2 || (pg10_any == 1 && bi == off))
			for (usize vi = G; vi < G + 4; ++vi) {
				if (!(pg10[vi] == 2 || (pg10[vi] == 1 && bi == off)) || vidle[vi]) continue;

				// LOOP 12 [4 11] Block 1
				{ int i = vi;
					l_voice_v58[(i) - o_v58] = std::pow(0.01f, (1.0f / (in7[0] * l_voice_v13[(i) - o_v13]))); // 28 Rate
				}

			}
			if (pg12_any == 2 || (pg12_any == 1 && bi == off))
			for (usize vi = G; vi < G + 4; ++vi) {
				if (!(pg12[vi] == 2 || (pg12[vi] == 1 && bi == off)) || vidle[vi]) continue;

				// LOOP 14 [4 13] Block 1
				{ int i = vi;
					l_voice_v64[(i) - o_v64] = std::pow(0.01f, (1.0f / (in8[0] * l_voice_v13[(i) - o_v13]))); // 30 Rate
				}

			}
			if (pg13_any == 2 || (pg13_any == 1 && bi == off))
			for (usize vi = G; vi < G + 4; ++vi) {
				if (!(pg13[vi] == 2 || (pg13[vi] == 1 && bi == off)) || vidle[vi]) continue;

				// LOOP 16 [4] Block 1
				{ int i = vi;
					l_voice_v10[(i) - o_v10] = in10[(i) * 3 + 1]; // 35 Input
					l_voice_v106[(i) - o_v106] = (f64(l_voice_v10[(i) - o_v10]) * l_voice_v105[(i) - o_v105]); // 38 Rate
					l_voice_v126[(i) - o_v126] = f64(std::min(std::max((3.0f * std::log2((l_voice_v114[(i) - o_v114] / std::max(std::abs(l_voice_v10[(i) - o_v10]), 1e-06f)))), 0.0f), 29.0f)); // 52 Rate
					l_voice_v127[(i) - o_v127] = std::floor(l_voice_v126[(i) - o_v126]); // 53 Rate
					l_voice_v146[(i) - o_v146] = (1.0 + (l_voice_v127[(i) - o_v127] * 16388.0)); // 54 Rate
					l_voice_v132[(i) - o_v132] = std::min(std::max((l_voice_v126[(i) - o_v126] - l_voice_v127[(i) - o_v127]), 0.0), 1.0); // 57 Rate
					l_voice_v138[(i) - o_v138] = ((l_voice_v132[(i) - o_v132] * l_voice_v132[(i) - o_v132]) * (3.0 - (2.0 * l_voice_v132[(i) - o_v132]))); // 58 Rate
					l_voice_v154[(i) - o_v154] = (1.0 + ((l_voice_v127[(i) - o_v127] + 1.0) * 16388.0)); // 59 Rate
				}

			}
			if (pg17_any == 2 || (pg17_any == 1 && bi == off))
			for (usize vi = G; vi < G + 4; ++vi) {
				if (!(pg17[vi] == 2 || (pg17[vi] == 1 && bi == off)) || vidle[vi]) continue;

				// LOOP 20 [] Block 1
				{ int i = vi;
					l_voice_v11[(i) - o_v11] = in10[(i) * 3 + 2]; // 64 Input
				}

			}
			
			// LOOP  1 [0 2 4 5 7 9 10 12 14 16 17 18 19 20] Audio 1
			// SIMD 4x (flat voice)
			{ const usize i = G;
				if (all_idle<4>(&vidle[i])) { *(f32x4*)(&v209[i]) = f32x4(0); continue; }
				f32x4 v31 = *(f32x4*)(&l_voice_d0[(i) - o_d0]); // 3 FanOut
				i32x4 v43 = vseln(*(i32x4*)(&l_voice_d1[(i) - o_d1]), std::array<i32x4, 3>{convert<i32>(*(f32x4*)(&l_voice_v34[(i) - o_v34])), convert<i32>((cmp01<f32>(v31 > (f32x4)(0.99f)) + (f32x4)(1.0f))), convert<i32>(*(f32x4*)(&l_voice_v42[(i) - o_v42]))}); // 5 FanOut
				*(i32x4*)(&l_voice_d1[(i) - o_d1]) = v43; // 6 DelayWrite
				f32x4 v47 = vseln(v43, std::array<f32x4, 3>{(f32x4)(0.0f), (f32x4)(1.0f), (f32x4)(in2[0])}); // 8 FanOut
				f32x4 v51 = (v47 + (vseln(v43, std::array<f32x4, 3>{*(f32x4*)(&l_voice_v30[(i) - o_v30]), *(f32x4*)(&l_voice_v18[(i) - o_v18]), *(f32x4*)(&l_voice_v24[(i) - o_v24])}) * (v31 - v47))); // 17 FanOut
				*(f32x4*)(&l_voice_d0[(i) - o_d0]) = v51; // 18 DelayWrite
				f32x4 v71 = *(f32x4*)(&l_voice_d2[(i) - o_d2]); // 20 FanOut
				i32x4 v83 = vseln(*(i32x4*)(&l_voice_d3[(i) - o_d3]), std::array<i32x4, 3>{convert<i32>(*(f32x4*)(&l_voice_v74[(i) - o_v74])), convert<i32>((cmp01<f32>(v71 > (f32x4)(0.99f)) + (f32x4)(1.0f))), convert<i32>(*(f32x4*)(&l_voice_v82[(i) - o_v82]))}); // 22 FanOut
				*(i32x4*)(&l_voice_d3[(i) - o_d3]) = v83; // 23 DelayWrite
				f32x4 v87 = vseln(v83, std::array<f32x4, 3>{(f32x4)(0.0f), (f32x4)(1.0f), (f32x4)(in9[0])}); // 25 FanOut
				f32x4 v91 = (v87 + (vseln(v83, std::array<f32x4, 3>{*(f32x4*)(&l_voice_v70[(i) - o_v70]), *(f32x4*)(&l_voice_v58[(i) - o_v58]), *(f32x4*)(&l_voice_v64[(i) - o_v64])}) * (v71 - v87))); // 31 FanOut
				*(f32x4*)(&l_voice_d2[(i) - o_d2]) = v91; // 32 DelayWrite
				f64x4 v102 = *(f64x4*)(&l_voice_d4[(i) - o_d4]); // 33 FanOut
				f64x4 v107 = (v102 + *(f64x4*)(&l_voice_v106[(i) - o_v106])); // 39 FanOut
				*(f64x4*)(&l_voice_d4[(i) - o_d4]) = (v107 - floor(v107)); // 40 DelayWrite
				f32x4 v166 = (*(f32x4*)(&l_voice_v165[(i) - o_v165]) * min(((f32x4)(in4[0]) * exp2(((f32x4)(in5[0]) * v91))), *(f32x4*)(&l_voice_v98[(i) - o_v98]))); // 45 FanOut
				f32x4 v168 = cos(v166); // 46 FanOut
				f32x4 v173 = ((f32x4)(1.0f) - v168); // 47 FanOut
				f32x4 v171 = ((sin(v166) * (f32x4)(in6[0])) * (f32x4)(0.5f)); // 49 FanOut
				f32x4 v185 = ((f32x4)(1.0f) / ((f32x4)(1.0f) + v171)); // 50 FanOut
				f64x4 v140 = (v102 * (f64x4)(16384.0)); // 55 FanOut
				f64x4 v148 = [&]() -> f64x4 { auto _b = p->buf0; return f64x4{(_b ? tzpl_buf_linear(_b->data[0], _b->length, f64(((*(f64x4*)(&l_voice_v146[(i) - o_v146]) + v140))[0])) : 0.0), (_b ? tzpl_buf_linear(_b->data[0], _b->length, f64(((*(f64x4*)(&l_voice_v146[(i) - o_v146]) + v140))[1])) : 0.0), (_b ? tzpl_buf_linear(_b->data[0], _b->length, f64(((*(f64x4*)(&l_voice_v146[(i) - o_v146]) + v140))[2])) : 0.0), (_b ? tzpl_buf_linear(_b->data[0], _b->length, f64(((*(f64x4*)(&l_voice_v146[(i) - o_v146]) + v140))[3])) : 0.0)}; }(); // 56 FanOut
				f32x4 v160 = convert<f32>((v148 + (*(f64x4*)(&l_voice_v138[(i) - o_v138]) * ([&]() -> f64x4 { auto _b = p->buf0; return f64x4{(_b ? tzpl_buf_linear(_b->data[0], _b->length, f64(((*(f64x4*)(&l_voice_v154[(i) - o_v154]) + v140))[0])) : 0.0), (_b ? tzpl_buf_linear(_b->data[0], _b->length, f64(((*(f64x4*)(&l_voice_v154[(i) - o_v154]) + v140))[1])) : 0.0), (_b ? tzpl_buf_linear(_b->data[0], _b->length, f64(((*(f64x4*)(&l_voice_v154[(i) - o_v154]) + v140))[2])) : 0.0), (_b ? tzpl_buf_linear(_b->data[0], _b->length, f64(((*(f64x4*)(&l_voice_v154[(i) - o_v154]) + v140))[3])) : 0.0)}; }() - v148)))); // 60 FanOut
				f32x4 v193 = ((((v173 * (f32x4)(0.5f)) * v185) * v160) + *(f32x4*)(&l_voice_d5[(i) - o_d5])); // 61 FanOut
				*(f32x4*)(&l_voice_d5[(i) - o_d5]) = ((((v173 * v185) * v160) - ((((f32x4)(-2.0f) * v168) * v185) * v193)) + *(f32x4*)(&l_voice_d6[(i) - o_d6])); // 62 DelayWrite
				*(f32x4*)(&l_voice_d6[(i) - o_d6]) = ((((v173 * (f32x4)(0.5f)) * v185) * v160) - ((((f32x4)(1.0f) - v171) * v185) * v193)); // 63 DelayWrite
				f32x4 v207 = (((v193 * v51) * *(f32x4*)(&l_voice_v11[(i) - o_v11])) * (f32x4)(0.35f)); // 65 Temp
				*(f32x4*)(&v209[i]) = live_peak(vtrack, &vlive[i], &vpeak[i], v207);
			}


		}
		std::memcpy(&p->voice_v12[o_v12], l_voice_v12, sizeof l_voice_v12);
		std::memcpy(&p->voice_v34[o_v34], l_voice_v34, sizeof l_voice_v34);
		std::memcpy(&p->voice_v42[o_v42], l_voice_v42, sizeof l_voice_v42);
		std::memcpy(&p->voice_v74[o_v74], l_voice_v74, sizeof l_voice_v74);
		std::memcpy(&p->voice_v82[o_v82], l_voice_v82, sizeof l_voice_v82);
		std::memcpy(&p->voice_v26[o_v26], l_voice_v26, sizeof l_voice_v26);
		std::memcpy(&p->voice_v13[o_v13], l_voice_v13, sizeof l_voice_v13);
		std::memcpy(&p->voice_v30[o_v30], l_voice_v30, sizeof l_voice_v30);
		std::memcpy(&p->voice_v70[o_v70], l_voice_v70, sizeof l_voice_v70);
		std::memcpy(&p->voice_v18[o_v18], l_voice_v18, sizeof l_voice_v18);
		std::memcpy(&p->voice_v24[o_v24], l_voice_v24, sizeof l_voice_v24);
		std::memcpy(&p->voice_v58[o_v58], l_voice_v58, sizeof l_voice_v58);
		std::memcpy(&p->voice_v64[o_v64], l_voice_v64, sizeof l_voice_v64);
		std::memcpy(&p->voice_v10[o_v10], l_voice_v10, sizeof l_voice_v10);
		std::memcpy(&p->voice_v106[o_v106], l_voice_v106, sizeof l_voice_v106);
		std::memcpy(&p->voice_v105[o_v105], l_voice_v105, sizeof l_voice_v105);
		std::memcpy(&p->voice_v126[o_v126], l_voice_v126, sizeof l_voice_v126);
		std::memcpy(&p->voice_v114[o_v114], l_voice_v114, sizeof l_voice_v114);
		std::memcpy(&p->voice_v127[o_v127], l_voice_v127, sizeof l_voice_v127);
		std::memcpy(&p->voice_v146[o_v146], l_voice_v146, sizeof l_voice_v146);
		std::memcpy(&p->voice_v132[o_v132], l_voice_v132, sizeof l_voice_v132);
		std::memcpy(&p->voice_v138[o_v138], l_voice_v138, sizeof l_voice_v138);
		std::memcpy(&p->voice_v154[o_v154], l_voice_v154, sizeof l_voice_v154);
		std::memcpy(&p->voice_v11[o_v11], l_voice_v11, sizeof l_voice_v11);
		std::memcpy(&p->voice_d0[o_d0], l_voice_d0, sizeof l_voice_d0);
		std::memcpy(&p->voice_d1[o_d1], l_voice_d1, sizeof l_voice_d1);
		std::memcpy(&p->voice_d2[o_d2], l_voice_d2, sizeof l_voice_d2);
		std::memcpy(&p->voice_d3[o_d3], l_voice_d3, sizeof l_voice_d3);
		std::memcpy(&p->voice_d4[o_d4], l_voice_d4, sizeof l_voice_d4);
		std::memcpy(&p->voice_v165[o_v165], l_voice_v165, sizeof l_voice_v165);
		std::memcpy(&p->voice_v98[o_v98], l_voice_v98, sizeof l_voice_v98);
		std::memcpy(&p->voice_d5[o_d5], l_voice_d5, sizeof l_voice_d5);
		std::memcpy(&p->voice_d6[o_d6], l_voice_d6, sizeof l_voice_d6);
	}
	}
	{
	f32* __restrict r_out0 = (f32*)p->outs[0].chans[0];
	f32* __restrict r_v209 = p->bt209;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* out0 = r_out0 + (bi) * 1;
		f32* v209 = r_v209 + (bi) * 8;

		// LOOP 22 [21] Audio 1
		f32 v211 = reduce_rows<8, 1>(0, v209, [](f32 z, f32 x){ return (z + x); }); // 68 SeparateLoop
		out0[0] = v211; // 69 Sink outlet

	}
	}
	// idle voices: the gate is off, and the voice is done or has been silent long enough
	for (int v = 0; v < 8; ++v) {
		if (!vgoff[v]) {
			if (p->vidle[v]) p->pg_vforce[v] = 1;
			p->vidle[v] = 0; p->vsilent[v] = 0;
			continue;
		}
		if (p->vidle[v]) continue;
		f32 pk = 0.0f;
		for (int c = 0; c < 1; ++c) pk = std::max(pk, vpeak[v * 1 + c]);
		if (pk < 1e-6f) {
			p->vsilent[v] += n;
			if (p->vsilent[v] >= (i64)(0.2 * p->fs)) p->vidle[v] = 1;
		} else {
			p->vsilent[v] = 0;
		}
	}
	u_wtLead_v0_scatter(p, off, n);
	p->pg_first = 0;
	memset(p->pg_vforce, 0, sizeof(p->pg_vforce));
}

tzpl_SErr u_wtLead_v0_resetVoice(u_wtLead_v0* p, i32 vi, i32 off) {
	if (vi < 0 || vi >= 8) return tzpl_errNoteNotFound;
	u_wtLead_v0_gather(p, off, 1);
	f32* in0 = (f32*)p->ins[0].chans[0] + off;
	f32* in1 = (f32*)p->ins[1].chans[0] + off;
	f32* in2 = (f32*)p->ins[2].chans[0] + off;
	f32* in3 = (f32*)p->ins[3].chans[0] + off;
	f32* in4 = (f32*)p->ins[4].chans[0] + off;
	f32* in5 = (f32*)p->ins[5].chans[0] + off;
	f32* in6 = (f32*)p->ins[6].chans[0] + off;
	f32* in7 = (f32*)p->ins[7].chans[0] + off;
	f32* in8 = (f32*)p->ins[8].chans[0] + off;
	f32* in9 = (f32*)p->ins[9].chans[0] + off;
	f32* in10 = p->bin10 + off * 24;
	p->pg_vforce[vi] = 1;
	p->vidle[vi] = 0; p->vsilent[vi] = 0; p->vdone[vi] = 0.0f;
	p->voice_v12[vi] = 0;
	p->voice_v34[vi] = 0;
	p->voice_v42[vi] = 0;
	p->voice_v74[vi] = 0;
	p->voice_v82[vi] = 0;
	p->voice_v26[vi] = 0;
	p->voice_v30[vi] = 0;
	p->voice_v70[vi] = 0;
	p->voice_v18[vi] = 0;
	p->voice_v24[vi] = 0;
	p->voice_v58[vi] = 0;
	p->voice_v64[vi] = 0;
	p->voice_v10[vi] = 0;
	p->voice_v106[vi] = 0;
	p->voice_v126[vi] = 0;
	p->voice_v127[vi] = 0;
	p->voice_v146[vi] = 0;
	p->voice_v132[vi] = 0;
	p->voice_v138[vi] = 0;
	p->voice_v154[vi] = 0;
	p->voice_v11[vi] = 0;
	p->voice_d0[vi] = 0;
	p->voice_d1[vi] = 0;
	p->voice_d2[vi] = 0;
	p->voice_d3[vi] = 0;
	p->voice_d4[vi] = 0.0f;
	p->voice_d5[vi] = 0;
	p->voice_d6[vi] = 0;
	return tzpl_errNone;
}

tzpl_Buffer* u_wtLead_v0_swapBuffer(u_wtLead_v0* p, i64 bufID, tzpl_Buffer* newBuf) {
	tzpl_Buffer* old = nullptr;
	switch (bufID) {
		case 0: old = p->buf0; p->buf0 = newBuf; break;
	}
	return old;
}

tzpl_SynthFuns u_wtLead_v0_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_wtLead_v0_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_wtLead_v0_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_wtLead_v0_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_wtLead_v0_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_wtLead_v0_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_wtLead_v0_process,
	.resetVoice = (tzpl_SErr (*)(tzpl_SynthData*, int32_t, int32_t))u_wtLead_v0_resetVoice,
	.swapBuffer = (tzpl_Buffer* (*)(tzpl_SynthData*, int64_t, tzpl_Buffer*))u_wtLead_v0_swapBuffer,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_wtLead_v0";
	def.funs = u_wtLead_v0_funs;
	def.num_ins = 11;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"attack", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.001, 2.0, 0.005, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"decay", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 4.0, 0.2, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"sustain", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.7, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"release", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 8.0, 0.3, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"cutoff", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {40.0, 12000.0, 800.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"envOct", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 8.0, 3.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"res", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.05, 2.0, 0.6, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"fattack", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.001, 2.0, 0.01, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"fdecay", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 4.0, 0.25, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"fsustain", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.3, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"notes", {{{1, 1, 8, 3}, 2}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	def.voiced = 1;
	def.maxVoices = 8;
	static const float noteDefaults[] = {0.0f, 440.0f, 0.5f};
	def.noteDefaults = noteDefaults;
	return def;
}


tzpl_BufferDefList loadBufferDefs() {
	tzpl_BufferDefList list;
	list.num_buffers = 1;
	list.buffers = (tzpl_BufferDef*)calloc(list.num_buffers, sizeof(tzpl_BufferDef));
	list.buffers[0] = {"buf0", {{{1, 1, 1, 1}, 1}, tzpl_kF64, tzpl_constRate}, 0};
	return list;
}


tzpl_TagList loadTags() {
	static const char* tags[] = {"note"};
	tzpl_TagList list;
	list.num_tags = 1;
	list.tags = tags;
	return list;
}


tzpl_NoteParamDefList loadNoteParamDefs() {
	static const tzpl_NoteParamDef params[] = {
		{"gate", 0, 1, {0.0, 1.0, 0.0, 0.0, tzpl_cwLinear, tzpl_ckContinuous}, 0},
		{"freq", 1, 1, {20.0, 12000.0, 440.0, 0.0, (tzpl_ControlWarp)2, tzpl_ckContinuous}, 0},
		{"amp", 2, 1, {0.0, 1.0, 0.5, 0.0, (tzpl_ControlWarp)1, tzpl_ckContinuous}, 0},
	};
	tzpl_NoteParamDefList list = {3, params};
	return list;
}




} // namespace tzplv_u_wtLead_0

// ---- the general body: any other arguments
namespace tzplv_u_wtLead_g {


using namespace synthdef;
using namespace simd;

extern tzpl_SynthFuns u_wtLead_g_funs;

typedef struct u_wtLead_g {
	tzpl_SynthFuns funs;
	struct tzpl_Engine* engine;
	struct tzpl_Node* node;
	int32_t num_ins;
	int32_t num_outs;
	int32_t maxBlock;
	tzpl_InPort* ins;
	tzpl_OutPort* outs;
	double fs, sd; // sample rate, sample dur

	i32 nv, nvp; // voices: the host's, and rounded up to 4

	// ports: block buffers (maxBlock rows, interleaved)
	f32* bin10;

	// block buffers (maxBlock rows)
	f32* bt209;

	f32 (*voice_v12);
	f32 (*voice_v34);
	f32 (*voice_v42);
	f32 (*voice_v74);
	f32 (*voice_v82);
	f32 (*voice_v13);
	f64 (*voice_v105);
	f32 (*voice_v165);
	f32 (*voice_v98);
	f32 (*voice_v114);
	f32 (*voice_v26);
	f32 (*voice_v30);
	f32 (*voice_v70);
	f32 (*voice_v18);
	f32 (*voice_v24);
	f32 (*voice_v58);
	f32 (*voice_v64);
	f32 (*voice_v10);
	f64 (*voice_v106);
	f64 (*voice_v126);
	f64 (*voice_v127);
	f64 (*voice_v146);
	f64 (*voice_v132);
	f64 (*voice_v138);
	f64 (*voice_v154);
	f32 (*voice_v11);
	// per-voice delays (SoA)
	f32 (*voice_d0);
	i32 (*voice_d1);
	f32 (*voice_d2);
	i32 (*voice_d3);
	f64 (*voice_d4);
	f32 (*voice_d5);
	f32 (*voice_d6);

	u64 (*voice_d0_mask);
	u64 (*voice_d1_mask);
	u64 (*voice_d2_mask);
	u64 (*voice_d3_mask);
	u64 (*voice_d4_mask);
	u64 (*voice_d5_mask);
	u64 (*voice_d6_mask);

	// idle voices: skipped until their next note
	u8 (*vidle);
	i64 (*vsilent);
	f32 (*vdone);

	tzpl_Buffer* buf0;
	// parameter groups: cached source versions
	u32 pgv2[1];
	u32 pgv3[1];
	u32 pgv0[1];
	u32 pgv1[1];
	u32 pgv9[1];
	u32 pgv7[1];
	u32 pgv8[1];
	u32 pgv4[1];
	u32 pgv5[1];
	u32 pgv6[1];
	u32 (*pgv10);
	u8 pg_first;
	u8 (*pg_vforce);

	// scratch: per-voice arrays local to a function
	u8* s_vidle;
	f32* s_vlive;
	u8* s_vgoff;
	f32* s_vpeak;
	u8* s_pgd10;
	u8* s_pg0;
	u8* s_pg3;
	u8* s_pg5;
	u8* s_pg7;
	u8* s_pg10;
	u8* s_pg12;
	u8* s_pg13;
	u8* s_pg17;

	// sizes that depend on the arguments, and each rounded up to 4
	i32 nd0, nd0p; // 3*voices
	i32 nd1, nd1p; // voices

} u_wtLead_g;

static void u_wtLead_g_release(u_wtLead_g* p) {
	free(p->bin10);
	free(p->bt209);
	free(p->voice_v12);
	free(p->voice_v34);
	free(p->voice_v42);
	free(p->voice_v74);
	free(p->voice_v82);
	free(p->voice_v13);
	free(p->voice_v105);
	free(p->voice_v165);
	free(p->voice_v98);
	free(p->voice_v114);
	free(p->voice_v26);
	free(p->voice_v30);
	free(p->voice_v70);
	free(p->voice_v18);
	free(p->voice_v24);
	free(p->voice_v58);
	free(p->voice_v64);
	free(p->voice_v10);
	free(p->voice_v106);
	free(p->voice_v126);
	free(p->voice_v127);
	free(p->voice_v146);
	free(p->voice_v132);
	free(p->voice_v138);
	free(p->voice_v154);
	free(p->voice_v11);
	free(p->voice_d0);
	free(p->voice_d0_mask);
	free(p->voice_d1);
	free(p->voice_d1_mask);
	free(p->voice_d2);
	free(p->voice_d2_mask);
	free(p->voice_d3);
	free(p->voice_d3_mask);
	free(p->voice_d4);
	free(p->voice_d4_mask);
	free(p->voice_d5);
	free(p->voice_d5_mask);
	free(p->voice_d6);
	free(p->voice_d6_mask);
	free(p->vidle);
	free(p->vsilent);
	free(p->vdone);
	free(p->pgv10);
	free(p->pg_vforce);
	free(p->s_vidle);
	free(p->s_vlive);
	free(p->s_vgoff);
	free(p->s_vpeak);
	free(p->s_pgd10);
	free(p->s_pg0);
	free(p->s_pg3);
	free(p->s_pg5);
	free(p->s_pg7);
	free(p->s_pg10);
	free(p->s_pg12);
	free(p->s_pg13);
	free(p->s_pg17);
	free(p);
}

u_wtLead_g* u_wtLead_g_allocArgs(int32_t maxBlock, const int64_t* a) {
	u_wtLead_g* p = (u_wtLead_g*)calloc(1, sizeof(u_wtLead_g));
	if (!p) return nullptr;
	p->funs = u_wtLead_g_funs;
	p->nd0 = (i32)(3 * a[0]); p->nd0p = (p->nd0 + 3) & ~3; // 3*voices
	p->nd1 = (i32)(a[0]); p->nd1p = (p->nd1 + 3) & ~3; // voices
	p->nv = (i32)(a[0]); p->nvp = (p->nv + 3) & ~3; // voices: voices
	if (maxBlock < 1) maxBlock = 1;
	bool ok = true;
	ok &= (p->bin10 = (f32*)calloc((size_t)maxBlock * (p->nvp * 3), sizeof(f32))) != nullptr;
	ok &= (p->bt209 = (f32*)calloc((size_t)maxBlock * (p->nvp * 1), sizeof(f32))) != nullptr;
	ok &= (p->voice_v12 = (decltype(p->voice_v12))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v12))) != nullptr;
	ok &= (p->voice_v34 = (decltype(p->voice_v34))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v34))) != nullptr;
	ok &= (p->voice_v42 = (decltype(p->voice_v42))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v42))) != nullptr;
	ok &= (p->voice_v74 = (decltype(p->voice_v74))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v74))) != nullptr;
	ok &= (p->voice_v82 = (decltype(p->voice_v82))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v82))) != nullptr;
	ok &= (p->voice_v13 = (decltype(p->voice_v13))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v13))) != nullptr;
	ok &= (p->voice_v105 = (decltype(p->voice_v105))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v105))) != nullptr;
	ok &= (p->voice_v165 = (decltype(p->voice_v165))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v165))) != nullptr;
	ok &= (p->voice_v98 = (decltype(p->voice_v98))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v98))) != nullptr;
	ok &= (p->voice_v114 = (decltype(p->voice_v114))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v114))) != nullptr;
	ok &= (p->voice_v26 = (decltype(p->voice_v26))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v26))) != nullptr;
	ok &= (p->voice_v30 = (decltype(p->voice_v30))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v30))) != nullptr;
	ok &= (p->voice_v70 = (decltype(p->voice_v70))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v70))) != nullptr;
	ok &= (p->voice_v18 = (decltype(p->voice_v18))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v18))) != nullptr;
	ok &= (p->voice_v24 = (decltype(p->voice_v24))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v24))) != nullptr;
	ok &= (p->voice_v58 = (decltype(p->voice_v58))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v58))) != nullptr;
	ok &= (p->voice_v64 = (decltype(p->voice_v64))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v64))) != nullptr;
	ok &= (p->voice_v10 = (decltype(p->voice_v10))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v10))) != nullptr;
	ok &= (p->voice_v106 = (decltype(p->voice_v106))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v106))) != nullptr;
	ok &= (p->voice_v126 = (decltype(p->voice_v126))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v126))) != nullptr;
	ok &= (p->voice_v127 = (decltype(p->voice_v127))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v127))) != nullptr;
	ok &= (p->voice_v146 = (decltype(p->voice_v146))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v146))) != nullptr;
	ok &= (p->voice_v132 = (decltype(p->voice_v132))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v132))) != nullptr;
	ok &= (p->voice_v138 = (decltype(p->voice_v138))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v138))) != nullptr;
	ok &= (p->voice_v154 = (decltype(p->voice_v154))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v154))) != nullptr;
	ok &= (p->voice_v11 = (decltype(p->voice_v11))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_v11))) != nullptr;
	ok &= (p->voice_d0 = (decltype(p->voice_d0))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_d0))) != nullptr;
	ok &= (p->voice_d0_mask = (decltype(p->voice_d0_mask))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_d0_mask))) != nullptr;
	ok &= (p->voice_d1 = (decltype(p->voice_d1))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_d1))) != nullptr;
	ok &= (p->voice_d1_mask = (decltype(p->voice_d1_mask))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_d1_mask))) != nullptr;
	ok &= (p->voice_d2 = (decltype(p->voice_d2))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_d2))) != nullptr;
	ok &= (p->voice_d2_mask = (decltype(p->voice_d2_mask))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_d2_mask))) != nullptr;
	ok &= (p->voice_d3 = (decltype(p->voice_d3))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_d3))) != nullptr;
	ok &= (p->voice_d3_mask = (decltype(p->voice_d3_mask))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_d3_mask))) != nullptr;
	ok &= (p->voice_d4 = (decltype(p->voice_d4))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_d4))) != nullptr;
	ok &= (p->voice_d4_mask = (decltype(p->voice_d4_mask))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_d4_mask))) != nullptr;
	ok &= (p->voice_d5 = (decltype(p->voice_d5))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_d5))) != nullptr;
	ok &= (p->voice_d5_mask = (decltype(p->voice_d5_mask))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_d5_mask))) != nullptr;
	ok &= (p->voice_d6 = (decltype(p->voice_d6))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_d6))) != nullptr;
	ok &= (p->voice_d6_mask = (decltype(p->voice_d6_mask))voice_calloc((size_t)p->nvp * 1, sizeof(*p->voice_d6_mask))) != nullptr;
	ok &= (p->vidle = (decltype(p->vidle))voice_calloc((size_t)p->nvp * 1, sizeof(*p->vidle))) != nullptr;
	ok &= (p->vsilent = (decltype(p->vsilent))voice_calloc((size_t)p->nvp * 1, sizeof(*p->vsilent))) != nullptr;
	ok &= (p->vdone = (decltype(p->vdone))voice_calloc((size_t)p->nvp * 1, sizeof(*p->vdone))) != nullptr;
	ok &= (p->pgv10 = (decltype(p->pgv10))voice_calloc((size_t)p->nvp * 3, sizeof(*p->pgv10))) != nullptr;
	ok &= (p->pg_vforce = (decltype(p->pg_vforce))voice_calloc((size_t)p->nvp * 1, sizeof(*p->pg_vforce))) != nullptr;
	ok &= (p->s_vidle = (decltype(p->s_vidle))voice_calloc((size_t)p->nvp * 1, sizeof(*p->s_vidle))) != nullptr;
	ok &= (p->s_vlive = (decltype(p->s_vlive))voice_calloc((size_t)p->nvp * 1, sizeof(*p->s_vlive))) != nullptr;
	ok &= (p->s_vgoff = (decltype(p->s_vgoff))voice_calloc((size_t)p->nvp * 1, sizeof(*p->s_vgoff))) != nullptr;
	ok &= (p->s_vpeak = (decltype(p->s_vpeak))voice_calloc((size_t)p->nvp * 1, sizeof(*p->s_vpeak))) != nullptr;
	ok &= (p->s_pgd10 = (decltype(p->s_pgd10))voice_calloc((size_t)p->nvp * 3, sizeof(*p->s_pgd10))) != nullptr;
	ok &= (p->s_pg0 = (decltype(p->s_pg0))voice_calloc((size_t)p->nvp * 1, sizeof(*p->s_pg0))) != nullptr;
	ok &= (p->s_pg3 = (decltype(p->s_pg3))voice_calloc((size_t)p->nvp * 1, sizeof(*p->s_pg3))) != nullptr;
	ok &= (p->s_pg5 = (decltype(p->s_pg5))voice_calloc((size_t)p->nvp * 1, sizeof(*p->s_pg5))) != nullptr;
	ok &= (p->s_pg7 = (decltype(p->s_pg7))voice_calloc((size_t)p->nvp * 1, sizeof(*p->s_pg7))) != nullptr;
	ok &= (p->s_pg10 = (decltype(p->s_pg10))voice_calloc((size_t)p->nvp * 1, sizeof(*p->s_pg10))) != nullptr;
	ok &= (p->s_pg12 = (decltype(p->s_pg12))voice_calloc((size_t)p->nvp * 1, sizeof(*p->s_pg12))) != nullptr;
	ok &= (p->s_pg13 = (decltype(p->s_pg13))voice_calloc((size_t)p->nvp * 1, sizeof(*p->s_pg13))) != nullptr;
	ok &= (p->s_pg17 = (decltype(p->s_pg17))voice_calloc((size_t)p->nvp * 1, sizeof(*p->s_pg17))) != nullptr;
	if (!ok) { u_wtLead_g_release(p); return nullptr; }
	// the padding voices are idle for good
	for (int v = p->nv; v < p->nvp; ++v) p->vidle[v] = 1;
	return p;
}

u_wtLead_g* u_wtLead_g_alloc(int32_t maxBlock) {
	const int64_t a[1] = {8};
	return u_wtLead_g_allocArgs(maxBlock, a);
}

tzpl_SErr u_wtLead_g_free(u_wtLead_g* p) {
	tzpl_SErr u_wtLead_g_uninit(u_wtLead_g* p);
	u_wtLead_g_uninit(p);
	u_wtLead_g_release(p);
	return tzpl_errNone;
}

static inline void u_wtLead_g_gather(u_wtLead_g* p, i32 from, i32 count) {
	tzpl::dsp::portToBlock((f32* const*)p->ins[10].chans, p->nd0, (p->nvp * 3), from, count, p->bin10);
}

static inline void u_wtLead_g_scatter(u_wtLead_g* p, i32 from, i32 count) {
}

tzpl_SErr u_wtLead_g_init(u_wtLead_g* p) {
	f64 fs = p->fs;
	p->sd = 1./fs;
	static f32 z0[1] = {}; f32* in0 = z0; (void)in0;
	static f32 z1[1] = {}; f32* in1 = z1; (void)in1;
	static f32 z2[1] = {}; f32* in2 = z2; (void)in2;
	static f32 z3[1] = {}; f32* in3 = z3; (void)in3;
	static f32 z4[1] = {}; f32* in4 = z4; (void)in4;
	static f32 z5[1] = {}; f32* in5 = z5; (void)in5;
	static f32 z6[1] = {}; f32* in6 = z6; (void)in6;
	static f32 z7[1] = {}; f32* in7 = z7; (void)in7;
	static f32 z8[1] = {}; f32* in8 = z8; (void)in8;
	static f32 z9[1] = {}; f32* in9 = z9; (void)in9;
	f32* in10 = p->bin10; (void)in10;

	// LOOP  4 [] Init 1
	// SIMD 4x (flat voice)
	for (usize i = 0; i < p->nvp; i += 4) {
		*(f32x4*)(&p->voice_v13[i]) = (f32x4)((f32)(p->fs)); // 10 Rate
		f32x4 v104 = (f32x4)((f32)(p->sd)); // 36 FanOut
		*(f64x4*)(&p->voice_v105[i]) = convert<f64>(v104); // 37 Rate
		*(f32x4*)(&p->voice_v165[i]) = ((f32x4)(6.2831855f) * v104); // 41 Rate
		*(f32x4*)(&p->voice_v98[i]) = ((f32x4)(0.45f) * *(f32x4*)(&p->voice_v13[i])); // 44 Rate
		*(f32x4*)(&p->voice_v114[i]) = (*(f32x4*)(&p->voice_v13[i]) * (f32x4)(0.5f)); // 51 Rate
	}

	for (int i = 0; i < p->nvp; ++i) p->voice_d4[i] = 0.0f;
	p->buf0 = nullptr;
	memset(p->pgv2, 0xff, sizeof(p->pgv2));
	memset(p->pgv3, 0xff, sizeof(p->pgv3));
	memset(p->pgv0, 0xff, sizeof(p->pgv0));
	memset(p->pgv1, 0xff, sizeof(p->pgv1));
	memset(p->pgv9, 0xff, sizeof(p->pgv9));
	memset(p->pgv7, 0xff, sizeof(p->pgv7));
	memset(p->pgv8, 0xff, sizeof(p->pgv8));
	memset(p->pgv4, 0xff, sizeof(p->pgv4));
	memset(p->pgv5, 0xff, sizeof(p->pgv5));
	memset(p->pgv6, 0xff, sizeof(p->pgv6));
	memset(p->pgv10, 0xff, sizeof(u32) * (size_t)p->nvp * 3);
	p->pg_first = 1;
	memset(p->pg_vforce, 1, (size_t)p->nvp);
	return tzpl_errNone;
}

tzpl_SErr u_wtLead_g_uninit(u_wtLead_g* p) {
	return tzpl_errNone;
}

tzpl_SErr u_wtLead_g_reset(u_wtLead_g* p) {
	tzpl_Buffer* save_buf0 = p->buf0;
	u_wtLead_g_uninit(p);
	u_wtLead_g_init(p);
	p->buf0 = save_buf0;
	return tzpl_errNone;
}

static inline void u_wtLead_g_processVoices(u_wtLead_g* p, i32 off, i32 n, const i32 h_nv, const i32 h_nvp,
		decltype(u_wtLead_g::voice_v105) const h_voice_v105,
		decltype(u_wtLead_g::voice_v165) const h_voice_v165,
		decltype(u_wtLead_g::voice_v114) const h_voice_v114,
		decltype(u_wtLead_g::voice_v106) const h_voice_v106,
		decltype(u_wtLead_g::voice_v126) const h_voice_v126,
		decltype(u_wtLead_g::voice_v127) const h_voice_v127,
		decltype(u_wtLead_g::voice_v146) const h_voice_v146,
		decltype(u_wtLead_g::voice_v132) const h_voice_v132,
		decltype(u_wtLead_g::voice_v138) const h_voice_v138,
		decltype(u_wtLead_g::voice_v154) const h_voice_v154,
		decltype(u_wtLead_g::voice_v12) const h_voice_v12,
		decltype(u_wtLead_g::voice_v34) const h_voice_v34,
		decltype(u_wtLead_g::voice_v42) const h_voice_v42,
		decltype(u_wtLead_g::voice_v74) const h_voice_v74,
		decltype(u_wtLead_g::voice_v82) const h_voice_v82,
		decltype(u_wtLead_g::voice_v13) const h_voice_v13,
		decltype(u_wtLead_g::voice_v98) const h_voice_v98,
		decltype(u_wtLead_g::voice_v26) const h_voice_v26,
		decltype(u_wtLead_g::voice_v30) const h_voice_v30,
		decltype(u_wtLead_g::voice_v70) const h_voice_v70,
		decltype(u_wtLead_g::voice_v18) const h_voice_v18,
		decltype(u_wtLead_g::voice_v24) const h_voice_v24,
		decltype(u_wtLead_g::voice_v58) const h_voice_v58,
		decltype(u_wtLead_g::voice_v64) const h_voice_v64,
		decltype(u_wtLead_g::voice_v10) const h_voice_v10,
		decltype(u_wtLead_g::voice_v11) const h_voice_v11,
		decltype(u_wtLead_g::pg_vforce) const h_pg_vforce,
		decltype(u_wtLead_g::voice_d0) const h_voice_d0,
		decltype(u_wtLead_g::voice_d1) const h_voice_d1,
		decltype(u_wtLead_g::voice_d2) const h_voice_d2,
		decltype(u_wtLead_g::voice_d3) const h_voice_d3,
		decltype(u_wtLead_g::voice_d4) const h_voice_d4,
		decltype(u_wtLead_g::voice_d5) const h_voice_d5,
		decltype(u_wtLead_g::voice_d6) const h_voice_d6,
		decltype(u_wtLead_g::vsilent) const h_vsilent,
		decltype(u_wtLead_g::s_vidle) const h_s_vidle,
		decltype(u_wtLead_g::s_vlive) const h_s_vlive,
		decltype(u_wtLead_g::s_vgoff) const h_s_vgoff,
		decltype(u_wtLead_g::s_vpeak) const h_s_vpeak,
		decltype(u_wtLead_g::s_pgd10) const h_s_pgd10,
		decltype(u_wtLead_g::s_pg10) const h_s_pg10,
		decltype(u_wtLead_g::s_pg12) const h_s_pg12,
		decltype(u_wtLead_g::s_pg13) const h_s_pg13,
		decltype(u_wtLead_g::s_pg17) const h_s_pg17,
		decltype(u_wtLead_g::vidle) const h_vidle,
		decltype(u_wtLead_g::pgv10) const h_pgv10,
		decltype(u_wtLead_g::s_pg0) const h_s_pg0,
		decltype(u_wtLead_g::s_pg3) const h_s_pg3,
		decltype(u_wtLead_g::s_pg5) const h_s_pg5,
		decltype(u_wtLead_g::s_pg7) const h_s_pg7) {
	(void)h_nv; (void)h_nvp;
	const i32 mb = p->maxBlock; (void)mb;
	// idle voices (copied: resetVoice runs between calls)
	u8* vidle = h_s_vidle;
	std::memcpy(vidle, h_vidle, (size_t)h_nvp);
	f32* vlive = h_s_vlive;
	for (int k = 0; k < h_nvp * 1; ++k) vlive[k] = vidle[k / 1] ? 0.0f : 1.0f;
	u8* vgoff = h_s_vgoff;
	for (int v = 0; v < h_nv; ++v) vgoff[v] = p->ins[10].isConst[v * 3] && ((const f32*)p->ins[10].chans[v * 3])[off + n - 1] <= 0.0f;
	bool vtrack = false;
	for (int v = 0; v < h_nv; ++v) vtrack |= vgoff[v] && !vidle[v];
	f32* vpeak = h_s_vpeak; std::memset(vpeak, 0, sizeof(f32) * (size_t)h_nvp * 1);
	// parameter groups: 0 cached, 1 compute once, 2 every sample
	u8 pgd2 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[2].isConst[c];
		u32 v = p->ins[2].version[c];
		u8 d = !k ? 2 : (v != p->pgv2[c] ? 1 : 0);
		if (d > pgd2) pgd2 = d;
		p->pgv2[c] = k ? v : 0xffffffffu;
	}
	u8 pgd3 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[3].isConst[c];
		u32 v = p->ins[3].version[c];
		u8 d = !k ? 2 : (v != p->pgv3[c] ? 1 : 0);
		if (d > pgd3) pgd3 = d;
		p->pgv3[c] = k ? v : 0xffffffffu;
	}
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
	u8 pgd9 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[9].isConst[c];
		u32 v = p->ins[9].version[c];
		u8 d = !k ? 2 : (v != p->pgv9[c] ? 1 : 0);
		if (d > pgd9) pgd9 = d;
		p->pgv9[c] = k ? v : 0xffffffffu;
	}
	u8 pgd7 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[7].isConst[c];
		u32 v = p->ins[7].version[c];
		u8 d = !k ? 2 : (v != p->pgv7[c] ? 1 : 0);
		if (d > pgd7) pgd7 = d;
		p->pgv7[c] = k ? v : 0xffffffffu;
	}
	u8 pgd8 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[8].isConst[c];
		u32 v = p->ins[8].version[c];
		u8 d = !k ? 2 : (v != p->pgv8[c] ? 1 : 0);
		if (d > pgd8) pgd8 = d;
		p->pgv8[c] = k ? v : 0xffffffffu;
	}
	u8 pgd4 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[4].isConst[c];
		u32 v = p->ins[4].version[c];
		u8 d = !k ? 2 : (v != p->pgv4[c] ? 1 : 0);
		if (d > pgd4) pgd4 = d;
		p->pgv4[c] = k ? v : 0xffffffffu;
	}
	u8 pgd5 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[5].isConst[c];
		u32 v = p->ins[5].version[c];
		u8 d = !k ? 2 : (v != p->pgv5[c] ? 1 : 0);
		if (d > pgd5) pgd5 = d;
		p->pgv5[c] = k ? v : 0xffffffffu;
	}
	u8 pgd6 = 0;
	for (int c = 0; c < 1; ++c) {
		bool k = p->ins[6].isConst[c];
		u32 v = p->ins[6].version[c];
		u8 d = !k ? 2 : (v != p->pgv6[c] ? 1 : 0);
		if (d > pgd6) pgd6 = d;
		p->pgv6[c] = k ? v : 0xffffffffu;
	}
	u8* pgd10 = h_s_pgd10;
	u8 pgd10_any = 0;
	for (int c = 0; c < h_nv * 3; ++c) {
		bool k = p->ins[10].isConst[c];
		u32 v = p->ins[10].version[c];
		u8 d = !k ? 2 : (v != h_pgv10[c] ? 1 : 0);
		pgd10[c] = d;
		if (d > pgd10_any) pgd10_any = d;
		h_pgv10[c] = k ? v : 0xffffffffu;
	}
	u8* pg0 = h_s_pg0;
	u8 pg0_any = 0;
	for (int v = 0; v < h_nvp; ++v) {
		u8 m = std::max<u8>({p->pg_first, h_pg_vforce[v]});
		m = std::max(m, pgd10[v * 3 + 0]);
		pg0[v] = m;
		if (m > pg0_any) pg0_any = m;
	}
	u8 pg1 = std::max<u8>({p->pg_first, pgd2});
	u8 pg2 = std::max<u8>({p->pg_first, pgd3});
	u8* pg3 = h_s_pg3;
	u8 pg3_any = 0;
	for (int v = 0; v < h_nvp; ++v) {
		u8 m = std::max<u8>({p->pg_first, pgd3, h_pg_vforce[v]});
		pg3[v] = m;
		if (m > pg3_any) pg3_any = m;
	}
	u8 pg4 = std::max<u8>({p->pg_first, pgd0});
	u8* pg5 = h_s_pg5;
	u8 pg5_any = 0;
	for (int v = 0; v < h_nvp; ++v) {
		u8 m = std::max<u8>({p->pg_first, pgd0, h_pg_vforce[v]});
		pg5[v] = m;
		if (m > pg5_any) pg5_any = m;
	}
	u8 pg6 = std::max<u8>({p->pg_first, pgd1});
	u8* pg7 = h_s_pg7;
	u8 pg7_any = 0;
	for (int v = 0; v < h_nvp; ++v) {
		u8 m = std::max<u8>({p->pg_first, pgd1, h_pg_vforce[v]});
		pg7[v] = m;
		if (m > pg7_any) pg7_any = m;
	}
	u8 pg8 = std::max<u8>({p->pg_first, pgd9});
	u8 pg9 = std::max<u8>({p->pg_first, pgd7});
	u8* pg10 = h_s_pg10;
	u8 pg10_any = 0;
	for (int v = 0; v < h_nvp; ++v) {
		u8 m = std::max<u8>({p->pg_first, pgd7, h_pg_vforce[v]});
		pg10[v] = m;
		if (m > pg10_any) pg10_any = m;
	}
	u8 pg11 = std::max<u8>({p->pg_first, pgd8});
	u8* pg12 = h_s_pg12;
	u8 pg12_any = 0;
	for (int v = 0; v < h_nvp; ++v) {
		u8 m = std::max<u8>({p->pg_first, pgd8, h_pg_vforce[v]});
		pg12[v] = m;
		if (m > pg12_any) pg12_any = m;
	}
	u8* pg13 = h_s_pg13;
	u8 pg13_any = 0;
	for (int v = 0; v < h_nvp; ++v) {
		u8 m = std::max<u8>({p->pg_first, h_pg_vforce[v]});
		m = std::max(m, pgd10[v * 3 + 1]);
		pg13[v] = m;
		if (m > pg13_any) pg13_any = m;
	}
	u8 pg14 = std::max<u8>({p->pg_first, pgd4});
	u8 pg15 = std::max<u8>({p->pg_first, pgd5});
	u8 pg16 = std::max<u8>({p->pg_first, pgd6});
	u8* pg17 = h_s_pg17;
	u8 pg17_any = 0;
	for (int v = 0; v < h_nvp; ++v) {
		u8 m = std::max<u8>({p->pg_first, h_pg_vforce[v]});
		m = std::max(m, pgd10[v * 3 + 2]);
		pg17[v] = m;
		if (m > pg17_any) pg17_any = m;
	}
	i32 pgS1 = pg1 == 2;
	i32 pgS2 = pg2 == 2;
	i32 pgS4 = pg4 == 2;
	i32 pgS6 = pg6 == 2;
	i32 pgS8 = pg8 == 2;
	i32 pgS9 = pg9 == 2;
	i32 pgS11 = pg11 == 2;
	i32 pgS14 = pg14 == 2;
	i32 pgS15 = pg15 == 2;
	i32 pgS16 = pg16 == 2;
	if (p->pg_first || pgd10_any) tzpl::dsp::portToBlock((f32* const*)p->ins[10].chans, p->nd0, (h_nvp * 3), off, n, p->bin10);
	{
	f32* __restrict r_in0 = (f32*)p->ins[0].chans[0];
	f32* __restrict r_in1 = (f32*)p->ins[1].chans[0];
	f32* __restrict r_in2 = (f32*)p->ins[2].chans[0];
	f32* __restrict r_in3 = (f32*)p->ins[3].chans[0];
	f32* __restrict r_in4 = (f32*)p->ins[4].chans[0];
	f32* __restrict r_in5 = (f32*)p->ins[5].chans[0];
	f32* __restrict r_in6 = (f32*)p->ins[6].chans[0];
	f32* __restrict r_in7 = (f32*)p->ins[7].chans[0];
	f32* __restrict r_in8 = (f32*)p->ins[8].chans[0];
	f32* __restrict r_in9 = (f32*)p->ins[9].chans[0];
	f32* __restrict r_in10 = p->bin10;
	f32* __restrict r_v209 = p->bt209;
	for (usize G = 0; G < h_nvp; G += 4) {
		if (all_idle<4>(&vidle[G])) {
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* v209 = r_v209 + (bi) * (h_nvp * 1);
			for (usize k = G * 1; k < G * 1 + 4; ++k) v209[k] = 0;
		}
		continue;
		}
		const i64 o_v12 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v12[0])> l_voice_v12[4 * (1)];
		std::memcpy(l_voice_v12, &h_voice_v12[o_v12], sizeof l_voice_v12);
		const i64 o_v34 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v34[0])> l_voice_v34[4 * (1)];
		std::memcpy(l_voice_v34, &h_voice_v34[o_v34], sizeof l_voice_v34);
		const i64 o_v42 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v42[0])> l_voice_v42[4 * (1)];
		std::memcpy(l_voice_v42, &h_voice_v42[o_v42], sizeof l_voice_v42);
		const i64 o_v74 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v74[0])> l_voice_v74[4 * (1)];
		std::memcpy(l_voice_v74, &h_voice_v74[o_v74], sizeof l_voice_v74);
		const i64 o_v82 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v82[0])> l_voice_v82[4 * (1)];
		std::memcpy(l_voice_v82, &h_voice_v82[o_v82], sizeof l_voice_v82);
		const i64 o_v26 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v26[0])> l_voice_v26[4 * (1)];
		std::memcpy(l_voice_v26, &h_voice_v26[o_v26], sizeof l_voice_v26);
		const i64 o_v13 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v13[0])> l_voice_v13[4 * (1)];
		std::memcpy(l_voice_v13, &h_voice_v13[o_v13], sizeof l_voice_v13);
		const i64 o_v30 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v30[0])> l_voice_v30[4 * (1)];
		std::memcpy(l_voice_v30, &h_voice_v30[o_v30], sizeof l_voice_v30);
		const i64 o_v70 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v70[0])> l_voice_v70[4 * (1)];
		std::memcpy(l_voice_v70, &h_voice_v70[o_v70], sizeof l_voice_v70);
		const i64 o_v18 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v18[0])> l_voice_v18[4 * (1)];
		std::memcpy(l_voice_v18, &h_voice_v18[o_v18], sizeof l_voice_v18);
		const i64 o_v24 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v24[0])> l_voice_v24[4 * (1)];
		std::memcpy(l_voice_v24, &h_voice_v24[o_v24], sizeof l_voice_v24);
		const i64 o_v58 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v58[0])> l_voice_v58[4 * (1)];
		std::memcpy(l_voice_v58, &h_voice_v58[o_v58], sizeof l_voice_v58);
		const i64 o_v64 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v64[0])> l_voice_v64[4 * (1)];
		std::memcpy(l_voice_v64, &h_voice_v64[o_v64], sizeof l_voice_v64);
		const i64 o_v10 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v10[0])> l_voice_v10[4 * (1)];
		std::memcpy(l_voice_v10, &h_voice_v10[o_v10], sizeof l_voice_v10);
		const i64 o_v106 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v106[0])> l_voice_v106[4 * (1)];
		std::memcpy(l_voice_v106, &h_voice_v106[o_v106], sizeof l_voice_v106);
		const i64 o_v105 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v105[0])> l_voice_v105[4 * (1)];
		std::memcpy(l_voice_v105, &h_voice_v105[o_v105], sizeof l_voice_v105);
		const i64 o_v126 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v126[0])> l_voice_v126[4 * (1)];
		std::memcpy(l_voice_v126, &h_voice_v126[o_v126], sizeof l_voice_v126);
		const i64 o_v114 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v114[0])> l_voice_v114[4 * (1)];
		std::memcpy(l_voice_v114, &h_voice_v114[o_v114], sizeof l_voice_v114);
		const i64 o_v127 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v127[0])> l_voice_v127[4 * (1)];
		std::memcpy(l_voice_v127, &h_voice_v127[o_v127], sizeof l_voice_v127);
		const i64 o_v146 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v146[0])> l_voice_v146[4 * (1)];
		std::memcpy(l_voice_v146, &h_voice_v146[o_v146], sizeof l_voice_v146);
		const i64 o_v132 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v132[0])> l_voice_v132[4 * (1)];
		std::memcpy(l_voice_v132, &h_voice_v132[o_v132], sizeof l_voice_v132);
		const i64 o_v138 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v138[0])> l_voice_v138[4 * (1)];
		std::memcpy(l_voice_v138, &h_voice_v138[o_v138], sizeof l_voice_v138);
		const i64 o_v154 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v154[0])> l_voice_v154[4 * (1)];
		std::memcpy(l_voice_v154, &h_voice_v154[o_v154], sizeof l_voice_v154);
		const i64 o_v11 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v11[0])> l_voice_v11[4 * (1)];
		std::memcpy(l_voice_v11, &h_voice_v11[o_v11], sizeof l_voice_v11);
		const i64 o_d0 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_d0[0])> l_voice_d0[4 * (1)];
		std::memcpy(l_voice_d0, &h_voice_d0[o_d0], sizeof l_voice_d0);
		const i64 o_d1 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_d1[0])> l_voice_d1[4 * (1)];
		std::memcpy(l_voice_d1, &h_voice_d1[o_d1], sizeof l_voice_d1);
		const i64 o_d2 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_d2[0])> l_voice_d2[4 * (1)];
		std::memcpy(l_voice_d2, &h_voice_d2[o_d2], sizeof l_voice_d2);
		const i64 o_d3 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_d3[0])> l_voice_d3[4 * (1)];
		std::memcpy(l_voice_d3, &h_voice_d3[o_d3], sizeof l_voice_d3);
		const i64 o_d4 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_d4[0])> l_voice_d4[4 * (1)];
		std::memcpy(l_voice_d4, &h_voice_d4[o_d4], sizeof l_voice_d4);
		const i64 o_v165 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v165[0])> l_voice_v165[4 * (1)];
		std::memcpy(l_voice_v165, &h_voice_v165[o_v165], sizeof l_voice_v165);
		const i64 o_v98 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_v98[0])> l_voice_v98[4 * (1)];
		std::memcpy(l_voice_v98, &h_voice_v98[o_v98], sizeof l_voice_v98);
		const i64 o_d5 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_d5[0])> l_voice_d5[4 * (1)];
		std::memcpy(l_voice_d5, &h_voice_d5[o_d5], sizeof l_voice_d5);
		const i64 o_d6 = i64(G) * i64(1);
		alignas(32) std::remove_reference_t<decltype(h_voice_d6[0])> l_voice_d6[4 * (1)];
		std::memcpy(l_voice_d6, &h_voice_d6[o_d6], sizeof l_voice_d6);
		for (i32 bi = off; bi < off + n; ++bi) {
		f32* in0 = r_in0 + (bi) * 1;
		f32* in1 = r_in1 + (bi) * 1;
		f32* in2 = r_in2 + (bi) * 1;
		f32* in3 = r_in3 + (bi) * 1;
		f32* in4 = r_in4 + (bi) * 1;
		f32* in5 = r_in5 + (bi) * 1;
		f32* in6 = r_in6 + (bi) * 1;
		f32* in7 = r_in7 + (bi) * 1;
		f32* in8 = r_in8 + (bi) * 1;
		f32* in9 = r_in9 + (bi) * 1;
		f32* in10 = r_in10 + (bi) * (h_nvp * 3);
		f32* v209 = r_v209 + (bi) * (h_nvp * 1);

			// LOOP 21 [1] Audio voices x 1
			if (pg0_any == 2 || (pg0_any == 1 && bi == off))
			for (usize vi = G; vi < G + 4; ++vi) {
				if (!(pg0[vi] == 2 || (pg0[vi] == 1 && bi == off)) || vidle[vi]) continue;

				// LOOP  0 [] Block 1
				{ int i = vi;
					l_voice_v12[(i) - o_v12] = in10[(i) * 3 + 0]; // 1 Input
					l_voice_v34[(i) - o_v34] = (l_voice_v12[(i) - o_v12] > 0.0f); // 2 Rate
					l_voice_v42[(i) - o_v42] = ((l_voice_v12[(i) - o_v12] > 0.0f) * 2.0f); // 4 Rate
					l_voice_v74[(i) - o_v74] = (l_voice_v12[(i) - o_v12] > 0.0f); // 19 Rate
					l_voice_v82[(i) - o_v82] = ((l_voice_v12[(i) - o_v12] > 0.0f) * 2.0f); // 21 Rate
				}

			}
			if (pg3_any == 2 || (pg3_any == 1 && bi == off))
			for (usize vi = G; vi < G + 4; ++vi) {
				if (!(pg3[vi] == 2 || (pg3[vi] == 1 && bi == off)) || vidle[vi]) continue;

				// LOOP  5 [3 4] Block 1
				{ int i = vi;
					l_voice_v26[(i) - o_v26] = (in3[0] * l_voice_v13[(i) - o_v13]); // 11 Rate
					l_voice_v30[(i) - o_v30] = std::pow(0.01f, (1.0f / l_voice_v26[(i) - o_v26])); // 12 Rate
					l_voice_v70[(i) - o_v70] = std::pow(0.01f, (1.0f / l_voice_v26[(i) - o_v26])); // 26 Rate
				}

			}
			if (pg5_any == 2 || (pg5_any == 1 && bi == off))
			for (usize vi = G; vi < G + 4; ++vi) {
				if (!(pg5[vi] == 2 || (pg5[vi] == 1 && bi == off)) || vidle[vi]) continue;

				// LOOP  7 [4 6] Block 1
				{ int i = vi;
					l_voice_v18[(i) - o_v18] = std::pow(0.01f, (1.0f / (in0[0] * l_voice_v13[(i) - o_v13]))); // 14 Rate
				}

			}
			if (pg7_any == 2 || (pg7_any == 1 && bi == off))
			for (usize vi = G; vi < G + 4; ++vi) {
				if (!(pg7[vi] == 2 || (pg7[vi] == 1 && bi == off)) || vidle[vi]) continue;

				// LOOP  9 [4 8] Block 1
				{ int i = vi;
					l_voice_v24[(i) - o_v24] = std::pow(0.01f, (1.0f / (in1[0] * l_voice_v13[(i) - o_v13]))); // 16 Rate
				}

			}
			if (pg10_any == 2 || (pg10_any == 1 && bi == off))
			for (usize vi = G; vi < G + 4; ++vi) {
				if (!(pg10[vi] == 2 || (pg10[vi] == 1 && bi == off)) || vidle[vi]) continue;

				// LOOP 12 [4 11] Block 1
				{ int i = vi;
					l_voice_v58[(i) - o_v58] = std::pow(0.01f, (1.0f / (in7[0] * l_voice_v13[(i) - o_v13]))); // 28 Rate
				}

			}
			if (pg12_any == 2 || (pg12_any == 1 && bi == off))
			for (usize vi = G; vi < G + 4; ++vi) {
				if (!(pg12[vi] == 2 || (pg12[vi] == 1 && bi == off)) || vidle[vi]) continue;

				// LOOP 14 [4 13] Block 1
				{ int i = vi;
					l_voice_v64[(i) - o_v64] = std::pow(0.01f, (1.0f / (in8[0] * l_voice_v13[(i) - o_v13]))); // 30 Rate
				}

			}
			if (pg13_any == 2 || (pg13_any == 1 && bi == off))
			for (usize vi = G; vi < G + 4; ++vi) {
				if (!(pg13[vi] == 2 || (pg13[vi] == 1 && bi == off)) || vidle[vi]) continue;

				// LOOP 16 [4] Block 1
				{ int i = vi;
					l_voice_v10[(i) - o_v10] = in10[(i) * 3 + 1]; // 35 Input
					l_voice_v106[(i) - o_v106] = (f64(l_voice_v10[(i) - o_v10]) * l_voice_v105[(i) - o_v105]); // 38 Rate
					l_voice_v126[(i) - o_v126] = f64(std::min(std::max((3.0f * std::log2((l_voice_v114[(i) - o_v114] / std::max(std::abs(l_voice_v10[(i) - o_v10]), 1e-06f)))), 0.0f), 29.0f)); // 52 Rate
					l_voice_v127[(i) - o_v127] = std::floor(l_voice_v126[(i) - o_v126]); // 53 Rate
					l_voice_v146[(i) - o_v146] = (1.0 + (l_voice_v127[(i) - o_v127] * 16388.0)); // 54 Rate
					l_voice_v132[(i) - o_v132] = std::min(std::max((l_voice_v126[(i) - o_v126] - l_voice_v127[(i) - o_v127]), 0.0), 1.0); // 57 Rate
					l_voice_v138[(i) - o_v138] = ((l_voice_v132[(i) - o_v132] * l_voice_v132[(i) - o_v132]) * (3.0 - (2.0 * l_voice_v132[(i) - o_v132]))); // 58 Rate
					l_voice_v154[(i) - o_v154] = (1.0 + ((l_voice_v127[(i) - o_v127] + 1.0) * 16388.0)); // 59 Rate
				}

			}
			if (pg17_any == 2 || (pg17_any == 1 && bi == off))
			for (usize vi = G; vi < G + 4; ++vi) {
				if (!(pg17[vi] == 2 || (pg17[vi] == 1 && bi == off)) || vidle[vi]) continue;

				// LOOP 20 [] Block 1
				{ int i = vi;
					l_voice_v11[(i) - o_v11] = in10[(i) * 3 + 2]; // 64 Input
				}

			}
			
			// LOOP  1 [0 2 4 5 7 9 10 12 14 16 17 18 19 20] Audio 1
			// SIMD 4x (flat voice)
			{ const usize i = G;
				if (all_idle<4>(&vidle[i])) { *(f32x4*)(&v209[i]) = f32x4(0); continue; }
				f32x4 v31 = *(f32x4*)(&l_voice_d0[(i) - o_d0]); // 3 FanOut
				i32x4 v43 = vseln(*(i32x4*)(&l_voice_d1[(i) - o_d1]), std::array<i32x4, 3>{convert<i32>(*(f32x4*)(&l_voice_v34[(i) - o_v34])), convert<i32>((cmp01<f32>(v31 > (f32x4)(0.99f)) + (f32x4)(1.0f))), convert<i32>(*(f32x4*)(&l_voice_v42[(i) - o_v42]))}); // 5 FanOut
				*(i32x4*)(&l_voice_d1[(i) - o_d1]) = v43; // 6 DelayWrite
				f32x4 v47 = vseln(v43, std::array<f32x4, 3>{(f32x4)(0.0f), (f32x4)(1.0f), (f32x4)(in2[0])}); // 8 FanOut
				f32x4 v51 = (v47 + (vseln(v43, std::array<f32x4, 3>{*(f32x4*)(&l_voice_v30[(i) - o_v30]), *(f32x4*)(&l_voice_v18[(i) - o_v18]), *(f32x4*)(&l_voice_v24[(i) - o_v24])}) * (v31 - v47))); // 17 FanOut
				*(f32x4*)(&l_voice_d0[(i) - o_d0]) = v51; // 18 DelayWrite
				f32x4 v71 = *(f32x4*)(&l_voice_d2[(i) - o_d2]); // 20 FanOut
				i32x4 v83 = vseln(*(i32x4*)(&l_voice_d3[(i) - o_d3]), std::array<i32x4, 3>{convert<i32>(*(f32x4*)(&l_voice_v74[(i) - o_v74])), convert<i32>((cmp01<f32>(v71 > (f32x4)(0.99f)) + (f32x4)(1.0f))), convert<i32>(*(f32x4*)(&l_voice_v82[(i) - o_v82]))}); // 22 FanOut
				*(i32x4*)(&l_voice_d3[(i) - o_d3]) = v83; // 23 DelayWrite
				f32x4 v87 = vseln(v83, std::array<f32x4, 3>{(f32x4)(0.0f), (f32x4)(1.0f), (f32x4)(in9[0])}); // 25 FanOut
				f32x4 v91 = (v87 + (vseln(v83, std::array<f32x4, 3>{*(f32x4*)(&l_voice_v70[(i) - o_v70]), *(f32x4*)(&l_voice_v58[(i) - o_v58]), *(f32x4*)(&l_voice_v64[(i) - o_v64])}) * (v71 - v87))); // 31 FanOut
				*(f32x4*)(&l_voice_d2[(i) - o_d2]) = v91; // 32 DelayWrite
				f64x4 v102 = *(f64x4*)(&l_voice_d4[(i) - o_d4]); // 33 FanOut
				f64x4 v107 = (v102 + *(f64x4*)(&l_voice_v106[(i) - o_v106])); // 39 FanOut
				*(f64x4*)(&l_voice_d4[(i) - o_d4]) = (v107 - floor(v107)); // 40 DelayWrite
				f32x4 v166 = (*(f32x4*)(&l_voice_v165[(i) - o_v165]) * min(((f32x4)(in4[0]) * exp2(((f32x4)(in5[0]) * v91))), *(f32x4*)(&l_voice_v98[(i) - o_v98]))); // 45 FanOut
				f32x4 v168 = cos(v166); // 46 FanOut
				f32x4 v173 = ((f32x4)(1.0f) - v168); // 47 FanOut
				f32x4 v171 = ((sin(v166) * (f32x4)(in6[0])) * (f32x4)(0.5f)); // 49 FanOut
				f32x4 v185 = ((f32x4)(1.0f) / ((f32x4)(1.0f) + v171)); // 50 FanOut
				f64x4 v140 = (v102 * (f64x4)(16384.0)); // 55 FanOut
				f64x4 v148 = [&]() -> f64x4 { auto _b = p->buf0; return f64x4{(_b ? tzpl_buf_linear(_b->data[0], _b->length, f64(((*(f64x4*)(&l_voice_v146[(i) - o_v146]) + v140))[0])) : 0.0), (_b ? tzpl_buf_linear(_b->data[0], _b->length, f64(((*(f64x4*)(&l_voice_v146[(i) - o_v146]) + v140))[1])) : 0.0), (_b ? tzpl_buf_linear(_b->data[0], _b->length, f64(((*(f64x4*)(&l_voice_v146[(i) - o_v146]) + v140))[2])) : 0.0), (_b ? tzpl_buf_linear(_b->data[0], _b->length, f64(((*(f64x4*)(&l_voice_v146[(i) - o_v146]) + v140))[3])) : 0.0)}; }(); // 56 FanOut
				f32x4 v160 = convert<f32>((v148 + (*(f64x4*)(&l_voice_v138[(i) - o_v138]) * ([&]() -> f64x4 { auto _b = p->buf0; return f64x4{(_b ? tzpl_buf_linear(_b->data[0], _b->length, f64(((*(f64x4*)(&l_voice_v154[(i) - o_v154]) + v140))[0])) : 0.0), (_b ? tzpl_buf_linear(_b->data[0], _b->length, f64(((*(f64x4*)(&l_voice_v154[(i) - o_v154]) + v140))[1])) : 0.0), (_b ? tzpl_buf_linear(_b->data[0], _b->length, f64(((*(f64x4*)(&l_voice_v154[(i) - o_v154]) + v140))[2])) : 0.0), (_b ? tzpl_buf_linear(_b->data[0], _b->length, f64(((*(f64x4*)(&l_voice_v154[(i) - o_v154]) + v140))[3])) : 0.0)}; }() - v148)))); // 60 FanOut
				f32x4 v193 = ((((v173 * (f32x4)(0.5f)) * v185) * v160) + *(f32x4*)(&l_voice_d5[(i) - o_d5])); // 61 FanOut
				*(f32x4*)(&l_voice_d5[(i) - o_d5]) = ((((v173 * v185) * v160) - ((((f32x4)(-2.0f) * v168) * v185) * v193)) + *(f32x4*)(&l_voice_d6[(i) - o_d6])); // 62 DelayWrite
				*(f32x4*)(&l_voice_d6[(i) - o_d6]) = ((((v173 * (f32x4)(0.5f)) * v185) * v160) - ((((f32x4)(1.0f) - v171) * v185) * v193)); // 63 DelayWrite
				f32x4 v207 = (((v193 * v51) * *(f32x4*)(&l_voice_v11[(i) - o_v11])) * (f32x4)(0.35f)); // 65 Temp
				*(f32x4*)(&v209[i]) = live_peak(vtrack, &vlive[i], &vpeak[i], v207);
			}


		}
		std::memcpy(&h_voice_v12[o_v12], l_voice_v12, sizeof l_voice_v12);
		std::memcpy(&h_voice_v34[o_v34], l_voice_v34, sizeof l_voice_v34);
		std::memcpy(&h_voice_v42[o_v42], l_voice_v42, sizeof l_voice_v42);
		std::memcpy(&h_voice_v74[o_v74], l_voice_v74, sizeof l_voice_v74);
		std::memcpy(&h_voice_v82[o_v82], l_voice_v82, sizeof l_voice_v82);
		std::memcpy(&h_voice_v26[o_v26], l_voice_v26, sizeof l_voice_v26);
		std::memcpy(&h_voice_v13[o_v13], l_voice_v13, sizeof l_voice_v13);
		std::memcpy(&h_voice_v30[o_v30], l_voice_v30, sizeof l_voice_v30);
		std::memcpy(&h_voice_v70[o_v70], l_voice_v70, sizeof l_voice_v70);
		std::memcpy(&h_voice_v18[o_v18], l_voice_v18, sizeof l_voice_v18);
		std::memcpy(&h_voice_v24[o_v24], l_voice_v24, sizeof l_voice_v24);
		std::memcpy(&h_voice_v58[o_v58], l_voice_v58, sizeof l_voice_v58);
		std::memcpy(&h_voice_v64[o_v64], l_voice_v64, sizeof l_voice_v64);
		std::memcpy(&h_voice_v10[o_v10], l_voice_v10, sizeof l_voice_v10);
		std::memcpy(&h_voice_v106[o_v106], l_voice_v106, sizeof l_voice_v106);
		std::memcpy(&h_voice_v105[o_v105], l_voice_v105, sizeof l_voice_v105);
		std::memcpy(&h_voice_v126[o_v126], l_voice_v126, sizeof l_voice_v126);
		std::memcpy(&h_voice_v114[o_v114], l_voice_v114, sizeof l_voice_v114);
		std::memcpy(&h_voice_v127[o_v127], l_voice_v127, sizeof l_voice_v127);
		std::memcpy(&h_voice_v146[o_v146], l_voice_v146, sizeof l_voice_v146);
		std::memcpy(&h_voice_v132[o_v132], l_voice_v132, sizeof l_voice_v132);
		std::memcpy(&h_voice_v138[o_v138], l_voice_v138, sizeof l_voice_v138);
		std::memcpy(&h_voice_v154[o_v154], l_voice_v154, sizeof l_voice_v154);
		std::memcpy(&h_voice_v11[o_v11], l_voice_v11, sizeof l_voice_v11);
		std::memcpy(&h_voice_d0[o_d0], l_voice_d0, sizeof l_voice_d0);
		std::memcpy(&h_voice_d1[o_d1], l_voice_d1, sizeof l_voice_d1);
		std::memcpy(&h_voice_d2[o_d2], l_voice_d2, sizeof l_voice_d2);
		std::memcpy(&h_voice_d3[o_d3], l_voice_d3, sizeof l_voice_d3);
		std::memcpy(&h_voice_d4[o_d4], l_voice_d4, sizeof l_voice_d4);
		std::memcpy(&h_voice_v165[o_v165], l_voice_v165, sizeof l_voice_v165);
		std::memcpy(&h_voice_v98[o_v98], l_voice_v98, sizeof l_voice_v98);
		std::memcpy(&h_voice_d5[o_d5], l_voice_d5, sizeof l_voice_d5);
		std::memcpy(&h_voice_d6[o_d6], l_voice_d6, sizeof l_voice_d6);
	}
	}
	{
	f32* __restrict r_out0 = (f32*)p->outs[0].chans[0];
	f32* __restrict r_v209 = p->bt209;
	for (i32 bi = off; bi < off + n; ++bi) {
		f32* out0 = r_out0 + (bi) * 1;
		f32* v209 = r_v209 + (bi) * (h_nvp * 1);

		// LOOP 22 [21] Audio 1
		f32 v211 = [&]{ f32 z = v209[0]; for (usize _k211 = 1; _k211 < (usize)p->nd1; ++_k211) { z = (z + v209[(0 + _k211)]); } return z; }(); // 68 SeparateLoop
		out0[0] = v211; // 69 Sink outlet

	}
	}
	// idle voices: the gate is off, and the voice is done or has been silent long enough
	for (int v = 0; v < h_nv; ++v) {
		if (!vgoff[v]) {
			if (h_vidle[v]) h_pg_vforce[v] = 1;
			h_vidle[v] = 0; h_vsilent[v] = 0;
			continue;
		}
		if (h_vidle[v]) continue;
		f32 pk = 0.0f;
		for (int c = 0; c < 1; ++c) pk = std::max(pk, vpeak[v * 1 + c]);
		if (pk < 1e-6f) {
			h_vsilent[v] += n;
			if (h_vsilent[v] >= (i64)(0.2 * p->fs)) h_vidle[v] = 1;
		} else {
			h_vsilent[v] = 0;
		}
	}
	u_wtLead_g_scatter(p, off, n);
	p->pg_first = 0;
	memset(h_pg_vforce, 0, (size_t)h_nvp);
}

void u_wtLead_g_process(u_wtLead_g* p, i32 off, i32 n) {
	u_wtLead_g_processVoices(p, off, n, p->nv, p->nvp, p->voice_v105, p->voice_v165, p->voice_v114, p->voice_v106, p->voice_v126, p->voice_v127, p->voice_v146, p->voice_v132, p->voice_v138, p->voice_v154, p->voice_v12, p->voice_v34, p->voice_v42, p->voice_v74, p->voice_v82, p->voice_v13, p->voice_v98, p->voice_v26, p->voice_v30, p->voice_v70, p->voice_v18, p->voice_v24, p->voice_v58, p->voice_v64, p->voice_v10, p->voice_v11, p->pg_vforce, p->voice_d0, p->voice_d1, p->voice_d2, p->voice_d3, p->voice_d4, p->voice_d5, p->voice_d6, p->vsilent, p->s_vidle, p->s_vlive, p->s_vgoff, p->s_vpeak, p->s_pgd10, p->s_pg10, p->s_pg12, p->s_pg13, p->s_pg17, p->vidle, p->pgv10, p->s_pg0, p->s_pg3, p->s_pg5, p->s_pg7);
}

tzpl_SErr u_wtLead_g_resetVoice(u_wtLead_g* p, i32 vi, i32 off) {
	if (vi < 0 || vi >= p->nv) return tzpl_errNoteNotFound;
	u_wtLead_g_gather(p, off, 1);
	f32* in0 = (f32*)p->ins[0].chans[0] + off;
	f32* in1 = (f32*)p->ins[1].chans[0] + off;
	f32* in2 = (f32*)p->ins[2].chans[0] + off;
	f32* in3 = (f32*)p->ins[3].chans[0] + off;
	f32* in4 = (f32*)p->ins[4].chans[0] + off;
	f32* in5 = (f32*)p->ins[5].chans[0] + off;
	f32* in6 = (f32*)p->ins[6].chans[0] + off;
	f32* in7 = (f32*)p->ins[7].chans[0] + off;
	f32* in8 = (f32*)p->ins[8].chans[0] + off;
	f32* in9 = (f32*)p->ins[9].chans[0] + off;
	f32* in10 = p->bin10 + off * (p->nvp * 3);
	p->pg_vforce[vi] = 1;
	p->vidle[vi] = 0; p->vsilent[vi] = 0; p->vdone[vi] = 0.0f;
	p->voice_v12[vi] = 0;
	p->voice_v34[vi] = 0;
	p->voice_v42[vi] = 0;
	p->voice_v74[vi] = 0;
	p->voice_v82[vi] = 0;
	p->voice_v26[vi] = 0;
	p->voice_v30[vi] = 0;
	p->voice_v70[vi] = 0;
	p->voice_v18[vi] = 0;
	p->voice_v24[vi] = 0;
	p->voice_v58[vi] = 0;
	p->voice_v64[vi] = 0;
	p->voice_v10[vi] = 0;
	p->voice_v106[vi] = 0;
	p->voice_v126[vi] = 0;
	p->voice_v127[vi] = 0;
	p->voice_v146[vi] = 0;
	p->voice_v132[vi] = 0;
	p->voice_v138[vi] = 0;
	p->voice_v154[vi] = 0;
	p->voice_v11[vi] = 0;
	p->voice_d0[vi] = 0;
	p->voice_d1[vi] = 0;
	p->voice_d2[vi] = 0;
	p->voice_d3[vi] = 0;
	p->voice_d4[vi] = 0.0f;
	p->voice_d5[vi] = 0;
	p->voice_d6[vi] = 0;
	return tzpl_errNone;
}

tzpl_Buffer* u_wtLead_g_swapBuffer(u_wtLead_g* p, i64 bufID, tzpl_Buffer* newBuf) {
	tzpl_Buffer* old = nullptr;
	switch (bufID) {
		case 0: old = p->buf0; p->buf0 = newBuf; break;
	}
	return old;
}

tzpl_SynthFuns u_wtLead_g_funs = {
	.alloc = (tzpl_SynthData* (*)(int32_t))u_wtLead_g_alloc,
	.free = (tzpl_SErr (*)(tzpl_SynthData*))u_wtLead_g_free,
	.init = (tzpl_SErr (*)(tzpl_SynthData*))u_wtLead_g_init,
	.uninit = (tzpl_SErr (*)(tzpl_SynthData*))u_wtLead_g_uninit,
	.reset = (tzpl_SErr (*)(tzpl_SynthData*))u_wtLead_g_reset,
	.process = (void (*)(tzpl_SynthData*, int32_t, int32_t))u_wtLead_g_process,
	.resetVoice = (tzpl_SErr (*)(tzpl_SynthData*, int32_t, int32_t))u_wtLead_g_resetVoice,
	.swapBuffer = (tzpl_Buffer* (*)(tzpl_SynthData*, int64_t, tzpl_Buffer*))u_wtLead_g_swapBuffer,
};

tzpl_SynthDef load() {
	tzpl_SynthDef def = {};
	def.name = "u_wtLead_g";
	def.funs = u_wtLead_g_funs;
	def.num_ins = 11;
	def.num_outs = 1;
	static tzpl_PortDef ins[] = {
		{"attack", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.001, 2.0, 0.005, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"decay", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 4.0, 0.2, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"sustain", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.7, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"release", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 8.0, 0.3, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"cutoff", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {40.0, 12000.0, 800.0, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"envOct", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 8.0, 3.0, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"res", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.05, 2.0, 0.6, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"fattack", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.001, 2.0, 0.01, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"fdecay", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.01, 4.0, 0.25, 0.0, (tzpl_ControlWarp)2, (tzpl_ControlKind)0}},
		{"fsustain", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 1, {0.0, 1.0, 0.3, 0.0, (tzpl_ControlWarp)1, (tzpl_ControlKind)0}},
		{"notes", {{{1, 1, 8, 3}, 2}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.ins = ins;
	static tzpl_PortDef outs[] = {
		{"out", {{{1, 1, 1, 1}, 0}, tzpl_kF32, tzpl_audioRate}, 0, {}},
	};
	def.outs = outs;
	def.voiced = 1;
	def.maxVoices = 8;
	static const float noteDefaults[] = {0.0f, 440.0f, 0.5f};
	def.noteDefaults = noteDefaults;
	return def;
}


static tzpl_SErr u_wtLead_g_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
	(void)ins; (void)outs;
	ins[0].dims[0] = (uint32_t)(1);
	ins[0].dims[1] = (uint32_t)(1);
	ins[0].dims[2] = (uint32_t)(1);
	ins[0].dims[3] = (uint32_t)(1);
	ins[0].rank = 0;
	ins[1].dims[0] = (uint32_t)(1);
	ins[1].dims[1] = (uint32_t)(1);
	ins[1].dims[2] = (uint32_t)(1);
	ins[1].dims[3] = (uint32_t)(1);
	ins[1].rank = 0;
	ins[2].dims[0] = (uint32_t)(1);
	ins[2].dims[1] = (uint32_t)(1);
	ins[2].dims[2] = (uint32_t)(1);
	ins[2].dims[3] = (uint32_t)(1);
	ins[2].rank = 0;
	ins[3].dims[0] = (uint32_t)(1);
	ins[3].dims[1] = (uint32_t)(1);
	ins[3].dims[2] = (uint32_t)(1);
	ins[3].dims[3] = (uint32_t)(1);
	ins[3].rank = 0;
	ins[4].dims[0] = (uint32_t)(1);
	ins[4].dims[1] = (uint32_t)(1);
	ins[4].dims[2] = (uint32_t)(1);
	ins[4].dims[3] = (uint32_t)(1);
	ins[4].rank = 0;
	ins[5].dims[0] = (uint32_t)(1);
	ins[5].dims[1] = (uint32_t)(1);
	ins[5].dims[2] = (uint32_t)(1);
	ins[5].dims[3] = (uint32_t)(1);
	ins[5].rank = 0;
	ins[6].dims[0] = (uint32_t)(1);
	ins[6].dims[1] = (uint32_t)(1);
	ins[6].dims[2] = (uint32_t)(1);
	ins[6].dims[3] = (uint32_t)(1);
	ins[6].rank = 0;
	ins[7].dims[0] = (uint32_t)(1);
	ins[7].dims[1] = (uint32_t)(1);
	ins[7].dims[2] = (uint32_t)(1);
	ins[7].dims[3] = (uint32_t)(1);
	ins[7].rank = 0;
	ins[8].dims[0] = (uint32_t)(1);
	ins[8].dims[1] = (uint32_t)(1);
	ins[8].dims[2] = (uint32_t)(1);
	ins[8].dims[3] = (uint32_t)(1);
	ins[8].rank = 0;
	ins[9].dims[0] = (uint32_t)(1);
	ins[9].dims[1] = (uint32_t)(1);
	ins[9].dims[2] = (uint32_t)(1);
	ins[9].dims[3] = (uint32_t)(1);
	ins[9].rank = 0;
	if (3 * a[0] > 65536) return tzpl_errResourceLimit;
	ins[10].dims[0] = (uint32_t)(1);
	ins[10].dims[1] = (uint32_t)(1);
	ins[10].dims[2] = (uint32_t)(a[0]);
	ins[10].dims[3] = (uint32_t)(3);
	ins[10].rank = 2;
	outs[0].dims[0] = (uint32_t)(1);
	outs[0].dims[1] = (uint32_t)(1);
	outs[0].dims[2] = (uint32_t)(1);
	outs[0].dims[3] = (uint32_t)(1);
	outs[0].rank = 0;
	return tzpl_errNone;
}

tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = { {"voices", 8} };
	tzpl_ArgDefList list = {1, args, u_wtLead_g_shapes, (tzpl_SynthData* (*)(int32_t, const int64_t*))u_wtLead_g_allocArgs};
	return list;
}

tzpl_BufferDefList loadBufferDefs() {
	tzpl_BufferDefList list;
	list.num_buffers = 1;
	list.buffers = (tzpl_BufferDef*)calloc(list.num_buffers, sizeof(tzpl_BufferDef));
	list.buffers[0] = {"buf0", {{{1, 1, 1, 1}, 1}, tzpl_kF64, tzpl_constRate}, 0};
	return list;
}


tzpl_TagList loadTags() {
	static const char* tags[] = {"note"};
	tzpl_TagList list;
	list.num_tags = 1;
	list.tags = tags;
	return list;
}


tzpl_NoteParamDefList loadNoteParamDefs() {
	static const tzpl_NoteParamDef params[] = {
		{"gate", 0, 1, {0.0, 1.0, 0.0, 0.0, tzpl_cwLinear, tzpl_ckContinuous}, 0},
		{"freq", 1, 1, {20.0, 12000.0, 440.0, 0.0, (tzpl_ControlWarp)2, tzpl_ckContinuous}, 0},
		{"amp", 2, 1, {0.0, 1.0, 0.5, 0.0, (tzpl_ControlWarp)1, tzpl_ckContinuous}, 0},
	};
	tzpl_NoteParamDefList list = {3, params};
	return list;
}




} // namespace tzplv_u_wtLead_g

namespace {
struct u_wtLead_Variants {
	tzpl_SynthDef defs[1];
	u_wtLead_Variants() {
		defs[0] = tzplv_u_wtLead_0::load();
	}
};
u_wtLead_Variants const& u_wtLead_variants() { static u_wtLead_Variants v; return v; }
const int64_t u_wtLead_variantArgs[1][1] = {
	{8},
};
int u_wtLead_findVariant(const int64_t* a) {
	for (int k = 0; k < 1; ++k) {
		bool same = true;
		for (int i = 0; i < 1; ++i) same = same && a[i] == u_wtLead_variantArgs[k][i];
		if (same) return k;
	}
	return -1;
}
} // namespace

static tzpl_SErr u_wtLead_shapes(const int64_t* a, tzpl_Shape* ins, tzpl_Shape* outs) {
	int k = u_wtLead_findVariant(a);
	if (k < 0) return tzplv_u_wtLead_g::loadArgDefs().shapes(a, ins, outs);
	tzpl_SynthDef const& d = u_wtLead_variants().defs[k];
	for (int i = 0; i < d.num_ins; ++i) ins[i] = d.ins[i].type.shape;
	for (int i = 0; i < d.num_outs; ++i) outs[i] = d.outs[i].type.shape;
	return tzpl_errNone;
}

static tzpl_SynthData* u_wtLead_allocArgs(int32_t maxBlock, const int64_t* a) {
	int k = u_wtLead_findVariant(a);
	if (k < 0) return tzplv_u_wtLead_g::loadArgDefs().alloc(maxBlock, a);
	tzpl_SynthDef const& d = u_wtLead_variants().defs[k];
	tzpl_SynthData* p = d.funs.alloc(maxBlock);
	if (p) p->funs = d.funs;
	return p;
}

static tzpl_SynthDef load() {
	tzpl_SynthDef def = u_wtLead_variants().defs[0];
	def.name = "u_wtLead";
	return def;
}

static tzpl_ArgDefList loadArgDefs() {
	static const tzpl_ArgDef args[] = {
		{"voices", 8},
	};
	tzpl_ArgDefList list = {1, args, u_wtLead_shapes, u_wtLead_allocArgs};
	return list;
}

static tzpl_BufferDefList loadBufferDefs() { return tzplv_u_wtLead_0::loadBufferDefs(); }

static tzpl_TagList loadTags() { return tzplv_u_wtLead_0::loadTags(); }

static tzpl_NoteParamDefList loadNoteParamDefs() { return tzplv_u_wtLead_0::loadNoteParamDefs(); }

extern "C" const tzpl_StaticPlugin tzplp_u_wtLead = {
	TZPL_PLUGIN_ABI_VERSION,
	load,
	loadBufferDefs,
	nullptr,
	loadTags,
	nullptr,
	nullptr,
	loadArgDefs,
	loadNoteParamDefs,
};
