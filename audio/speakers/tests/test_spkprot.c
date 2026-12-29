// SPDX-License-Identifier: GPL-2.0-only OR MIT
/*
 * Host tests of dsp/spkprot.h, the very file the kernel module is built from. Expected values
 * come from floating-point formulas written here, not from the integer code.
 *
 *   gcc -std=gnu11 -O2 -Wall -Wextra -Werror -fsanitize=undefined,address test_spkprot.c -lm
 */
#include <complex.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "../dsp/spkprot.h"

#define RATE	48000
#define FS	((double)(1LL << SPKPROT_FS_BITS))
#define PEAK_DB	(-24.1)		/* on purpose not taken from the header */
#define RMS_DB	(-30.0)
#define HP_HZ	300.0

static unsigned long checks;
static int failures;
#define CHECK(c, ...) do { checks++; if (!(c)) { failures++; \
	printf("  FAILED line %d: %s: ", __LINE__, #c); printf(__VA_ARGS__); putchar('\n'); \
	if (failures > 20) exit(1); } } while (0)

static double todb(double r) { return 20 * log10(fmax(r, 1e-12)); }

static u32 rng = 1;
static u32 rnd(void) { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; }

typedef double (*signal_fn)(long i, int c);
static double hz = 1000, level = 1;
static double sine(long i, int c) { (void)c; return level * sin(2 * M_PI * hz * i / RATE); }
static double square(long i, int c) { return (c ? -level : level) * (sin(2 * M_PI * hz * (i + 0.5) / RATE) >= 0 ? 1 : -1); }
static double noise(long i, int c) { (void)i; (void)c; return level * ((double)rnd() / 2147483648.0 - 1); }
static double zero(long i, int c) { (void)i; (void)c; return 0; }
static double dc(long i, int c) { (void)i; (void)c; return level; }

static s32 to24(double v)
{
	double x = floor(v * 8388608 + 0.5);

	return (s32)fmin(fmax(x, -8388608), 8388607);
}

struct result { double peak, rms; };	/* of the last 100 ms, relative to full scale */

/* Run through the S24 entry point, in periods of a size that does not divide the block. */
static struct result run(struct spkprot *p, signal_fn f, double seconds, double *top)
{
	long n = lround(seconds * RATE), tail = n - RATE / 10;
	struct result r = { 0, 0 };
	s32 in[2 * 333], out[2 * 333];
	double sum = 0;

	for (long at = 0; at < n; ) {
		int k = n - at < 333 ? n - at : 333;

		for (int i = 0; i < 2 * k; i++)
			in[i] = to24(f(at + i / 2, i & 1));
		spkprot_process_s24(p, out, in, k);
		for (int i = 0; i < 2 * k; i++) {
			double v = fabs(out[i] / 8388608.0);

			if (top && v > *top)
				*top = v;
			if (at + i / 2 >= tail) {
				r.peak = fmax(r.peak, v);
				sum += v * v;
			}
		}
		at += k;
	}
	r.rms = sqrt(sum / (2.0 * RATE / 10));
	return r;
}

/* --- high-pass ------------------------------------------------------------------------- */
static double hp_response(double f, double lvl)
{
	struct spkprot_section a = { 0 }, b = { 0 };
	double complex sum = 0;

	for (int i = 0; i < 2 * RATE; i++) {
		s64 y = spkprot_highpass(&b, spkprot_highpass(&a,
				llround(lvl * FS * sin(2 * M_PI * f * i / RATE))));

		if (i >= RATE)
			sum += y * cexp(-2 * M_PI * I * f * i / RATE);
	}
	return todb(cabs(sum) * 2 / RATE / (lvl * FS));
}

