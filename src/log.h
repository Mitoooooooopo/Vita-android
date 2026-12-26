#pragma once
#ifdef HLE_TRACE
#define TRACE(...) printf(__VA_ARGS__)
#else
#define TRACE(...) do { if (0) printf(__VA_ARGS__); } while (0)
#endif
