/* Directories, on ADFS, and what a DFS floppy says, which has none */
#include <dirent.h>
#include <errno.h>
#include <panos.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static const char *problem(void)
{
	switch (errno) {
	case ENOENT: return "ENOENT";
	case EEXIST: return "EEXIST";
	case ENOTDIR: return "ENOTDIR";
	case ENOTEMPTY: return "ENOTEMPTY";
	case EINVAL: return "EINVAL";
	case EBUSY: return "EBUSY";
	case EPERM: return "EPERM";
	case ERANGE: return "ERANGE";
	case ENAMETOOLONG: return "ENAMETOOLONG";
	default: return "another error";
	}
}

static void say(const char *what, const char *name, int result)
{
	printf("%s '%s': %s\n", what, name, result == 0 ? "ok" : problem());
	errno = 0;
}
#define TRY(function, name) say(#function, name, function(name))
#define MAKE(name) say("mkdir", name, mkdir(name, 0777))

static void file(const char *name)
{
	FILE *f = fopen(name, "w");

	if (f == NULL) {
		printf("can't make %s\n", name);
		return;
	}
	fputs("hello", f);
	fclose(f);
}

static void list(const char *name)
{
	DIR *dir = opendir(name);
	struct dirent *entry;
	int count = 0;

	if (dir == NULL) {
		say("opendir", name, -1);
		return;
	}
	printf("%s:", name);
	while ((entry = readdir(dir)) != NULL)
		printf(" %s%s", entry->d_name, entry->d_type == DT_DIR ? "/" : entry->d_type == DT_REG ? "" : "?");
	rewinddir(dir);
	while (readdir(dir) != NULL)
		count++;
	printf(" (%d)\n", count);
	if (closedir(dir))
		printf("closedir failed\n");
}

static void about(const char *name)
{
	struct stat st;

	if (stat(name, &st)) {
		say("stat", name, -1);
		return;
	}
	if (S_ISDIR(st.st_mode))
		printf("stat '%s': directory\n", name);
	else
		printf("stat '%s': %s of %ld bytes, date %s\n", name, S_ISREG(st.st_mode) ? "file" : "?", st.st_size,
		    st.st_mtime == 0 ? "unknown" : st.st_mtime >= 536155200 && st.st_mtime < 536241600 ? "28 Dec 1986" : "wrong");
}

static void where(void)
{
	char path[100];

	printf("in %s\n", getcwd(path, sizeof path) ? path : problem());
}

static unsigned available(void)
{
	struct StoreInfo store;

	return GetStoreInformation(&store) < 0 ? 0 : store.Free;
}

int main(void)
{
	struct BTim when;
	unsigned before;
	char small[14], *own;
	FILE *f;
	int i;

	BinaryTimeOfStandardTime(&when, "1986-12-28 12:00:00.00", 22);
	SetBinaryTime(&when);
	TRY(chdir, "adfs::0.$");
	MAKE("dirtest");
	TRY(chdir, "dirtest");
	where();
	say("getcwd", "a small array", getcwd(small, sizeof small) ? 0 : -1);
	own = getcwd(NULL, 0);
	printf("%s\n", own);
	free(own);
	MAKE("robots");
	MAKE("robots");
	MAKE("nosuch.robots");
	MAKE("robots-py");
	MAKE("robots.old");
	file("robots.tracker-py");
	file("robots.Corners-py");
	file("robots.notes");
	file("robots.notes-txt");
	MAKE("robots.notes");
	list("robots");
	list("$.dirtest.robots");
	list("robots.old");
	list(".");
	list("robots.tracker-py");
	list("nosuch");
	list("$.dirtest.robots.^");
	about("adfs::0.$.dirtest.robots.^.robots.notes");
	SetGlobalString("Context$dirtest", 15, "adfs::0.$.dirtest.", 18);
	list("dirtest:robots");
	about("dirtest:robots.notes");
	TRY(chdir, "dirtest:robots");
	where();
	TRY(chdir, "$.dirtest");
	about("robots");
	about("robots.tracker-py");
	about("robots.tracker");
	about("nosuch.a");
	about("a-very-long-name-that-panos-would-write-over-its-stack");
	TRY(chdir, "robots.notes");
	TRY(chdir, "nosuch");
	TRY(rmdir, "robots.notes");
	TRY(rmdir, "nosuch");
	TRY(rmdir, "robots");
	TRY(chdir, "robots");
	where();
	f = fopen("tracker-py", "r");
	printf("%s\n", f && fgets(small, sizeof small, f) ? small : "can't open tracker-py");
	fclose(f);
	TRY(rmdir, "$.dirtest.robots");
	TRY(chdir, "..");
	where();
	list("robots");
	before = available();
	for (i = 0; i < 50; i++) {
		DIR *dir = opendir("robots");

		if (dir == NULL || closedir(dir)) {
			printf("opendir number %d: %s\n", i, problem());
			break;
		}
	}
	printf("heap lost: %s\n", (int)(before - available()) > 64 ? "some" : "none");
	TRY(remove, "robots.tracker-py");
	TRY(remove, "robots.Corners-py");
	TRY(remove, "robots.notes");
	TRY(remove, "robots.notes-txt");
	TRY(remove, "robots.notes-txt");
	TRY(rmdir, "robots");
	TRY(rmdir, "robots.old");
	TRY(rmdir, "robots");
	about("robots");
	TRY(chdir, "^");
	TRY(rmdir, "dirtest");
	/* A DFS floppy has no directories */
	TRY(chdir, "dfs::0");
	where();
	file("dirtest-c");
	about("dirtest-c");
	about("$");
	MAKE("robots");
	list("robots");
	TRY(rmdir, "robots");
	TRY(remove, "dirtest-c");
	return 0;
}