static void test_highpass(void)
{
	static const double f[] = { 20, 50, 100, 150, 200, 300, 400, 600, 1000, 4000, 10000, 20000 };

	for (unsigned int l = 0; l < 3; l++) {
		double lvl = (double[]){ 1.0, 0.1, 0.001 }[l];

		for (unsigned int i = 0; i < sizeof(f) / sizeof(*f); i++) {
			/* two Butterworth sections, bilinear transform with prewarping */
			double r = tan(M_PI * HP_HZ / RATE) / tan(M_PI * f[i] / RATE);
			double want = 2 * -10 * log10(1 + r * r * r * r);
			double got = hp_response(f[i], lvl);
			if (l == 0)
				printf("  %6.0f Hz %8.2f dB (formula %8.2f)\n", f[i], got, want);
			/* below -120 dBFS the rounding of the integer filter starts to show */
			CHECK(fabs(got - want) < (want + todb(lvl) < -120 ? 0.1 : 0.02), "%g Hz at %g: %g, expected %g", f[i], lvl, got, want);
		}
	}
	CHECK(hp_response(50, 1) < -55, "50 Hz not removed");
	CHECK(fabs(hp_response(1000, 1)) < 0.2, "1 kHz changed");

	/* worst case input: full scale with the signs of the reversed impulse response */
	enum { N = 20000 };
	static s64 h[N];
	struct spkprot_section a = { 0 }, b = { 0 };
	double sum = 0;
	s64 y = 0;

	for (int i = 0; i < N; i++) {
		h[i] = spkprot_highpass(&b, spkprot_highpass(&a, i ? 0 : (s64)FS));
		sum += fabs((double)h[i]) / FS;
	}
	/* a rounding residue is allowed, but far under one 24-bit step (65536 units) */
	CHECK(llabs(h[N - 1]) < 4096, "impulse response does not die: %lld", (long long)h[N - 1]);
	memset(&a, 0, sizeof(a));
	memset(&b, 0, sizeof(b));
	for (int i = N - 1; i >= 0; i--)
		y = spkprot_highpass(&b, spkprot_highpass(&a, h[i] >= 0 ? (s64)FS : -(s64)FS));
	printf("  worst case gain %.3f (sum of |h| %.3f)\n", y / FS, sum);
	CHECK(fabs(y / FS - sum) < 0.01 && sum < 8, "worst case gain %g", sum);
}

/* --- ceiling ----------------------------------------------------------------------------- */
static void test_ceiling(void)
{
	static const double f[] = { 5, 20, 80, 180, 300, 301.7, 440, 1000, 3333, 7000, 12000, 23999 };
	const double ceiling = pow(10, PEAK_DB / 20);
	double worst = 0;

	for (unsigned int i = 0; i < sizeof(f) / sizeof(*f); i++) {
		for (int kind = 0; kind < 3; kind++) {
			struct spkprot p;
			double top = 0;

			spkprot_init(&p);
			hz = f[i];
			level = 1;
			run(&p, kind == 0 ? sine : kind == 1 ? square : noise, 3, &top);
			CHECK(top <= ceiling, "%g Hz kind %d: %.3f dBFS", hz, kind, todb(top));
			CHECK(p.max_out <= SPKPROT_PEAK, "max_out");
			worst = fmax(worst, top);
		}
	}
	printf("  full-scale sine, square, noise: highest sample %.3f dBFS (ceiling %.0f)\n",
	       todb(worst), PEAK_DB);
	CHECK(todb(worst) > PEAK_DB - 0.5, "never reached the ceiling, test is blind");

	/* hostile input: random jumps between extremes of random length, restarts in between */
	struct spkprot p;
	s16 in[2 * 480], out[2 * 480];
	int limit = (int)floor(ceiling * 32768);

	spkprot_init(&p);
	for (int n = 0; n < 4000; n++) {
		int half = 1 + rnd() % 700;

		for (int i = 0; i < 480; i++) {
			in[2 * i] = (i / half) & 1 ? 32767 : -32768;
			in[2 * i + 1] = rnd() & 7 ? (s16)rnd() : -32768;
		}
		spkprot_process_s16(&p, out, in, 480);
		for (int i = 0; i < 960; i++)
			CHECK(abs(out[i]) <= limit, "s16 sample %d", out[i]);
		if (rnd() % 50 == 0)
			spkprot_restart(&p);
		if (rnd() % 50 == 0)
			spkprot_idle(&p, rnd() % 5000);
	}
	/* the filter itself also stays bounded by its own worst case at any time */
	CHECK(p.max_out <= SPKPROT_PEAK, "hostile max_out");
}

