/* strftime, in the C locale */
#include <stdio.h>
#include <string.h>
#include <time.h>

static const char *const days[] = { "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday" };
static const char *const months[] = { "January", "February", "March", "April", "May", "June", "July", "August",
	"September", "October", "November", "December" };

size_t strftime(char *to, size_t size, const char *format, const struct tm *tm)
{
	char text[40];
	const char *s;
	size_t used = 0, n;
	int hour = tm->tm_hour % 12 ? tm->tm_hour % 12 : 12;

	for (; *format; format++) {
		s = text;
		if (*format != '%') {
			text[0] = *format;
			text[1] = 0;
		} else switch (*++format) {
		case 'a': sprintf(text, "%.3s", days[tm->tm_wday]); break;
		case 'A': s = days[tm->tm_wday]; break;
		case 'b':
		case 'h': sprintf(text, "%.3s", months[tm->tm_mon]); break;
		case 'B': s = months[tm->tm_mon]; break;
		case 'c': strftime(text, sizeof text, "%a %b %e %H:%M:%S %Y", tm); break;
		case 'C': sprintf(text, "%02d", (tm->tm_year + 1900) / 100); break;
		case 'd': sprintf(text, "%02d", tm->tm_mday); break;
		case 'x':
		case 'D': strftime(text, sizeof text, "%m/%d/%y", tm); break;
		case 'e': sprintf(text, "%2d", tm->tm_mday); break;
		case 'F': strftime(text, sizeof text, "%Y-%m-%d", tm); break;
		case 'H': sprintf(text, "%02d", tm->tm_hour); break;
		case 'I': sprintf(text, "%02d", hour); break;
		case 'j': sprintf(text, "%03d", tm->tm_yday + 1); break;
		case 'm': sprintf(text, "%02d", tm->tm_mon + 1); break;
		case 'M': sprintf(text, "%02d", tm->tm_min); break;
		case 'n': s = "\n"; break;
		case 'p': s = tm->tm_hour < 12 ? "AM" : "PM"; break;
		case 'r': strftime(text, sizeof text, "%I:%M:%S %p", tm); break;
		case 'R': strftime(text, sizeof text, "%H:%M", tm); break;
		case 'S': sprintf(text, "%02d", tm->tm_sec); break;
		case 't': s = "\t"; break;
		case 'X':
		case 'T': strftime(text, sizeof text, "%H:%M:%S", tm); break;
		case 'u': sprintf(text, "%d", tm->tm_wday ? tm->tm_wday : 7); break;
		case 'U': sprintf(text, "%02d", (tm->tm_yday + 7 - tm->tm_wday) / 7); break;
		case 'w': sprintf(text, "%d", tm->tm_wday); break;
		case 'W': sprintf(text, "%02d", (tm->tm_yday + 7 - (tm->tm_wday + 6) % 7) / 7); break;
		case 'y': sprintf(text, "%02d", tm->tm_year % 100); break;
		case 'Y': sprintf(text, "%d", tm->tm_year + 1900); break;
		case 'Z': s = ""; break;		/* no time zones */
		case '%': s = "%"; break;
		case 0: format--; s = ""; break;
		default: s = ""; break;
		}
		n = strlen(s);
		if (used + n >= size)
			return 0;
		memcpy(to + used, s, n);
		used += n;
	}
	if (size)
		to[used] = 0;
	return used;
}
