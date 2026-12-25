#undef assert
#ifdef NDEBUG
#define assert(e) ((void)0)
#else
void _assertfail(const char *, const char *, int);
#define assert(e) ((e) ? (void)0 : _assertfail(#e, __FILE__, __LINE__))
#endif