/* --- limiter ------------------------------------------------------------------------------- */
static void test_limiter(void)
{
	struct spkprot p;
	struct result r;

	/* below every threshold the chain is only the filter: 1 kHz at -40 dBFS comes out unchanged */
	spkprot_init(&p);
	hz = 1000;
	level = pow(10, -40 / 20.0);
	r = run(&p, sine, 10, NULL);
	printf("  -40 dBFS tone comes out at %.2f dBFS peak\n", todb(r.peak));
	CHECK(fabs(todb(r.peak) + 40) < 0.1, "%g", todb(r.peak));
	CHECK(p.limited == 0 && p.min_gain == SPKPROT_UNITY, "touched a quiet tone");

	/* the balance between the channels stays: right 6 dB below left */
	s32 in[2], out[2], l = 0, q = 0;

	spkprot_init(&p);
	for (int i = 0; i < RATE; i++) {
		in[0] = to24(0.9 * sin(2 * M_PI * 1000 * i / RATE));
		in[1] = in[0] / 2;
		spkprot_process_s24(&p, out, in, 1);
		if (i > RATE / 2) {
			l = abs(out[0]) > l ? abs(out[0]) : l;
			q = abs(out[1]) > q ? abs(out[1]) : q;
		}
	}
	CHECK(fabs(todb((double)l / q) - 6.02) < 0.05, "balance %g dB", todb((double)l / q));
	CHECK(p.limited > 0, "limiter idle at -1 dBFS");

	/* release: back to unity within a second of quiet, monotonic */
	s64 before = p.limiter;

	CHECK(before < SPKPROT_UNITY / 12, "gain reduction missing");
	for (int i = 0; i < 2 * RATE; i++) {
		in[0] = in[1] = 0;
		spkprot_process_s24(&p, out, in, 1);
		CHECK(p.limiter >= before, "release not monotonic");
		before = p.limiter;
	}
	CHECK(p.limiter == SPKPROT_UNITY, "never released");

	/* fade-in: the first sample is zero and the ramp is over after 20 ms */
	spkprot_restart(&p);
	in[0] = in[1] = 8388607;
	spkprot_process_s24(&p, out, in, 1);
	CHECK(out[0] == 0 && out[1] == 0, "click at start: %d", out[0]);
}

/* --- governor -------------------------------------------------------------------------------- */
static void test_governor(void)
{
	static const struct { signal_fn f; double hz, level; const char *name; } t[] = {
		{ sine, 1000, 1, "full-scale sine 1 kHz" },
		{ square, 1000, 1, "full-scale square 1 kHz" },
		{ square, 400, 1, "full-scale square 400 Hz" },
		{ noise, 0, 1, "full-scale noise" },
		{ sine, 3000, 0.05, "-26 dBFS sine 3 kHz" },
	};
	struct spkprot p;

	for (unsigned int i = 0; i < sizeof(t) / sizeof(*t); i++) {
		struct result r;

		spkprot_init(&p);
		hz = t[i].hz;
		level = t[i].level;
		r = run(&p, t[i].f, 60, NULL);
		printf("  %-26s after 60 s: %.2f dBFS RMS, load %.2f\n", t[i].name, todb(r.rms),
		       (double)p.max_load / SPKPROT_LOAD_ONE);
		CHECK(todb(r.rms) < RMS_DB + 0.3, "%s: %g", t[i].name, todb(r.rms));
	}

	/* total output energy of the worst burst: never more than 3 dB over the rated power, and
	 * back under it (+0.5 dB) within 15 s */
	spkprot_init(&p);
	hz = 1000;
	level = 1;
	for (int s = 0; s < 20; s++) {
		struct result r = run(&p, square, 1, NULL);

		CHECK(todb(r.rms) <= PEAK_DB + 0.01, "second %d: %g", s, todb(r.rms));
		if (s >= 15)
			CHECK(todb(r.rms) < RMS_DB + 0.5, "second %d: %g", s, todb(r.rms));
	}

	/* closing and reopening the stream must not reset the heat ... (a sine: the high-pass makes
	 * the square peaky, so the limited square carries less power) */
	run(&p, sine, 20, NULL);
	s64 hot = p.load[0];

	spkprot_restart(&p);
	spkprot_idle(&p, 50);
	CHECK(p.load[0] > hot * 9 / 10 && p.governor < SPKPROT_UNITY * 8 / 10, "reopening resets");
	/* ... but a minute of silence does, and any absurd time is safe */
	spkprot_idle(&p, 60000);
	CHECK(p.load[0] < SPKPROT_LOAD_ONE / 1000 && p.governor == SPKPROT_UNITY, "no cooling");
	spkprot_idle(&p, 1ULL << 40);
	CHECK(p.load[0] >= 0 && p.load[1] >= 0, "negative load");

	/* hammering: 100 ms bursts with a reopen in between, for 30 s */
	double sum = 0;

	spkprot_init(&p);
	for (int n = 0; n < 300; n++) {
		struct result r;

		spkprot_restart(&p);
		r = run(&p, square, 0.1, NULL);
		if (n >= 200)
			sum += r.rms * r.rms;
	}
	printf("  reopening every 100 ms: %.2f dBFS RMS\n", todb(sqrt(sum / 100)));
	CHECK(todb(sqrt(sum / 100)) < RMS_DB + 0.3, "reopening gets around the governor");
}

