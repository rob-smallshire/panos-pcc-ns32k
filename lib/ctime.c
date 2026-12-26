/*
 * <time.h>, but for strftime. Panos's clock counts hundredths of a second from the start of 1900, and Panos refuses
 * years after 1999. If the clock hasn't been set, time() gives -1. There are no time zones: local time is all there is.
 */
#include <panos.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#define EPOCH 2208988800u	/* seconds from 1900 to 1970 */
#define DAY 86400

time_t time(time_t *where)
{
	struct BTim now;
	time_t t = -1;

	if (BinaryTime(&now) >= 0)
		t = (time_t)((unsigned int)(*(unsigned long long *)&now / 100) - EPOCH);
	if (where)
		*where = t;
	return t;
}

/* The BBC Micro's own TIME, which runs whether or not Panos's clock is set */
clock_t clock(void)
{
	unsigned int block[2];

	OSWord(1, block);
	return (clock_t)(block[0] & 0x7fffffff);
}

double difftime(time_t a, time_t b)
{
	return (double)a - (double)b;
}

static int leap(int year)
{
	return year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
}

static const short before[12] = { 0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334 };

/* Days from 1970 to the start of a year */
static int days(int year)
{
	year--;
	return year * 365 + year / 4 - year / 100 + year / 400 - 719162;
}

struct tm *gmtime(const time_t *when)
{
	static struct tm tm;
	int day = *when / DAY, second = *when % DAY, year;

	if (second < 0) {
		second += DAY;
		day--;
	}
	tm.tm_hour = second / 3600;
	tm.tm_min = second / 60 % 60;
	tm.tm_sec = second % 60;
	tm.tm_wday = (day + 25567 + 1) % 7;		/* 1 January 1900 was a Monday */
	if (tm.tm_wday < 0)
		tm.tm_wday += 7;
	for (year = 1970 + day / 365 + 1; days(year) > day; year--)
		;
	tm.tm_year = year - 1900;
	tm.tm_yday = day - days(year);
	for (tm.tm_mon = 11; ; tm.tm_mon--) {
		day = before[tm.tm_mon] + (tm.tm_mon > 1 && leap(year));
		if (day <= tm.tm_yday)
			break;
	}
	tm.tm_mday = tm.tm_yday - day + 1;
	tm.tm_isdst = 0;
	return &tm;
}

struct tm *localtime(const time_t *when)
{
	return gmtime(when);
}

time_t mktime(struct tm *tm)
{
	int year = tm->tm_year + 1900 + tm->tm_mon / 12, month = tm->tm_mon % 12, day;
	long long t;
	time_t result;

	if (month < 0) {
		month += 12;
		year--;
	}
	if (year < 1901 || year > 2038)
		return -1;
	day = days(year) + before[month] + (month > 1 && leap(year));
	t = ((long long)day + tm->tm_mday - 1) * DAY + (long long)tm->tm_hour * 3600 + (long long)tm->tm_min * 60 + tm->tm_sec;
	result = (time_t)t;
	if (result != t)
		return -1;
	*tm = *gmtime(&result);
	return result;
}

char *asctime(const struct tm *tm)
{
	static char text[40];

	sprintf(text, "%.3s %.3s%3d %.2d:%.2d:%.2d %d\n", "SunMonTueWedThuFriSat" + tm->tm_wday * 3,
	    "JanFebMarAprMayJunJulAugSepOctNovDec" + tm->tm_mon * 3, tm->tm_mday, tm->tm_hour, tm->tm_min, tm->tm_sec,
	    tm->tm_year + 1900);
	return text;
}

char *ctime(const time_t *when)
{
	return asctime(localtime(when));
}
