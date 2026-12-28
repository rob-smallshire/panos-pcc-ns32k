/* Directories: <dirent.h>, and mkdir, rmdir, chdir and getcwd */
#include <dirent.h>
#include <errno.h>
#include <panos.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

int _toolong(const char *);		/* in cstdio.c, sets errno */
int _panoserror(int);			/* in csystem.c, sets errno and returns -1 */
const char *_dirname(const char *);	/* in csystem.c */

struct _DIR {
	int handle;
	int count, next;
	struct dirent entry;
};

/*
 * Panos reads the whole directory, and keeps it in its own heap until EndDirRead. It doesn't check that there is room (issue 12 of
 * acorn-32016-notes), so this does. The largest directories that fit on a disc could need more.
 */
#define ROOM 16384

/* Panos has the same error for what isn't there and what isn't a directory */
static int notdirectory(const char *name, int error)
{
	struct stat st;

	if (stat(name, &st) == 0 && S_ISREG(st.st_mode)) {
		errno = ENOTDIR;
		return -1;
	}
	return _panoserror(error);
}

DIR *opendir(const char *name)
{
	struct StoreInfo store;
	DIR *dir;

	name = _dirname(name);
	if (_toolong(name))
		return NULL;
	dir = malloc(sizeof *dir);
	if (dir == NULL || GetStoreInformation(&store) < 0 || store.LargestFree < ROOM) {
		free(dir);
		errno = ENOMEM;
		return NULL;
	}
	dir->next = 1;
	dir->count = InitDirRead(&dir->handle, name, strlen(name), 1, 0, "", 0);
	if (dir->count < 0) {
		notdirectory(name, dir->count);
		free(dir);
		return NULL;
	}
	return dir;
}

struct dirent *readdir(DIR *dir)
{
	struct InfoRec information;
	unsigned length;
	int result;

	if (dir->next > dir->count)
		return NULL;
	result = GetDirEntry(dir->entry.d_name, sizeof dir->entry.d_name - 1, &length, &information, dir->next, dir->handle);
	if (result < 0) {
		_panoserror(result);
		return NULL;
	}
	dir->entry.d_name[length] = 0;
	dir->entry.d_type = information.IsDirectory & 1 ? DT_DIR : DT_REG;
	dir->entry.d_ino = dir->next++;
	return &dir->entry;
}

void rewinddir(DIR *dir)
{
	dir->next = 1;
}

int closedir(DIR *dir)
{
	int result = EndDirRead(dir->handle);

	free(dir);
	return result < 0 ? _panoserror(result) : 0;
}

int mkdir(const char *name, mode_t mode)
{
	int result;

	if (_toolong(name))
		return -1;
	result = CreateDirectory(name, strlen(name));
	return result < 0 ? _panoserror(result) : 0;
}

static int empty(const char *name)
{
	DIR *dir = opendir(name);
	int count;

	if (dir == NULL)
		return 0;
	count = dir->count;
	closedir(dir);
	if (count)
		errno = ENOTEMPTY;
	return count == 0;
}

/* ADFS makes every directory locked, so that it can't be deleted. An empty one is unlocked first. */
#define LOCKED 0x88

int rmdir(const char *name)
{
	struct FileData data;
	struct BTim date;
	unsigned attributes;
	size_t length;
	int result;

	name = _dirname(name);
	if (_toolong(name))
		return -1;
	length = strlen(name);
	result = GetFileInformation(&data, &date, name, length);
	if (result < 0)
		return _panoserror(result);
	if (result != 2) {
		errno = ENOTDIR;
		return -1;
	}
	result = DeleteFile(name, length);
	if (result >= 0)
		return 0;
	_panoserror(result);
	if (errno != EACCES || (data.Attributes & LOCKED) == 0 || !empty(name))
		return -1;
	attributes = data.Attributes;
	data.Attributes &= ~LOCKED;
	result = SetFileInformation(name, length, &data, &date);
	if (result >= 0)
		result = DeleteFile(name, length);
	if (result >= 0)
		return 0;
	data.Attributes = attributes;
	SetFileInformation(name, length, &data, &date);
	return _panoserror(result);
}

int chdir(const char *name)
{
	int result;

	name = _dirname(name);
	if (_toolong(name))
		return -1;
	result = SetWorkingDirectory(name, strlen(name));
	return result < 0 ? notdirectory(name, result) : 0;
}

/* The whole name, with the device: adfs::0.$.work */
char *getcwd(char *buffer, size_t size)
{
	char path[256];
	unsigned length;
	int result = GetWorkingDirectory(path, sizeof path, &length);

	if (result < 0) {
		_panoserror(result);
		return NULL;
	}
	if (buffer == NULL) {
		if (size == 0)
			size = length + 1;
		buffer = malloc(size);
		if (buffer == NULL) {
			errno = ENOMEM;
			return NULL;
		}
	}
	if (length >= size) {
		errno = size ? ERANGE : EINVAL;
		return NULL;
	}
	memcpy(buffer, path, length);
	buffer[length] = 0;
	return buffer;
}
