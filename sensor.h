/*
 *  Uncompressed pictures of a camera to YUV 4:2:0. The filters cine and ser have
 *  the same sensor.h and sensor.c; the rest of each reads its format. None of these
 *  files depends on GPAC or emscripten.
 *
 *  Copyright (c) 2026 Bevara Technologies, LLC
 *
 *  This library is free software; you can redistribute it and/or modify it under
 *  the terms of the GNU Lesser General Public License as published by the Free
 *  Software Foundation; either version 2.1 of the License, or (at your option) any
 *  later version. It comes without any warranty. See the file LICENCE.
 */

#ifndef _SENSOR_H_
#define _SENSOR_H_

#include <stddef.h>
#include <stdint.h>

#define MOVIE_OK             0
#define MOVIE_ERR_MEMORY    -1
#define MOVIE_ERR_BITSTREAM -2
#define MOVIE_ERR_VARIANT   -3   /* a variant of the format not handled here */

#define MOVIE_MAX_SIDE 16384

typedef enum { SENSOR_GREY = 0, SENSOR_BAYER, SENSOR_RGB, SENSOR_BGR } SensorKind;
typedef enum
{
	CURVE_NONE = 0,  /* the samples are ready to be shown */
	CURVE_709,       /* they are linear: they get the curve of BT.709 */
	CURVE_SQUARE     /* they are close to the square root of the light */
} SensorCurve;

typedef struct
{
	int width, height;
	SensorKind kind;
	int red_x, red_y;    /* where the first red is, 0 or 1, for SENSOR_BAYER */
	double black, white;
	double red, blue;    /* white balance */
	SensorCurve curve;
} Sensor;

typedef struct
{
	const uint8_t *data;
	size_t size;
	Sensor sensor;
	unsigned int frames;
	unsigned int rate, scale; /* frames in a second: rate / scale */

	/* of each format */
	size_t offsets, stride, frame;
	int bits, big_endian, bottom_up;
} Movie;

/* These two are what each filter has of its own. data stays where it is. */
int movie_open(Movie *m, const uint8_t *data, size_t size);
/* samples: width x height, x 3 for RGB and BGR; top row first */
int movie_frame(const Movie *m, unsigned int i, uint16_t *samples);

/* yuv: width x height x 3 / 2 bytes, both sides made even by leaving out the last
 * column or row */
int sensor_develop(const Sensor *s, const uint16_t *samples, uint8_t *yuv);

#endif
