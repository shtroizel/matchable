#include <cstdlib>
#include <iostream>
#include <new>
#include <string>
#include <utility>
#include <vector>

#include "matchable/matchable.h"
#include "test_ok.h"



static int allocations{0};

// GCC 12+ warns (mismatched-new-delete) if it inlines these and sees malloc or free meet
// operator new or delete
#if defined(_MSC_VER)
#define NOT_INLINED __declspec(noinline)
#else
#define NOT_INLINED __attribute__((noinline))
#endif

NOT_INLINED void * operator new(std::size_t size)
{
    ++allocations;
    void * p = std::malloc(size == 0 ? 1 : size);
    if (nullptr == p)
        throw std::bad_alloc();
    return p;
}

NOT_INLINED void operator delete(void * p) noexcept { std::free(p); }
NOT_INLINED void operator delete(void * p, std::size_t) noexcept { std::free(p); }



PROPERTYx1_MATCHABLE(int, score, Fruit, cherry, apple, banana)


template<typename F>
static int allocations_of(F f)
{
    int const before{allocations};
    f();
    return allocations - before;
}


int main()
{
    test_ok ok;

    // the first use of each builds what lasts, such as a variant's name
    for (Fruit::Type const & f : Fruit::variants())
        (void) f.as_string();
    Fruit::apple::grab().set_score(1);
    std::string const banana_str{"banana"};

    int sum{0};
    TEST_EQ(ok, allocations_of([&]() { sum += Fruit::apple::grab().as_score(); }), 0);
    TEST_EQ(ok, allocations_of([&]() { Fruit::Type const f{Fruit::banana::grab()}; sum += f.as_index(); }),
            0);

    Fruit::Type const cherry{Fruit::cherry::grab()};
    TEST_EQ(ok, allocations_of([&]() { Fruit::Type f{cherry}; sum += f.as_index(); }), 0);
    TEST_EQ(ok, allocations_of([&]() { Fruit::Type f; f = cherry; sum += f.as_index(); }), 0);
    TEST_EQ(
        ok,
        allocations_of([&]() { Fruit::Type f{cherry}; Fruit::Type g{std::move(f)}; sum += g.as_index(); }),
        0
    );
    TEST_EQ(
        ok,
        allocations_of([&]() { Fruit::Type f{cherry}, g; g = std::move(f); sum += g.as_index(); }),
        0
    );
    TEST_EQ(ok, allocations_of([&]() { Fruit::Type f{Fruit::nil}; sum += f.as_index(); }), 0);

    TEST_EQ(ok, allocations_of([&]() { sum += cherry == Fruit::cherry::grab(); }), 0);
    TEST_EQ(ok, allocations_of([&]() { sum += cherry != Fruit::apple::grab(); }), 0);
    TEST_EQ(ok, allocations_of([&]() { sum += (int) cherry.as_string().size(); }), 0);

    TEST_EQ(ok, allocations_of([&]() { sum += Fruit::from_string(banana_str).as_index(); }), 0);
    TEST_EQ(ok, allocations_of([&]() { sum += Fruit::from_string("apple").as_index(); }), 0);
    TEST_EQ(ok, allocations_of([&]() { for (Fruit::Type f : Fruit::variants()) sum += f.as_index(); }), 0);
    TEST_EQ(ok, allocations_of([&]() { Fruit::cherry::grab().set_score(3); }), 0);

    TEST_EQ(ok, Fruit::from_string(banana_str), Fruit::banana::grab());
    TEST_EQ(ok, Fruit::from_string("kiwi"), Fruit::nil);
    TEST_EQ(ok, Fruit::cherry::grab().as_score(), 3);
    TEST_NE(ok, sum, 0);

    return ok();
}
