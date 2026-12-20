#include <string.h>

void* memset(void* dest, uint8_t val, size_t len) {
	uint8_t* ptr = dest;
	while (len-- > 0) *ptr++ = val;
	return dest;
}

void* memmove(void* dest, const void* src, size_t len)
{
	char* d = dest;
	const char* s = src;
	if (d < s) while (len--) *d++ = *s++;

	else
	{
		char* lasts = s + (len-1);
		char* lastd = d + (len-1);
		while (len--)
			*lastd-- = *lasts--;
    	}

	return dest;
}

void* memcpy(void* dest, const void* src, size_t len) {
	uint8_t* d = dest;
	const uint8_t* s = src;
	while (len-- > 0)
        	*d++ = *s++;

	return dest;
}


int strcmp(const char* a, const char* b)
{ 
	while (*a && *a == *b) { ++a; ++b; }
	return ((int)(unsigned char)(*a) - (int)(unsigned char)(*b));
}

size_t strlen(const char* str)
{
	size_t len = 0;
	while(*str)
	{
		*str++;
		len++;
	}

	return len;
}

int memcmp(const void* a, const void* b, size_t len)
{
	const uint8_t* pa = (const uint8_t*) a;
	const uint8_t* pb = (const uint8_t*) b;

	for(uint32_t i = 0; i < len; i++)
	{
		if(pa[i] != pb[i]) return pa[i] - pb[i];
	}

	return 0;
}

void to_uppercase(char* str, size_t len)
{
	for(int i = 0; i < len; i++)
	{
		if(str[i] >= 'a' && str[i] <= 'z') str[i] ^= 1 << 5;
	}
}
