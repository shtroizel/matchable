#include <iostream>
#include <vector>

#include "matchable/matchable.h"
#include "test_ok.h"



PROPERTYx2_MATCHABLE(
    bool, reachable,
    int, hops,
    Host, alpha, beta, gamma
)
MATCHABLE_VARIANT_PROPERTY_VALUE(Host, alpha, reachable, true)
MATCHABLE_VARIANT_PROPERTY_VALUES(Host, beta, reachable, true, false, true)
MATCHABLE_NIL_PROPERTY_VALUE(Host, hops, 9)

static matchable::MatchBox<Host::Type, bool> early(true);

// delta comes after the storage of reachable and of early are built, so both grow for it
GROW_MATCHABLE(Host, delta)



int main()
{
    test_ok ok;

    Host::Type alpha = Host::alpha::grab();
    Host::Type beta = Host::beta::grab();
    Host::Type gamma = Host::gamma::grab();
    Host::Type delta = Host::delta::grab();

    {
        TEST_EQ(ok, alpha.as_reachable(), true);
        TEST_EQ(ok, beta.as_reachable(), false);
        TEST_EQ(ok, gamma.as_reachable(), false);
        TEST_EQ(ok, delta.as_reachable(), false);
        TEST_EQ(ok, Host::nil.as_reachable(), false);
        TEST_EQ(ok, Host::nil.as_hops(), 9);

        gamma.set_reachable(true);
        beta.set_reachable(true);
        alpha.set_reachable(false);
        TEST_EQ(ok, alpha.as_reachable(), false);
        TEST_EQ(ok, beta.as_reachable(), true);
        TEST_EQ(ok, gamma.as_reachable(), true);
        TEST_EQ(ok, delta.as_reachable(), false);

        delta.set_reachable(true);
        gamma.set_reachable(false);
        TEST_EQ(ok, beta.as_reachable(), true);
        TEST_EQ(ok, gamma.as_reachable(), false);
        TEST_EQ(ok, delta.as_reachable(), true);

        Host::nil.set_reachable(true);
        TEST_EQ(ok, Host::nil.as_reachable(), true);
        TEST_EQ(ok, gamma.as_reachable(), false);
        Host::nil.set_reachable(false);
        TEST_EQ(ok, Host::nil.as_reachable(), false);
    }

    // a reference is to the bool a variant keeps, and its neighbors keep theirs
    {
        bool const & read = gamma.as_reachable();
        bool & written = gamma.as_mutable_reachable();
        TEST_EQ(ok, &read == &written, true);
        TEST_EQ(ok, &read == &beta.as_reachable(), false);

        written = true;
        TEST_EQ(ok, read, true);
        TEST_EQ(ok, gamma.as_reachable(), true);
        TEST_EQ(ok, beta.as_reachable(), true);
        TEST_EQ(ok, alpha.as_reachable(), false);

        gamma.as_mutable_reachable() = false;
        TEST_EQ(ok, read, false);
        TEST_EQ(ok, beta.as_reachable(), true);
        TEST_EQ(ok, delta.as_reachable(), true);

        bool & nil_written = Host::nil.as_mutable_reachable();
        nil_written = true;
        TEST_EQ(ok, Host::nil.as_reachable(), true);
        TEST_EQ(ok, &Host::nil.as_reachable() == &nil_written, true);
        nil_written = false;
    }

    {
        int calls = 0;
        gamma.add_reachable_observer("count", [&calls]() { ++calls; });
        gamma.set_reachable(true);
        beta.set_reachable(false);
        TEST_EQ(ok, calls, 1);
        gamma.del_reachable_observer("count");
        gamma.set_reachable(false);
        TEST_EQ(ok, calls, 1);
    }

    {
        TEST_EQ(ok, beta.as_reachable_vect() == std::vector<bool>({true, false, true}), true);
        TEST_EQ(ok, alpha.as_reachable_vect().empty(), true);

        alpha.set_reachable_vect({false, true});
        alpha.as_mutable_reachable_vect().push_back(true);
        TEST_EQ(ok, alpha.as_reachable_vect() == std::vector<bool>({false, true, true}), true);
        TEST_EQ(ok, beta.as_reachable_vect().size(), static_cast<size_t>(3));
    }

    {
        matchable::MatchBox<Host::Type, bool> mb;
        TEST_EQ(ok, mb.at(alpha), false);
        TEST_EQ(ok, mb.is_set(alpha), false);

        mb.set(alpha, true);
        mb.set(gamma, true);
        TEST_EQ(ok, mb.at(alpha), true);
        TEST_EQ(ok, mb.at(beta), false);
        TEST_EQ(ok, mb.at(gamma), true);
        TEST_EQ(ok, mb.at_index(alpha.as_index()), true);
        TEST_EQ(ok, mb.at_index(beta.as_index()), false);
        TEST_EQ(ok, mb.at_index(-1), false);
        TEST_EQ(ok, mb.currently_set() == std::vector<Host::Type>({alpha, gamma}), true);

        mb.mut_at(beta) = true;
        mb.mut_at_index(gamma.as_index()) = false;
        TEST_EQ(ok, mb.at(alpha), true);
        TEST_EQ(ok, mb.at(beta), true);
        TEST_EQ(ok, mb.at(gamma), false);
        TEST_EQ(ok, &mb.at(beta) == &mb.mut_at(beta), true);

        mb.unset(alpha);
        TEST_EQ(ok, mb.at(alpha), false);
        TEST_EQ(ok, mb.is_set(alpha), false);
        TEST_EQ(ok, mb.at(beta), true);

        mb.set(Host::nil, true);
        TEST_EQ(ok, mb.at(Host::nil), true);
        TEST_EQ(ok, mb.at(alpha), false);
    }

    {
        matchable::MatchBox<Host::Type, bool> mb(true);
        TEST_EQ(ok, mb.at(alpha), true);
        TEST_EQ(ok, mb.at(Host::nil), true);

        mb.set(beta, false);
        TEST_EQ(ok, mb.at(alpha), true);
        TEST_EQ(ok, mb.at(beta), false);
        TEST_EQ(ok, mb.at(gamma), true);

        mb.unset(beta);
        TEST_EQ(ok, mb.at(beta), true);
    }

    {
        matchable::MatchBox<Host::Type, bool> const mb({{alpha, true}, {gamma, true}});
        TEST_EQ(ok, mb.at(alpha), true);
        TEST_EQ(ok, mb.at(beta), false);
        TEST_EQ(ok, mb.at(gamma), true);
        TEST_EQ(ok, mb.is_set(beta), false);
    }

    {
        TEST_EQ(ok, early.at(gamma), true);
        TEST_EQ(ok, early.at(delta), true);
        TEST_EQ(ok, early.is_set(delta), false);

        bool & grown = early.mut_at(delta);
        TEST_EQ(ok, grown, true);
        grown = false;
        TEST_EQ(ok, early.at(delta), false);
        TEST_EQ(ok, early.at(gamma), true);

        early.set(delta, true);
        early.set(gamma, false);
        TEST_EQ(ok, early.at(delta), true);
        TEST_EQ(ok, early.at(gamma), false);
        TEST_EQ(ok, early.at(beta), true);
    }

    return ok();
}
