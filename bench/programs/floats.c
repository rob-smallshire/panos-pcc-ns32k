/* Floating point: a set of Mandelbrot, planets, and the series and functions of Whetstone's kind */
#include "bench.h"
#ifndef __PCC__
extern double sqrt(), sin(), exp();
#endif

int mandel()
{
	int x, y, n, all = 0;
	double a, b, cr, ci, t;

	for (y = 0; y < 12; y++)
		for (x = 0; x < 16; x++) {
			cr = x / 6.0 - 2.0;
			ci = y / 6.0 - 1.0;
			a = b = 0;
			for (n = 0; n < 30 && a * a + b * b < 4.0; n++) {
				t = a * a - b * b + cr;
				b = 2.0 * a * b + ci;
				a = t;
			}
			all += n;
		}
	return all;
}

struct body {
	double x, y, z, vx, vy, vz, mass;
};
static struct body bodies[4];

int planets(steps)
int steps;
{
	int i, j;
	double dx, dy, dz, d, m;

	for (i = 0; i < 4; i++) {
		bodies[i].x = i * 3.0;
		bodies[i].y = i * i;
		bodies[i].z = 1.0 - i;
		bodies[i].vx = bodies[i].vy = bodies[i].vz = 0;
		bodies[i].mass = 4.0 - i;
	}
	while (steps--) {
		for (i = 0; i < 4; i++)
			for (j = i + 1; j < 4; j++) {
				dx = bodies[i].x - bodies[j].x;
				dy = bodies[i].y - bodies[j].y;
				dz = bodies[i].z - bodies[j].z;
				d = dx * dx + dy * dy + dz * dz;
				m = 0.01 / (d * sqrt(d));
				bodies[i].vx -= dx * bodies[j].mass * m;
				bodies[i].vy -= dy * bodies[j].mass * m;
				bodies[i].vz -= dz * bodies[j].mass * m;
				bodies[j].vx += dx * bodies[i].mass * m;
				bodies[j].vy += dy * bodies[i].mass * m;
				bodies[j].vz += dz * bodies[i].mass * m;
			}
		for (i = 0; i < 4; i++) {
			bodies[i].x += 0.01 * bodies[i].vx;
			bodies[i].y += 0.01 * bodies[i].vy;
			bodies[i].z += 0.01 * bodies[i].vz;
		}
	}
	return (int)(bodies[0].x * 1000000.0);
}

int series(n)
int n;
{
	double s = 0;
	int i;

	for (i = 1; i <= n; i++)
		s += sin(i * 0.1) * exp(-i * 0.01);
	return (int)(s * 10000.0);
}

int main()
{
	int n;

	START
	n = mandel();
	REPORT("mandelbrot", 1, n)
	START
	n = planets(20);
	REPORT("planets", 20, n)
	START
	n = series(300);
	REPORT("functions", 300, n)
	return 0;
}
