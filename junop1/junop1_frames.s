/* junop1's low-pass pass (junop1_dsp.h, filter()) in Blackfin assembly: the same steps in the same order as the C, so
 * the same output bit for bit (the simulator check, sim_junop1.cpp, holds the Blackfin to the Mac's C).
 *
 *   void junop1_filter_a(FiltA* f)
 *   FiltA: +0 buf (64 words, read and written), +4 s1, +8 s2, +12 s3, +16 s4 (Q27, read and written), +20 g (read and
 *          written: G Q15 in its high half), +24 dg, +28 A, +32 B (Q12), +36 the tanh table (4,097 halfwords)
 *
 * A frame:  G = g >> 16;  t = s2 + (s1 >> 15) G;  t = s3 + (t >> 15) G;  t = s4 + (t >> 15) G;  S = (t >> 15)(32768 - G)
 *           v = clamp(x - (((S >> 15) A + x B) >> 12), +-32767) + 32768;  u = tanh[v >> 4] + ((tanh[(v >> 4) + 1] - tanh[v >> 4]) (v & 15) >> 4)
 *           four stages w = (in - (s >> 15)) G; y = s + w; s = y + w;  out = y4 >> 15;  g += dg
 * A CSYNC behind the loop, before the return: no load the core starts on a wrong path outlives the loop.
 */
	.text
	.align 4
	.global _junop1_filter_a
	.type _junop1_filter_a, STT_FUNC
_junop1_filter_a:
	[--SP] = (R7:4, P5:3);
	P3 = R0;
	P0 = [P3];             /* buf */
	R4 = [P3 + 4];         /* s1 */
	R5 = [P3 + 8];         /* s2 */
	R6 = [P3 + 12];        /* s3 */
	R7 = [P3 + 16];        /* s4 */
	R3 = [P3 + 20];        /* g */
	P5 = [P3 + 36];        /* tanh */
	P4 = P3;
	P4 += 24;              /* dg, A, B */
	P1 = 64;
	LSETUP (jf_top, jf_end) LC0 = P1;
jf_top:
	R2 = R3 >>> 16;        /* G */
	R0 = R4 >>> 15;
	R0 *= R2;
	R0 = R0 + R5;
	R0 >>>= 15;
	R0 *= R2;
	R0 = R0 + R6;
	R0 >>>= 15;
	R0 *= R2;
	R0 = R0 + R7;          /* t */
	R0 >>>= 15;
	R1 = 0x8000 (Z);
	R1 = R1 - R2;          /* 32768 - G */
	R0 *= R1;              /* S */
	R0 >>>= 15;
	R1 = [P4 + 4];         /* A */
	R0 *= R1;
	R1 = [P0];             /* x */
	R2 = [P4 + 8];         /* B */
	R2 *= R1;
	R0 = R0 + R2;
	R0 >>>= 12;            /* the feedback */
	R0 = R1 - R0;
	R1 = 0x7fff (Z);
	R0 = MIN (R0, R1);
	R1 = -R1;
	R0 = MAX (R0, R1);
	R1 = 0x8000 (Z);
	R0 = R0 + R1;          /* 1 .. 65535 */
	R1 = R0;
	R0 >>= 4;              /* i */
	P2 = R0;
	P2 = P5 + (P2 << 1);
	R0 = W[P2] (X);        /* tanh[i] */
	R2 = W[P2 + 2] (X);    /* tanh[i + 1] */
	R2 = R2 - R0;
	R1 <<= 28;
	R1 >>= 28;             /* x & 15 */
	R2 *= R1;
	R2 >>>= 4;
	R0 = R0 + R2;          /* u: a straight line between the table's points (junop1 6) */
	R2 = R3 >>> 16;        /* G again */
	R1 = R4 >>> 15;        /* stage 1: R1 = y */
	R0 = R0 - R1;
	R0 *= R2;
	R1 = R4 + R0;
	R4 = R1 + R0;
	R1 >>>= 15;            /* stage 2: R0 = y */
	R0 = R5 >>> 15;
	R1 = R1 - R0;
	R1 *= R2;
	R0 = R5 + R1;
	R5 = R0 + R1;
	R0 >>>= 15;            /* stage 3: R1 = y */
	R1 = R6 >>> 15;
	R0 = R0 - R1;
	R0 *= R2;
	R1 = R6 + R0;
	R6 = R1 + R0;
	R1 >>>= 15;            /* stage 4: R0 = y */
	R0 = R7 >>> 15;
	R1 = R1 - R0;
	R1 *= R2;
	R0 = R7 + R1;
	R7 = R0 + R1;
	R0 >>>= 15;
	[P0++] = R0;
	R1 = [P4];             /* dg */
jf_end:
	R3 = R3 + R1;
	[P3 + 4] = R4;
	[P3 + 8] = R5;
	[P3 + 12] = R6;
	[P3 + 16] = R7;
	[P3 + 20] = R3;
	CSYNC;
	(R7:4, P5:3) = [SP++];
	RTS;
	.size _junop1_filter_a, .-_junop1_filter_a
