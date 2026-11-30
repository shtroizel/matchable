#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#include "matchable/MatchableMaker.h"
#include "test_ok.h"



static std::string slurp(std::filesystem::path const & path)
{
    std::ifstream in(path, std::ios::binary);
    std::stringstream ss;
    ss << in.rdbuf();
    return ss.str();
}


static std::string name_of(int i)
{
    std::string digits = std::to_string(i);
    return "esc_w" + std::string(6 - digits.size(), '0') + digits;
}



// Builds, checks, saves and loads one matchable of many variants in both forms. Each step is linear with a
// word index, and a search through every variant per name makes each one quadratic
int main()
{
    test_ok ok;

    int const count{100000};
#ifdef MATCHABLE_TEST_SANITIZED
    // the sanitizers slow every step several times over, and a quadratic step still takes minutes
    double const limit_seconds{60.0};
#else
    double const limit_seconds{10.0};
#endif
    auto const start = std::chrono::steady_clock::now();
    auto const within_limit = [&](char const * step)
    {
        std::chrono::duration<double> const seconds = std::chrono::steady_clock::now() - start;
        std::cout << step << " done after " << seconds.count() << " s" << std::endl;
        return seconds.count() < limit_seconds;
    };

    std::string const unique = "matchable_maker_scale_" + std::to_string(std::random_device{}());
    std::filesystem::path const dir = std::filesystem::temp_directory_path() / unique;
    std::filesystem::create_directories(dir);

    auto const run = [&]()
    {
        matchable::MatchableMaker mm;
        matchable::Matchable * m = mm.grab("Word");
        m->names_are_strings = true;
        m->add_property("int", "count");
        m->add_property("int8_t", "pos");
        std::vector<std::string> const pos{"0", "1", "0"};
        for (int i = 0; i < count; ++i)
        {
            std::string const name = name_of(i);
            m->add_variant(name);
            m->set_property(name, "count", std::to_string(i));
            m->set_propertyvect(name, "pos", pos);
        }
        TEST_EQ(ok, within_limit("build"), true);
        if (!ok.ok)
            return;

        int found{0};
        for (int i = 0; i < count; ++i)
        {
            std::string const name = name_of(i);
            std::string value;
            m->get_property(name, "count", value);
            if (m->has_variant(name) && value == std::to_string(i))
                ++found;
        }
        TEST_EQ(ok, found, count);
        TEST_EQ(ok, m->has_variant(name_of(count)), false);
        TEST_EQ(ok, within_limit("lookups"), true);
        if (!ok.ok)
            return;

        matchable::save__content::Flags const content{matchable::save__content::matchables::grab()};
        auto const wrap = matchable::save__grow_mode::wrap::grab();
        std::filesystem::path const saved = dir / "saved.h";
        TEST_EQ(ok, mm.save_as(saved.string(), content, wrap), matchable::save__status::success::grab());

        matchable::MatchableMaker loaded;
        TEST_EQ(ok, loaded.load(saved.string()), matchable::load__status::success::grab());
        TEST_EQ(ok, within_limit("header load"), true);
        if (!ok.ok)
            return;

        std::filesystem::path const text = dir / "saved.txt";
        TEST_EQ(ok, loaded.save_as_text(text.string()), matchable::save__status::success::grab());
        std::string const text_text = slurp(text);
        TEST_EQ(ok, (int) std::count(text_text.begin(), text_text.end(), '\n'), count + 5);
        matchable::MatchableMaker from_text;
        TEST_EQ(ok, from_text.load(text.string()), matchable::load__status::success::grab());
        TEST_EQ(ok, within_limit("text save and load"), true);
        if (!ok.ok)
            return;

        std::filesystem::path const again = dir / "again.h";
        TEST_EQ(ok, from_text.save_as(again.string(), content, wrap),
                matchable::save__status::success::grab());
        TEST_EQ(ok, slurp(again) == slurp(saved), true);

        // without properties, no variant line holds a tab
        int const plain_count{5 * count};
        matchable::MatchableMaker plain;
        matchable::Matchable * p = plain.grab("Plain");
        for (int i = 0; i < plain_count; ++i)
            p->add_variant("p" + std::to_string(i));
        std::filesystem::path const plain_text = dir / "plain.txt";
        TEST_EQ(ok, plain.save_as_text(plain_text.string()), matchable::save__status::success::grab());
        matchable::MatchableMaker plain_loaded;
        TEST_EQ(ok, plain_loaded.load(plain_text.string()), matchable::load__status::success::grab());
        TEST_EQ(ok, (int) plain_loaded.grab("Plain")->variants().size(), plain_count);
        TEST_EQ(ok, within_limit("plain text save and load"), true);
    };
    run();

    std::filesystem::remove_all(dir);
    return ok();
}
