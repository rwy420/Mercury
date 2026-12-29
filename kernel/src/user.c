#include <user.h>
#include <errno.h>
#include <memory/layout.h>
#include <process.h>
#include <string.h>

static inline int range_ok(uint64_t addr, size_t len)
{
	return addr < USER_END && (addr + len) <= USER_END;
}

size_t copy_from_user(void* dest, void* src, size_t len)
{
	if(!range_ok((uint64_t) src, len) || userland_copy(dest, src, len)) return -EIO;

	return 0;
}

size_t strncpy_from_user(void* dest, void* src, size_t len)
{
	if(!range_ok((uint64_t) src, len)) return -EIO;
 	
	return userland_strncpy(dest, src, len);
}

size_t copy_to_user(void* dest, void* src, size_t len)
{
	if(!range_ok((uint64_t) dest, len) || userland_copy(dest, src, len)) return -EIO;

	return 0;
}
