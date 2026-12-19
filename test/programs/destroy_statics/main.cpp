// a unit whose matchables are its own, built with MATCHABLE_DESTROY_STATICS, gives back at its close every
// allocation it made, each time it is loaded. The program shares no matchable with it
#include <dlfcn.h>

#include <cstdlib>
#include <new>
#include <string>

#include "module_path.h"
#include "test_ok.h"



static long live_allocations{0};

// GCC 12+ warns (mismatched-new-delete) if it inlines these and sees malloc or free meet operator new or
// delete
__attribute__((noinline)) void * operator new(std::size_t size)
{
    void * p = std::malloc(size == 0 ? 1 : size);
    if (nullptr == p)
        throw std::bad_alloc();
    ++live_allocations;
    return p;
}

__attribute__((noinline)) void operator delete(void * p) noexcept
{
    if (nullptr != p)
        --live_allocations;
    std::free(p);
}

__attribute__((noinline)) void operator delete(void * p, std::size_t) noexcept { operator delete(p); }



int main()
{
    test_ok ok;
    std::string const path = module_path("libdestroy_statics_unit.so");

    for (int round = 0; round < 3; ++round)
    {
        long const before = live_allocations;
        void * unit = dlopen(path.c_str(), RTLD_NOW | RTLD_LOCAL);
        if (nullptr == unit)
        {
            ok.test_fail(std::string("dlopen: ") + dlerror());
            break;
        }
        void * const failures = dlsym(unit, "destroy_statics_unit_failures");
        if (nullptr == failures)
        {
            ok.test_fail(std::string("dlsym: ") + dlerror());
            break;
        }
        int const failed = reinterpret_cast<int (*)()>(failures)();
        long const loaded = live_allocations;
        dlclose(unit);
        long const after = live_allocations;

        TEST_EQ(ok, failed, 0);
        TEST_EQ(ok, loaded > before, true);
        TEST_EQ(ok, nullptr == dlopen(path.c_str(), RTLD_NOW | RTLD_LOCAL | RTLD_NOLOAD), true);
        TEST_EQ(ok, after - before, 0L);
    }

    return ok();
}
