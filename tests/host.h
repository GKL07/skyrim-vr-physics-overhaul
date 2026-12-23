#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#define EXPORT
static Byte module[0x3000000];
#define MODULE module
static void paths(void) {}
static void note(const char *s) { puts(s); }
static U32 option(const wchar_t *key,U32 fallback) { (void)key; return fallback; }
static int16_t countItems(void*,void*);
static void *lookup(U32);
#define COUNT countItems
#define RESOLVE lookup
static const char *loadedDll;
static bool present(const char *dll) { return loadedDll && !strcmp(loadedDll,dll); }
