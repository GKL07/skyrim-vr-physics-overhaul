#include <assert.h>
#include <string.h>
#include <stdio.h>
#define EXPORT
static bool keyDown;
static const char *shown;
static void paths(void) {}
static void note(const char *text) { puts(text); }
static bool switchDown(void) { return keyDown; }
static void hud(const char *text) { shown=text; }
static U32 option(const wchar_t *key,U32 value) { (void)key; return value; }
