/*
 *  SER, the videos of astronomers (Lucam Recorder, FireCapture, SharpCap...) - see
 *  sensor.h. C library only.
 */

#include <string.h>

#include "sensor.h"

#define HEADER 178

static uint32_t u16(const uint8_t *p) { return p[0] | (uint32_t)p[1] << 8; }
static uint32_t u32(const uint8_t *p) { return u16(p) | u16(p + 2) << 16; }
static uint64_t u64(const uint8_t *p) { return u32(p) | (uint64_t)u32(p + 4) << 32; }

int movie_open(Movie *m, const uint8_t *data, size_t size)
{
	Sensor *s = &m->sensor;
	uint32_t color, depth, said;
	size_t rest;

	memset(m, 0, sizeof(*m));
	if (size < HEADER || memcmp(data, "LUCAM-RECORDER", 14))
		return MOVIE_ERR_BITSTREAM;
	m->data = data;
	m->size = size;
	color = u32(data + 18);
	/* the field says LittleEndian, but the first program to write it meant the
	 * opposite, and the others have followed */
	m->big_endian = u32(data + 22) != 0;
	s->width = (int)u32(data + 26);
	s->height = (int)u32(data + 30);
	depth = u32(data + 34);
	said = u32(data + 38);
	if (s->width < 4 || s->width > MOVIE_MAX_SIDE || s->height < 4 || s->height > MOVIE_MAX_SIDE || depth < 1 || depth > 16)
		return MOVIE_ERR_BITSTREAM;
	if (color == 0)
		s->kind = SENSOR_GREY;
	else if (color >= 8 && color <= 11)
	{
		/* RGGB, GRBG, GBRG, BGGR */
		s->kind = SENSOR_BAYER;
		s->red_x = color == 9 || color == 11;
		s->red_y = color == 10 || color == 11;
	}
	else if (color == 100 || color == 101)
		s->kind = color == 100 ? SENSOR_RGB : SENSOR_BGR;
	else
		return MOVIE_ERR_VARIANT; /* sensors with cyan, yellow and magenta */
	m->bits = depth <= 8 ? 8 : 16;
	s->red = s->blue = 1;
	m->stride = (size_t)s->width * (s->kind >= SENSOR_RGB ? 3 : 1) * (size_t)(m->bits / 8);
	m->frame = m->stride * (size_t)s->height;
	rest = (size - HEADER) / m->frame;
	/* a recording that was interrupted may not know how many it has */
	m->frames = (unsigned int)(said && said < rest ? said : rest > 0x7FFFFFFF ? 0x7FFFFFFF : rest);
	if (!m->frames)
		return MOVIE_ERR_BITSTREAM;

	s->white = (double)((1u << depth) - 1);
	if (depth > 8 && depth < 16)
	{
		/* some programs move the samples up to the 16 bits: the first picture tells */
		const uint8_t *p = data + HEADER, *end = p + m->frame;
		for (; p < end; p += 2)
			if ((m->big_endian ? (uint32_t)p[0] << 8 | p[1] : u16(p)) > s->white)
			{
				s->white = 65535;
				break;
			}
	}

	m->rate = 25;
	m->scale = 1;
	/* the dates of the pictures, in 0.1 microsecond, are after them */
	rest = HEADER + m->frame * m->frames;
	if (m->frames > 1 && m->frames == said && (size - rest) / 8 >= m->frames)
	{
		const uint64_t a = u64(data + rest), b = u64(data + rest + 8 * (size_t)(m->frames - 1));
		if (b > a)
		{
			const double rate = 1e7 * (m->frames - 1) / (double)(b - a);
			if (rate >= 1 && rate <= 240)
			{
				m->rate = (unsigned int)(rate * 1000 + 0.5);
				m->scale = 1000;
			}
		}
	}
	return MOVIE_OK;
}

int movie_frame(const Movie *m, unsigned int i, uint16_t *samples)
{
	const uint8_t *in = m->data + HEADER + m->frame * i;
	const size_t n = m->frame / (size_t)(m->bits / 8);
	size_t x;
	if (i >= m->frames)
		return MOVIE_ERR_BITSTREAM;
	if (m->bits == 8)
		for (x = 0; x < n; x++)
			samples[x] = in[x];
	else
		for (x = 0; x < n; x++)
			samples[x] = (uint16_t)(m->big_endian ? (uint32_t)in[2 * x] << 8 | in[2 * x + 1] : u16(in + 2 * x));
	return MOVIE_OK;
}