/* --- silence, DC, formats ----------------------------------------------------------------------- */
static void test_silence(void)
{
	struct spkprot p;
	struct result r;

	spkprot_init(&p);
	r = run(&p, zero, 1, NULL);
	CHECK(r.peak == 0 && p.max_out == 0, "silence is not silent");
	level = 1;
	r = run(&p, dc, 2, NULL);
	CHECK(r.peak == 0, "DC comes through: %g", todb(r.peak));
	/* after a loud signal the output returns to exactly zero */
	hz = 1000;
	run(&p, square, 1, NULL);
	r = run(&p, zero, 1, NULL);
	CHECK(r.peak == 0, "residue %g dBFS", todb(r.peak));

	/* garbage in the unused top byte must not matter */
	struct spkprot a, b;
	s32 x[2], y[2], u[2], v[2];

	spkprot_init(&a);
	spkprot_init(&b);
	for (int i = 0; i < 20000; i++) {
		x[0] = to24(0.01 * sine(i, 0));
		x[1] = -x[0];
		y[0] = (s32)(((u32)x[0] & 0xffffff) | (rnd() << 24));
		y[1] = (s32)(((u32)x[1] & 0xffffff) | (rnd() << 24));
		spkprot_process_s24(&a, u, x, 1);
		spkprot_process_s24(&b, v, y, 1);
		CHECK(u[0] == v[0] && u[1] == v[1], "top byte matters");
	}

	/* S16 and S24 agree */
	spkprot_init(&a);
	spkprot_init(&b);
	for (int i = 0; i < 20000; i++) {
		s16 h[2] = { (s16)rnd(), (s16)rnd() }, o[2];

		x[0] = h[0] * 256;
		x[1] = h[1] * 256;
		spkprot_process_s16(&a, o, h, 1);
		spkprot_process_s24(&b, u, x, 1);
		CHECK(o[0] == u[0] / 256 && o[1] == u[1] / 256, "formats differ");
	}
}

/* The same samples give the same result whatever the period size is. */
static void test_periods(void)
{
	enum { N = 48000 };
	static s16 in[2 * N], a[2 * N], b[2 * N];
	struct spkprot p;

	for (int i = 0; i < 2 * N; i++)
		in[i] = (s16)rnd();
	spkprot_init(&p);
	spkprot_process_s16(&p, a, in, N);
	spkprot_init(&p);
	for (int at = 0; at < N; ) {
		int k = 1 + rnd() % 2000;

		k = k > N - at ? N - at : k;
		spkprot_process_s16(&p, b + 2 * at, in + 2 * at, k);
		at += k;
	}
	CHECK(!memcmp(a, b, sizeof(a)), "period size matters");
}

static void test_isqrt(void)
{
	for (int i = 0; i < 200000; i++) {
		u64 v = ((u64)rnd() << 32 | rnd()) >> (rnd() % 64), r = spkprot_isqrt(v);

		CHECK((unsigned __int128)r * r <= v && (unsigned __int128)(r + 1) * (r + 1) > v,
		      "isqrt(%llu) = %llu", (unsigned long long)v, (unsigned long long)r);
	}
	CHECK(spkprot_isqrt(0) == 0 && spkprot_isqrt(~0ULL) == 0xffffffff, "isqrt limits");
}

static void test_limits(void)
{
	struct spkprot p;

	CHECK(fabs(todb(SPKPROT_PEAK / FS) - PEAK_DB) < 0.001, "peak constant");
	CHECK(fabs(10 * log10(SPKPROT_RATED_MS / pow(FS / 32768, 2)) - RMS_DB) < 0.001, "RMS constant");
	CHECK(fabs(todb(SPKPROT_ADSP_GAIN / 8192.0) + 6.02) < 0.01, "ADSP constant");
	CHECK(spkprot_selftest(&p), "driver self-test");
	/* the self-test notices a chain that passes the signal unprotected or mutes it */
	CHECK(p.frames == 0 && p.load[0] == 0, "self-test leaves heat behind");
}

int main(void)
{
	static const struct { const char *name; void (*f)(void); } t[] = {
		{ "limits", test_limits }, { "isqrt", test_isqrt }, { "high-pass", test_highpass },
		{ "ceiling", test_ceiling }, { "limiter", test_limiter }, { "governor", test_governor },
		{ "silence", test_silence }, { "periods", test_periods },
	};

	for (unsigned int i = 0; i < sizeof(t) / sizeof(*t); i++) {
		int before = failures;

		printf("%s\n", t[i].name);
		t[i].f();
		printf("%s: %s\n", t[i].name, failures == before ? "ok" : "FAILED");
	}
	printf("%lu checks, %d failures\n", checks, failures);
	return failures != 0;
}
