#include <string>
#include <tuple>
#include <vector>

#include "matchable/MatchableMaker.h"
#include "test_ok.h"



static std::string names(matchable::Matchable const & m)
{
    std::string ret;
    for (auto const & v : m.variants())
        ret += (ret.empty() ? "" : " ") + v.variant_name;
    return ret;
}


static std::string value_of(matchable::Matchable & m, std::string const & variant,
                            std::string const & property)
{
    std::string value;
    m.get_property(variant, property, value);
    return value;
}



int main()
{
    test_ok ok;

    {
        matchable::Matchable m;
        m.add_variant("b");
        m.add_variant("a");
        m.add_variant("b");
        TEST_EQ(ok, names(m), std::string{"b a"});
        TEST_EQ(ok, m.has_variant("a"), true);
        TEST_EQ(ok, m.has_variant("c"), false);
    }

    {
        matchable::Matchable m;
        m.add_property("int", "n");
        for (int i = 0; i < 10; ++i)
        {
            m.add_variant("v" + std::to_string(i));
            m.set_property("v" + std::to_string(i), "n", std::to_string(i));
        }

        m.del_variant("v3");
        m.del_variant("missing");
        TEST_EQ(ok, (int) m.variants().size(), 9);
        TEST_EQ(ok, m.variants()[3].variant_name, std::string{"v4"});
        TEST_EQ(ok, m.has_variant("v3"), false);
        for (int i = 0; i < 10; ++i)
            if (i != 3)
                TEST_EQ(ok, value_of(m, "v" + std::to_string(i), "n"), std::to_string(i));
        TEST_EQ(ok, m.set_property("v9", "n", "90"), matchable::set_property_status::success::grab());
        TEST_EQ(ok, value_of(m, "v9", "n"), std::string{"90"});

        m.add_variant("v3");
        TEST_EQ(ok, m.variants().back().variant_name, std::string{"v3"});
        TEST_EQ(ok, value_of(m, "v3", "n"), std::string{});
    }

    {
        matchable::Matchable m;
        m.add_property("int", "n");
        matchable::MatchableVariant v;
        v.variant_name = "x";
        v.properties.push_back(std::make_tuple("n", "7", std::vector<std::string>{"1", "2"}));
        m.add_variant(v);
        TEST_EQ(ok, m.has_variant("x"), true);
        TEST_EQ(ok, value_of(m, "x", "n"), std::string{"7"});
        std::vector<std::string> values;
        m.get_propertyvect("x", "n", values);
        TEST_EQ(ok, values == (std::vector<std::string>{"1", "2"}), true);

        std::get<1>(v.properties[0]) = "8";
        m.add_variant(v);
        TEST_EQ(ok, (int) m.variants().size(), 1);
        TEST_EQ(ok, value_of(m, "x", "n"), std::string{"7"});
    }

    {
        matchable::Matchable a;
        a.add_variant("x");
        matchable::Matchable b = a;
        b.add_variant("y");
        TEST_EQ(ok, a.has_variant("y"), false);
        TEST_EQ(ok, b.has_variant("x"), true);
        TEST_EQ(ok, b.has_variant("y"), true);
        a = b;
        a.add_variant("z");
        TEST_EQ(ok, names(a), std::string{"x y z"});
        TEST_EQ(ok, b.has_variant("z"), false);
    }

    {
        matchable::Matchable m;
        m.add_property("int", "n");
        int const count{5000};
        for (int i = 0; i < count; ++i)
            m.add_variant("w" + std::to_string(i));
        auto const success = matchable::set_property_status::success::grab();
        int found{0};
        for (int i = 0; i < count; ++i)
            if (m.set_property("w" + std::to_string(i), "n", "1") == success)
                ++found;
        TEST_EQ(ok, found, count);
        TEST_EQ(ok, m.has_variant("w" + std::to_string(count)), false);
        TEST_EQ(ok, m.variants()[1234].variant_name, std::string{"w1234"});

        std::vector<std::string> starting;
        m.variants_starting_with("w499", starting);
        TEST_EQ(ok, (int) starting.size(), 11);
    }

    {
        matchable::Matchable m;
        m.add_property("int", "n");
        m.add_variant("x");
        TEST_EQ(ok, m.set_property("y", "n", "1"),
                matchable::set_property_status::variant_lookup_failed::grab());
        TEST_EQ(ok, m.set_property("x", "k", "1"),
                matchable::set_property_status::property_lookup_failed::grab());
        TEST_EQ(ok, m.set_propertyvect("y", "n", {"1"}),
                matchable::set_propertyvect_status::variant_lookup_failed::grab());
    }

    return ok();
}
