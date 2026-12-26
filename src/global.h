#define DEBUG 0

#if DEBUG
    #define DBG_PRINT(...) printf(__VA_ARGS__)
#else
    #define DBG_PRINT(...) ((void)0)
#endif


//static ResolvedStub *g_resolved = NULL;
//static int g_resolved_count = 0;


void set_resolved_stubs(ResolvedStub *stubs, int count) {
    g_resolved = stubs;
    g_resolved_count = count;
}
