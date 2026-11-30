#include <filesystem>
#include <fstream>
#include <random>
#include <sstream>
#include <string>
#include <utility>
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


static void spit(std::filesystem::path const & path, std::string const & text)
{
    std::ofstream out(path, std::ios::binary);
    out << text;
}


static std::string names(matchable::Matchable const & m)
{
    std::string ret;
    for (auto const & v : m.variants())
        ret += v.variant_name + "\n";
    return ret;
}


static bool same_values(matchable::Matchable const & l, matchable::Matchable const & r)
{
    if (l.variants().size() != r.variants().size())
        return false;
    for (size_t i = 0; i < l.variants().size(); ++i)
        if (l.variants()[i].properties != r.variants()[i].properties)
            return false;
    return true;
}



int main()
{
    test_ok ok;

    std::string const unique = "matchable_maker_text_" + std::to_string(std::random_device{}());
    std::filesystem::path const dir = std::filesystem::temp_directory_path() / unique;
    std::filesystem::create_directories(dir);

    auto const wrap = matchable::save__grow_mode::wrap::grab();
    matchable::save__content::Flags const content{matchable::save__content::matchables::grab()};
    auto const saved = matchable::save__status::success::grab();
    auto const loaded = matchable::load__status::success::grab();
    auto const syntax_error = matchable::load__status::syntax_error::grab();

    {
        matchable::MatchableMaker mm;
        mm.includes.push_back("word_key.h");
        mm.attributes.push_back({"dataset", "tiny"});
        mm.attributes.push_back({"two words", "tab\there, line\nend, back\\slash"});
        mm.attributes.push_back({"quote", "say \"hi\" ?\?= (a, b)"});
        mm.attributes.push_back({"lone", "a \"b, c"});
        mm.grab("Color")->add_variant("red");
        matchable::Matchable * w = mm.grab("Word");
        w->names_are_strings = true;
        w->sortkey = "word_key";
        w->add_property("int8_t", "pos");
        w->add_property("int", "count");
        w->add_property("std::string", "label");
        w->add_variant("esc_gaff_spc_sail");
        w->set_propertyvect("esc_gaff_spc_sail", "pos", {"0", "1"});
        w->set_property("esc_gaff_spc_sail", "count", "79");
        w->add_variant("esc__hsh_hashtag");
        w->add_variant("esc_caf_xc3__xa9_");
        w->set_property("esc_caf_xc3__xa9_", "label", "\"a, b\"");
        w->set_propertyvect("esc_caf_xc3__xa9_", "label", {"\"x,y\"", "z", ""});
        w->add_variant("esc_");
        w->add_variant("esc__spc_lead");
        w->add_variant("esc_matchable_spc_x");
        w->add_variant("esc_a_bslsh_b_eq_c");
        w->add_variant("esc_x_spc_");
        w->add_variant("esc_include");
        w->set_property("esc_include", "count", "1");
        w->add_variant("esc_names");

        std::string const expected{
            "# matchable text 1\n"
            "include word_key.h\n"
            "attribute dataset tiny\n"
            "attribute two\\ words tab\\there, line\\nend, back\\\\slash\n"
            "attribute quote say \"hi\" ?\?= (a, b)\n"
            "attribute lone a \"b, c\n"
            "matchable Color\n"
            "red\n"
            "matchable Word\n"
            "  names strings\n"
            "  sortkey word_key\n"
            "  property int8_t pos\n"
            "  property int count\n"
            "  property std::string label\n"
            "gaff sail\tpos[]=0,1\tcount=79\n"
            "\\#hashtag\n"
            "caf\xc3\xa9\tlabel=\"a, b\"\tlabel[]=\"x\\,y\",z,\n"
            "\\\n"
            "\\ lead\n"
            "\\matchable x\n"
            "a\\\\b=c\n"
            "x \n"
            "\\include\tcount=1\n"
            "names\n"
        };
        std::filesystem::path const path = dir / "tiny.txt";
        TEST_EQ(ok, mm.save_as_text(path.string()), saved);
        TEST_EQ(ok, slurp(path), expected);

        matchable::MatchableMaker back;
        TEST_EQ(ok, back.load(path.string()), loaded);
        TEST_EQ(ok, back.includes == mm.includes, true);
        TEST_EQ(ok, back.attributes == mm.attributes, true);
        TEST_EQ(ok, (int) back.matchables.size(), 2);
        matchable::Matchable * bw = back.grab("Word");
        TEST_EQ(ok, bw->names_are_strings, true);
        TEST_EQ(ok, bw->sortkey, std::string{"word_key"});
        TEST_EQ(ok, bw->property_types_and_names == w->property_types_and_names, true);
        TEST_EQ(ok, names(*bw), names(*w));
        TEST_EQ(ok, same_values(*bw, *w), true);
        TEST_EQ(ok, back.grab("Color")->names_are_strings, false);
        TEST_EQ(ok, names(*back.grab("Color")), std::string{"red\n"});

        std::filesystem::path const again = dir / "tiny_again.txt";
        TEST_EQ(ok, back.save_as_text(again.string()), saved);
        TEST_EQ(ok, slurp(again), expected);

        // the header carries the attributes and the strings mark too
        std::filesystem::path const as_header = dir / "tiny.h";
        TEST_EQ(ok, back.save_as(as_header.string(), content, wrap), saved);
        matchable::MatchableMaker from_header;
        TEST_EQ(ok, from_header.load(as_header.string()), loaded);
        TEST_EQ(ok, from_header.attributes == mm.attributes, true);
        TEST_EQ(ok, from_header.grab("Word")->names_are_strings, true);
        TEST_EQ(ok, from_header.grab("Color")->names_are_strings, false);
        std::filesystem::path const text_from_header = dir / "tiny_from_header.txt";
        TEST_EQ(ok, from_header.save_as_text(text_from_header.string()), saved);
        TEST_EQ(ok, slurp(text_from_header), expected);
    }

    {
        matchable::MatchableMaker mm;
        mm.includes.push_back("word_key.h");
        matchable::Matchable * color = mm.grab("Color");
        color->add_variant("red");
        color->add_variant("green");
        matchable::Matchable * car = mm.grab("Car");
        car->add_property("Color::Type", "paint");
        car->add_property("std::string", "label");
        car->add_property("std::string", "note");
        car->add_property("int", "counts");
        car->add_property("unsigned int", "seats");
        car->add_variant("sedan");
        car->set_property("sedan", "paint", "Color::red::grab()");
        car->set_property("sedan", "label", "\"a\\tb, (c) \\\\ d\"");
        car->set_property("sedan", "note", "R\"(tab\there\nnext line)\"");
        car->set_property("sedan", "counts", "std::max(1, 2)");
        car->set_property("sedan", "seats", "5");
        std::vector<std::string> numbers;
        for (int i = 0; i < 40; ++i)
            numbers.push_back(std::to_string(i));
        car->set_propertyvect("sedan", "counts", numbers);
        matchable::Matchable * word = mm.grab("Word");
        word->sortkey = "word_key";
        word->add_property("int8_t", "pos");
        word->add_property("int", "ordinal_summation");
        std::vector<std::string> strings{
            "gaff sail", "#hashtag", " lead", "trail ", "matchable x", "attribute y", "include z", "a\\b",
            "caf\xc3\xa9", "x=y", "p[]", "c,d", "tab\\t", "", "matchable", "attribute", "include", "names"
        };
        for (int i = 0; i < 20; ++i)
            strings.push_back("w" + std::to_string(i));
        for (size_t i = 0; i < strings.size(); ++i)
        {
            std::string const name = "esc_" + matchable::escapable::escape_all(strings[i]);
            word->add_variant(name);
            word->set_propertyvect(name, "pos", {"0", "1", "0"});
            word->set_property(name, "ordinal_summation", std::to_string(i));
        }

        std::filesystem::path const header = dir / "round_trip.h";
        TEST_EQ(ok, mm.save_as(header.string(), content, wrap), saved);
        std::string const header_text = slurp(header);

        for (bool const strings_mark : {true, false})
        {
            matchable::MatchableMaker from_header;
            TEST_EQ(ok, from_header.load(header.string()), loaded);
            from_header.grab("Word")->names_are_strings = strings_mark;
            std::filesystem::path const text = dir / "round_trip.txt";
            TEST_EQ(ok, from_header.save_as_text(text.string()), saved);
            std::string const text_text = slurp(text);
            TEST_EQ(ok, text_text.find("\ngaff sail\t") != std::string::npos, strings_mark);
            TEST_EQ(ok, text_text.find("\nesc_gaff_spc_sail\t") != std::string::npos, !strings_mark);
            std::filesystem::path const marked = dir / "round_trip_marked.h";
            TEST_EQ(ok, from_header.save_as(marked.string(), content, wrap), saved);
            std::string const marked_text = slurp(marked);
            TEST_EQ(ok, marked_text == header_text, !strings_mark);

            matchable::MatchableMaker from_text;
            TEST_EQ(ok, from_text.load(text.string()), loaded);
            std::filesystem::path const header_again = dir / "round_trip_again.h";
            TEST_EQ(ok, from_text.save_as(header_again.string(), content, wrap), saved);
            TEST_EQ(ok, slurp(header_again) == marked_text, true);
            std::filesystem::path const text_again = dir / "round_trip_again.txt";
            TEST_EQ(ok, from_text.save_as_text(text_again.string()), saved);
            TEST_EQ(ok, slurp(text_again) == text_text, true);
        }
    }

    {
        matchable::MatchableMaker mm;
        matchable::Matchable * m = mm.grab("Word");
        m->names_are_strings = true;
        m->add_variant("esc_fine");
        m->add_variant("plain");
        std::filesystem::path const path = dir / "not_a_string.txt";
        TEST_EQ(ok, mm.save_as_text(path.string()), matchable::save__status::name_not_a_string::grab());
        TEST_EQ(ok, std::filesystem::exists(path), false);

        if (std::filesystem::exists("/dev/full"))
        {
            m->names_are_strings = false;
            TEST_EQ(ok, mm.save_as_text("/dev/full"), matchable::save__status::io_error::grab());
        }
        TEST_EQ(ok, mm.save_as_text((dir / "missing" / "x.txt").string()),
                matchable::save__status::io_error::grab());
    }

    {
        std::filesystem::path const path = dir / "hand_written.txt";
        spit(path, "# matchable text 1\r\n# a comment\r\n\r\nmatchable A\r\n  property int n\r\n"
                   "  \r\nx\tn=1\r\n");
        matchable::MatchableMaker mm;
        TEST_EQ(ok, mm.load(path.string()), loaded);
        std::string value;
        mm.grab("A")->get_property("x", "n", value);
        TEST_EQ(ok, value, std::string{"1"});
        std::filesystem::path const again = dir / "hand_written_again.txt";
        TEST_EQ(ok, mm.save_as_text(again.string()), saved);
        std::string const expected{"# matchable text 1\nmatchable A\n  property int n\nx\tn=1\n"};
        TEST_EQ(ok, slurp(again), expected);
    }

    {
        std::filesystem::path const path = dir / "bad.txt";
        auto const load_of = [&](std::string const & text)
        {
            spit(path, text);
            matchable::MatchableMaker mm;
            return mm.load(path.string());
        };
        std::string const start{"# matchable text 1\n"};
        TEST_EQ(ok, load_of("# matchable text 2\nmatchable A\n"),
                matchable::load__status::unsupported_version::grab());
        TEST_EQ(ok, load_of(start + "x\n"), syntax_error);
        TEST_EQ(ok, load_of(start + "  property int n\n"), syntax_error);
        TEST_EQ(ok, load_of(start + "matchable A\nx\tn=1\n"), syntax_error);
        TEST_EQ(ok, load_of(start + "matchable A\n  property int n\nx\tn\n"), syntax_error);
        TEST_EQ(ok, load_of(start + "matchable A\n  property int n\nx\tn[=1\n"), syntax_error);
        TEST_EQ(ok, load_of(start + "matchable A\nx\n  property int n\n"), syntax_error);
        TEST_EQ(ok, load_of(start + "matchable A\n  property int\n"), syntax_error);
        TEST_EQ(ok, load_of(start + "matchable A\n  shade red\n"), syntax_error);
        TEST_EQ(ok, load_of(start + "matchable A\n  names words\n"), syntax_error);
        TEST_EQ(ok, load_of(start + "matchable A\n  names strings\na_spc_b\n"), syntax_error);
        TEST_EQ(ok, load_of(start + "attribute draft\n"), syntax_error);
        TEST_EQ(ok, load_of("MATCHABLE_ATTRIBUTE(dataset, \"tiny\")\n"), syntax_error);
        TEST_EQ(ok, load_of("MATCHABLE_NAMES_STRINGS(A, B)\n"), syntax_error);
        TEST_EQ(ok, load_of(start + "matchable A\n  property int n\nx\tn[]=1\tn=2\n"), loaded);
    }

    std::filesystem::remove_all(dir);
    return ok();
}
