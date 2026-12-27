/* Panos's procedures by panos.h: each kind of argument, result and record */
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <panos.h>

/* From tools/make-panos-h.py, as panos.h doesn't have these */
void XBinaryTimeOfStandardTime(struct BTim *BinaryTime, const char *STime, unsigned STimeLength) __attribute__((stdcall));
unsigned XCardinalToString(char *ResultString, unsigned ResultStringSize, unsigned Number, unsigned TheBase) __attribute__((stdcall));
void XCloseStream(unsigned Stream) __attribute__((stdcall));
unsigned XGetGlobalString(char *GlobalStringValue, unsigned GlobalStringValueSize, const char *GlobalStringName, unsigned GlobalStringNameLength) __attribute__((stdcall));
unsigned XGetNumberOfValues(const char *ArgName, unsigned ArgNameLength, int Handle) __attribute__((stdcall));
int XMatch(const char *Wild, unsigned WildLength, const char *Name, unsigned NameLength) __attribute__((stdcall));
int XStringToInteger(const char *SourceString, unsigned SourceStringLength) __attribute__((stdcall));

#define S(text) text, sizeof text - 1
#define MARK 0x5A5A5A5A

static char b1[100], b2[100], b3[300];
static unsigned n1, n2, n3;
static int failures;

static int ok(const char *what, int status)
{
	if (status < 0) {
		printf("%s: error %08X\n", what, (unsigned)status);
		failures++;
	}
	return status;
}

static void text(const char *what, const char *buffer, unsigned length)
{
	printf("%s: %u \"%.*s\"\n", what, length, (int)length, buffer);
}

static void strings(void)
{
	int number, truth;
	unsigned cardinal;

	ok("GetGlobalString", GetGlobalString(b1, sizeof b1, &n1, S("Sys$Version")));
	text("version", b1, n1);
	n1 = XGetGlobalString(b1, 100, S("Sys$Version"));
	text("X version", b1, n1);
	ok("IntegerToString", IntegerToString(b1, 100, &n1, -1234, 10));
	text("integer", b1, n1);
	text("X cardinal", b1, XCardinalToString(b1, 100, 255, 16));
	ok("StringToInteger", StringToInteger(&number, S("-567")));
	ok("StringToCardinal", StringToCardinal(&cardinal, S("16_FF")));
	ok("StringToBoolean", StringToBoolean(&truth, S("true")));
	printf("%d %u %d %d\n", number, cardinal, truth != 0, XStringToInteger(S("89")));
	ok("Match", Match(&truth, S("*-mod"), S("Fred-mod")));
	ok("Replace", Replace(b1, 100, &n1, S("*-mod"), S("Fred-mod"), S("*-mud")));
	text(truth ? "match" : "no match", b1, n1);
	number = GetErrorMessage(b1, 100, &n1, b2, 100, &n2, b3, 300, &n3, LoadFile(S("nosuch-dat"), 100, b3));
	text("detected by", b1, n1);
	text("called", b2, n2);
	text("error", b3, n3);
}

static void arguments(void)
{
	int handle, present, value;

	text("Name", b1, Name(b1, 100));
	text("Arguments", b1, Arguments(b1, 100));
	ok("DecodeInit", DecodeInit(&handle, S("Source/A,Size/K/C"), S("prog -size 42")));
	ok("GetStringArg", GetStringArg(b1, 100, &n1, S("Source"), 1, handle));
	text("Source", b1, n1);
	ok("GetPresence", GetPresence(&present, S("Size"), handle));
	ok("GetCardinalArg", GetCardinalArg(&n2, S("Size"), 1, handle));
	printf("%d %u %u\n", present != 0, n2, XGetNumberOfValues(S("Source"), handle));
	ok("DecodeEnd", DecodeEnd(handle));
	value = SwitchRequired(S("Nosuch"), 0, 1);
	printf("switch %d %d\n", value != 0, SwitchRequired(S("Nosuch"), 0, 0) != 0);
}

