#ifndef SK_ARENA_MAP_STORE_H
#define SK_ARENA_MAP_STORE_H

struct sk_arena_store
{
    void* base;
    unsigned cap;
    unsigned ceiling;
    size_t stride;
};

static bool sk_arena_store_open(sk_arena_store* s, unsigned want)
{
    if (!s || !s->stride || !s->ceiling)
        return false;
    if (s->base && s->cap)
        return want <= s->cap;
    if (want > s->ceiling)
        want = s->ceiling;
    void* base = VirtualAlloc(nullptr, (size_t)s->ceiling * s->stride, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!base)
        return false;
    s->base = base;
    s->cap = s->ceiling;
    return true;
}

#endif
