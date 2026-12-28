/*
 *  Uncompressed pictures of a camera to YUV 4:2:0 - see sensor.h. C library only.
 *
 *  The two colours that each place of a sensor lacks are interpolated as in H. S.
 *  Malvar, L. He and R. Cutler, "High-quality linear interpolation for demosaicing of
 *  Bayer-patterned color images", 2004.
 */

#include "sensor.h"

#include <math.h>
#include <stdlib.h>

#define PAD 4 /* at both ends of the rows: the filter looks two places away */
#define STEPS 4096

static void load(const Sensor *s, const float *linear, const uint16_t *in, int y, float *out)
{
	const int w = s->width, red_row = (y & 1) == s->red_y;
	const float gain[2] = {
		(float)(red_row && !s->red_x ? s->red : !red_row && s->red_x ? s->blue : 1),
		(float)(red_row && s->red_x ? s->red : !red_row && !s->red_x ? s->blue : 1)};
	int x;
	for (x = 0; x < w; x++)
	{
		const float v = linear[in[x]] * gain[x & 1];
		out[x] = v > 1 ? 1 : v; /* where the sensor is full, white stays white */
	}
	for (x = 1; x <= PAD; x++)
	{
		/* mirrored around the last place, which keeps the colours in order */
		out[-x] = out[x < w ? x : x & 1];
		out[w - 1 + x] = out[w - 1 - x >= 0 ? w - 1 - x : (w - 1 + x) & 1];
	}
}

/* `a` to `e`: five rows, `c` being the one to fill. `first`: where the colour that
 * the row has is. */
static void interpolate(const float *a, const float *b, const float *c, const float *d, const float *e, int first, int w, float *own, float *green, float *other)
{
	int x;
	for (x = first; x < w; x += 2)
	{
		const float far = a[x] + e[x] + c[x - 2] + c[x + 2], corners = b[x - 1] + b[x + 1] + d[x - 1] + d[x + 1];
		own[x] = c[x];
		green[x] = (4 * c[x] - far + 2 * (b[x] + d[x] + c[x - 1] + c[x + 1])) * (1 / 8.f);
		other[x] = (6 * c[x] - 1.5f * far + 2 * corners) * (1 / 8.f);
	}
	for (x = !first; x < w; x += 2)
	{
		const float corners = b[x - 1] + b[x + 1] + d[x - 1] + d[x + 1], rows = a[x] + e[x], sides = c[x - 2] + c[x + 2];
		green[x] = c[x];
		own[x] = (5 * c[x] - corners - sides + 0.5f * rows + 4 * (c[x - 1] + c[x + 1])) * (1 / 8.f);
		other[x] = (5 * c[x] - corners - rows + 0.5f * sides + 4 * (b[x] + d[x])) * (1 / 8.f);
	}
}

static int step(float v)
{
	return !(v > 0) ? 0 : v >= 1 ? STEPS : (int)(v * STEPS + 0.5f);
}

static uint8_t byte(float v)
{
	return (uint8_t)(v + 0.5f); /* never out of range: the curve is not */
}

int sensor_develop(const Sensor *s, const uint16_t *samples, uint8_t *yuv)
{
	const int w = s->width, h = s->height, width = w & ~1, height = h & ~1, bayer = s->kind == SENSOR_BAYER;
	const size_t line = (size_t)w + 2 * PAD, row = (size_t)w * (s->kind >= SENSOR_RGB ? 3 : 1);
	uint8_t *luma = yuv, *cb = yuv + (size_t)width * height, *cr = cb + (size_t)width * height / 4;
	float *memory = malloc((line * 11 + 65536 + STEPS + 1) * sizeof(float)), *rows[5], *rgb[2][3], *linear, *curve;
	const double range = s->white > s->black ? s->white - s->black : 1;
	int x, y, i;

	if (!memory)
		return MOVIE_ERR_MEMORY;
	for (i = 0; i < 5; i++)
		rows[i] = memory + line * i + PAD;
	for (i = 0; i < 6; i++)
		rgb[i / 3][i % 3] = memory + line * (5 + i);
	linear = memory + line * 11;
	curve = linear + 65536;
	for (i = 0; i < 65536; i++)
	{
		double v = (i - s->black) / range;
		v = v < 0 ? 0 : v > 1 ? 1 : v;
		linear[i] = (float)(s->curve == CURVE_SQUARE ? v * v : v);
	}
	for (i = 0; i <= STEPS; i++)
	{
		const float v = (float)i / STEPS;
		curve[i] = s->curve == CURVE_NONE ? v : v < 0.018f ? 4.5f * v : 1.099f * powf(v, 0.45f) - 0.099f;
	}

	if (s->kind == SENSOR_GREY)
	{
		uint8_t *tone = malloc(65536);
		if (!tone)
		{
			free(memory);
			return MOVIE_ERR_MEMORY;
		}
		for (i = 0; i < 65536; i++)
			tone[i] = byte(16 + 219 * curve[step(linear[i])]);
		for (y = 0; y < height; y++)
			for (x = 0; x < width; x++)
				*luma++ = tone[samples[y * row + x]];
		for (i = 0; i < width * height / 2; i++)
			cb[i] = 128;
		free(tone);
		free(memory);
		return MOVIE_OK;
	}

#define ROW(n) ((n) < 0 ? -(n) : (n) >= h ? 2 * h - 2 - (n) : (n))
	if (bayer)
		for (i = -2; i < 2; i++)
			load(s, linear, samples + ROW(i) * row, ROW(i), rows[i + 3]);
	for (y = 0; y < height; y++)
	{
		float **now = rgb[y & 1];
		if (bayer)
		{
			float *oldest = rows[0];
			const int red_row = (y & 1) == s->red_y;
			for (i = 0; i < 4; i++)
				rows[i] = rows[i + 1];
			rows[4] = oldest;
			load(s, linear, samples + ROW(y + 2) * row, ROW(y + 2), rows[4]);
			interpolate(rows[0], rows[1], rows[2], rows[3], rows[4], red_row ? s->red_x : !s->red_x, w,
			            now[red_row ? 0 : 2], now[1], now[red_row ? 2 : 0]);
		}
		else
		{
			const uint16_t *in = samples + y * row;
			const int red = s->kind == SENSOR_RGB ? 0 : 2;
			for (x = 0; x < width; x++, in += 3)
			{
				now[0][x] = linear[in[red]] * (float)s->red;
				now[1][x] = linear[in[1]];
				now[2][x] = linear[in[2 - red]] * (float)s->blue;
			}
		}
		for (x = 0; x < width; x++)
		{
			for (i = 0; i < 3; i++)
				now[i][x] = curve[step(now[i][x])];
			*luma++ = byte(16 + 219 * (0.2126f * now[0][x] + 0.7152f * now[1][x] + 0.0722f * now[2][x]));
		}
		if (!(y & 1))
			continue;
		for (x = 0; x < width; x += 2)
		{
			float c[3], l;
			for (i = 0; i < 3; i++)
				c[i] = 0.25f * (rgb[0][i][x] + rgb[0][i][x + 1] + rgb[1][i][x] + rgb[1][i][x + 1]);
			l = 0.2126f * c[0] + 0.7152f * c[1] + 0.0722f * c[2];
			*cb++ = byte(128 + 224 * (c[2] - l) / 1.8556f);
			*cr++ = byte(128 + 224 * (c[0] - l) / 1.5748f);
		}
	}
	free(memory);
	return MOVIE_OK;
}
