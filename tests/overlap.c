/* Test app that asks for the memory of focus peaking. The launcher must refuse it. GPL-3.0-or-later */
#include "../sdk/d700.h"
int app_main(u32 from, const char *dir){ (void)from; (void)dir; *(volatile u32 *)0x6800B9A0 = 0xBAD; return 1; }
