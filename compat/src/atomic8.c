/* 8-byte atomics: the 750 has none, and with one CPU and no threads plain code does (not for a signal handler and
   its program on the same variable). libatomic.a is an empty archive, so -latomic still links. */
typedef unsigned long long U;
#define N(x) __asm__("__atomic_" #x "_8")
U a_load(const volatile U *p, int m) N(load); U a_load(const volatile U *p, int m) { return *p; }
void a_store(volatile U *p, U v, int m) N(store); void a_store(volatile U *p, U v, int m) { *p = v; }
U a_xchg(volatile U *p, U v, int m) N(exchange); U a_xchg(volatile U *p, U v, int m) { U o = *p; *p = v; return o; }
_Bool a_cas(volatile U *p, U *e, U v, int s, int f) N(compare_exchange); _Bool a_cas(volatile U *p, U *e, U v, int s, int f) { if (*p == *e) { *p = v; return 1; } *e = *p; return 0; }
#define F(n, x) U a_f##n(volatile U *p, U v, int m) N(fetch_##n); U a_f##n(volatile U *p, U v, int m) { U o = *p; *p = x; return o; } \
	U a_##n##f(volatile U *p, U v, int m) N(n##_fetch); U a_##n##f(volatile U *p, U v, int m) { U o = *p; return *p = x; }
F(add, o + v) F(sub, o - v) F(and, o & v) F(or, o | v) F(xor, o ^ v) F(nand, ~(o & v))