static void times(void)
{
	struct BTim when, now;

	ok("BinaryTimeOfTextualTime", BinaryTimeOfTextualTime(&when, S("16 May 84 20:54:19")));
	ok("StandardTimeOfBinaryTime", StandardTimeOfBinaryTime(b1, 100, &n1, &when));
	text("standard", b1, n1);
	XBinaryTimeOfStandardTime(&now, S("1984-05-16 20:54:19.21"));
	printf("%u hundredths later\n", now.Low - when.Low);
	/* The clock may not have been set. time is this library's, which differs from Time only in its capital */
	ok("SetBinaryTime", SetBinaryTime(&when));
	ok("BinaryTime", BinaryTime(&now));
	printf("now %d %d\n", now.High == when.High && now.Low - when.Low < 6000, (int)time(NULL) / 100);
	n1 = 0;
	ok("Time", Time(b1, 100, &n1));
	text("time", b1, n1 > 5 ? 5 : n1);
}

static void store(void)
{
	struct { struct StoreInfo info; int mark; } s;
	void *block;

	s.mark = MARK;
	ok("GetStoreInformation", GetStoreInformation(&s.info));
	printf("store %d %d\n", s.mark == MARK, s.info.Free >= s.info.LargestFree && s.info.Size > s.info.Free);
	ok("Allocate", Allocate(&block, 1000));
	printf("allocated %d\n", (char *)block > (char *)s.info.Heap && (char *)block < (char *)CurrentHeapEnd);
	ok("Deallocate", Deallocate(block));
}

static void files(void)
{
	struct { struct FileData info; int mark1; struct BTim date; int mark2; } f;
	struct { struct IOCapabilities io; int mark; } c;
	struct { struct InfoRec info; int mark; } e;
	int stream, handle, count, i, found;

	ok("SaveFile", SaveFile(S("apitest-dat"), 12, "Hello, Panos"));
	f.mark1 = f.mark2 = MARK;
	printf("kind %d, ", ok("GetFileInformation", GetFileInformation(&f.info, &f.date, S("apitest-dat"))));
	printf("length %u, %d %d\n", f.info.Length, f.mark1 == MARK, f.mark2 == MARK);
	ok("LoadFile", LoadFile(S("apitest-dat"), 100, b1));
	text("loaded", b1, 12);
	stream = ok("FindInput", FindInput(S("apitest-dat")));
	ok("SetFileOffset", SetFileOffset(stream, 7));
	ok("SBlockRead", SBlockRead(&n1, stream, 5, b1));
	text("read", b1, n1);
	ok("GetFileOffset", GetFileOffset(&n2, stream));
	printf("offset %u, end %d\n", n2, EndOfFile(stream) != 0);
	c.io.Operations = c.io.Width = c.io.Height = MARK;
	c.mark = MARK;
	ok("StreamType", StreamType(&c.io, stream));
	printf("file: operations %x %d %d %d\n", c.io.Operations, c.io.Width != MARK, c.io.Height != MARK, c.mark == MARK);
	XCloseStream(stream);
	count = ok("InitDirRead", InitDirRead(&handle, S("dfs::0"), 1, 0, S("")));
	for (i = 1, found = 0; i <= count; i++) {
		e.mark = MARK;
		if (GetDirEntry(b1, 100, &n1, &e.info, i, handle) >= 0 && XMatch(S("*apitest-dat"), b1, n1))
			found = e.info.File.Length == 12 && !e.info.IsDirectory && e.mark == MARK;
	}
	printf("directory %d %d\n", count > 0, found);
	ok("EndDirRead", EndDirRead(handle));
	ok("PhysicalFileName", PhysicalFileName(b1, 100, &n1, b2, 100, &n2, S("dfs::0.apitest-dat")));
	text("filing system", b1, n1);
	text("physical", b2, n2);
	ok("DeleteFile", DeleteFile(S("apitest-dat")));
	printf("deleted %d\n", GetFileInformation(&f.info, &f.date, S("apitest-dat")) < 0);
}

int main(void)
{
	unsigned x, y;
	int carry, i;
	struct BTim now;
	/* declared again, it must still be known to remove its own arguments, or this would use up the stack */
	extern int BinaryTime(struct BTim *);

	for (i = 0; i < 100000; i++)
		BinaryTime(&now);	/* an error if the clock isn't set, which doesn't matter here */
	printf("declared again %d\n", i);
	strings();
	arguments();
	times();
	store();
	files();
	ok("OSByte", OSByte(&x, &y, &carry, 0, 1, 0));
	printf("host %d\n", x < 32);
	printf("%d failures\n", failures);
	return 0;
}
