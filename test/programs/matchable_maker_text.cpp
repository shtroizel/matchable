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
        w->set_property("esc_", "count", "0");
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
            "gaff sail  pos[]=0,1  count=79\n"
            "\\#hashtag\n"
            "caf\xc3\xa9  label=\"a, b\"  label[]=\"x\\,y\",z,\n"
            "\\  count=0\n"
            "\\slead\n"
            "\\matchable x\n"
            "a\\\\b=c\n"
            "x\\s\n"
            "\\include  count=1\n"
            "names\n"
        };
        std::filesystem::path const path = dir / "tiny";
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

        std::filesystem::path const again = dir / "tiny_again";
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
        std::filesystem::path const text_from_header = dir / "tiny_from_header";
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
        car->set_property("sedan", "paint", "red");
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
            std::filesystem::path const text = dir / "round_trip";
            TEST_EQ(ok, from_header.save_as_text(text.string()), saved);
            std::string const text_text = slurp(text);
            TEST_EQ(ok, text_text.find("\ngaff sail  pos[]=") != std::string::npos, strings_mark);
            TEST_EQ(ok, text_text.find("\nesc_gaff_spc_sail  pos[]=") != std::string::npos, !strings_mark);
            TEST_EQ(ok, text_text.find('\t') == std::string::npos, true);
            TEST_EQ(ok, text_text.find("   ") == std::string::npos, true);
            TEST_EQ(ok, text_text.find(" \n") == std::string::npos, true);
            std::filesystem::path const marked = dir / "round_trip_marked.h";
            TEST_EQ(ok, from_header.save_as(marked.string(), content, wrap), saved);
            std::string const marked_text = slurp(marked);
            TEST_EQ(ok, marked_text == header_text, !strings_mark);

            matchable::MatchableMaker from_text;
            TEST_EQ(ok, from_text.load(text.string()), loaded);
            std::filesystem::path const header_again = dir / "round_trip_again.h";
            TEST_EQ(ok, from_text.save_as(header_again.string(), content, wrap), saved);
            TEST_EQ(ok, slurp(header_again) == marked_text, true);
            std::filesystem::path const text_again = dir / "round_trip_again";
            TEST_EQ(ok, from_text.save_as_text(text_again.string()), saved);
            TEST_EQ(ok, slurp(text_again) == text_text, true);
        }
    }

    {
        // two or more spaces part a line's fields, so a space at an edge or after another is written \s,
        // and a tab \t
        matchable::MatchableMaker mm;
        mm.attributes.push_back({" key ", " two  spaces "});
        matchable::Matchable * w = mm.grab("Word");
        w->names_are_strings = true;
        w->add_property("std::string", "note");
        std::vector<std::pair<std::string, std::string>> const spelled_and_written{
            {" ", "\\s"},
            {"  ", "\\s\\s"},
            {"a  b", "a \\sb"},
            {"a   b ", "a \\s\\sb\\s"},
            {" a b", "\\sa b"},
            {"a b c", "a b c"},
            {"a\\", "a\\\\"},
            {"s", "s"},
            {"\\s", "\\\\s"},
            {"a \\ b", "a \\\\ b"},
        };
        std::string expected{
            "# matchable text 1\n"
            "attribute \\skey\\s \\stwo \\sspaces\\s\n"
            "matchable Word\n"
            "  names strings\n"
            "  property std::string note\n"
        };
        for (auto const & [spelled, written] : spelled_and_written)
        {
            std::string const name = "esc_" + matchable::escapable::escape_all(spelled);
            w->add_variant(name);
            w->set_property(name, "note", spelled);
            w->set_propertyvect(name, "note", {spelled, "", spelled});
            expected += written + "  note=" + written + "  note[]=" + written + ",," + written + "\n";
        }
        w->add_variant("esc_tabbed");
        w->set_property("esc_tabbed", "note", "\tone\t\ttwo \t ");
        expected += "tabbed  note=\\tone\\t\\ttwo \\t\\s\n";

        std::filesystem::path const path = dir / "spaces";
        TEST_EQ(ok, mm.save_as_text(path.string()), saved);
        TEST_EQ(ok, slurp(path), expected);

        matchable::MatchableMaker back;
        TEST_EQ(ok, back.load(path.string()), loaded);
        TEST_EQ(ok, back.attributes == mm.attributes, true);
        TEST_EQ(ok, names(*back.grab("Word")), names(*w));
        TEST_EQ(ok, same_values(*back.grab("Word"), *w), true);
        std::filesystem::path const again = dir / "spaces_again";
        TEST_EQ(ok, back.save_as_text(again.string()), saved);
        TEST_EQ(ok, slurp(again), expected);
    }

    {
        matchable::MatchableMaker mm;
        matchable::Matchable * m = mm.grab("Word");
        m->names_are_strings = true;
        m->add_variant("esc_fine");
        m->add_variant("plain");
        std::filesystem::path const path = dir / "not_a_string";
        TEST_EQ(ok, mm.save_as_text(path.string()), matchable::save__status::name_not_a_string::grab());
        TEST_EQ(ok, std::filesystem::exists(path), false);

        if (std::filesystem::exists("/dev/full"))
        {
            m->names_are_strings = false;
            TEST_EQ(ok, mm.save_as_text("/dev/full"), matchable::save__status::io_error::grab());
        }
        TEST_EQ(ok, mm.save_as_text((dir / "missing" / "x").string()),
                matchable::save__status::io_error::grab());
    }

    {
        // a text that is empty leaves no space behind it, so an attribute without a value is its key
        // alone
        matchable::MatchableMaker mm;
        mm.includes.push_back("");
        mm.attributes.push_back({"license", ""});
        mm.attributes.push_back({"note", " "});
        mm.grab("");
        std::string const expected{
            "# matchable text 1\n"
            "include\n"
            "attribute license\n"
            "attribute note \\s\n"
            "matchable\n"
        };
        std::filesystem::path const path = dir / "empty";
        TEST_EQ(ok, mm.save_as_text(path.string()), saved);
        TEST_EQ(ok, slurp(path), expected);

        matchable::MatchableMaker back;
        TEST_EQ(ok, back.load(path.string()), loaded);
        TEST_EQ(ok, back.includes == mm.includes, true);
        TEST_EQ(ok, back.attributes == mm.attributes, true);
        TEST_EQ(ok, (int) back.matchables.size(), 1);
        TEST_EQ(ok, (int) back.matchables.count(""), 1);
        std::filesystem::path const again = dir / "empty_again";
        TEST_EQ(ok, back.save_as_text(again.string()), saved);
        TEST_EQ(ok, slurp(again), expected);
    }

    {
        // an attribute's key and a property's type and name can't be empty in either form: in the text
        // more spaces read as one, and a header that declares such a property doesn't compile
        auto const empty_name = matchable::save__status::empty_name::grab();
        auto const always = matchable::save__grow_mode::always::grab();
        matchable::save__content::Flags const generated{
            matchable::save__content::generated_matchable::grab()
        };
        std::filesystem::path const path = dir / "empty_name";
        std::filesystem::path const header = dir / "empty_name.h";

        matchable::MatchableMaker no_key;
        no_key.attributes.push_back({"dataset", "tiny"});
        no_key.attributes.push_back({"", "value"});
        TEST_EQ(ok, no_key.save_as_text(path.string()), empty_name);
        TEST_EQ(ok, no_key.save_as(header.string(), content, wrap), empty_name);

        matchable::MatchableMaker no_type;
        no_type.grab("A")->add_property("int", "n");
        no_type.grab("A")->add_property("", "m");
        TEST_EQ(ok, no_type.save_as_text(path.string()), empty_name);
        TEST_EQ(ok, no_type.save_as(header.string(), content, wrap), empty_name);
        TEST_EQ(ok, no_type.save_as(header.string(), generated, always), empty_name);

        matchable::MatchableMaker no_name;
        no_name.attributes.push_back({"license", ""});
        no_name.grab("A")->add_property("int", "n");
        no_name.grab("B")->add_property("unsigned int", "");
        TEST_EQ(ok, no_name.save_as_text(path.string()), empty_name);
        TEST_EQ(ok, no_name.save_as(header.string(), content, wrap), empty_name);
        TEST_EQ(ok, std::filesystem::exists(path), false);
        TEST_EQ(ok, std::filesystem::exists(header), false);

        // with the name given both forms save, the attribute's empty value with them, and load back
        no_name.grab("B")->property_types_and_names.back().second = "m";
        TEST_EQ(ok, no_name.save_as_text(path.string()), saved);
        TEST_EQ(ok, no_name.save_as(header.string(), content, wrap), saved);
        for (auto const & file : {path, header})
        {
            matchable::MatchableMaker back;
            TEST_EQ(ok, back.load(file.string()), loaded);
            TEST_EQ(ok, back.attributes == no_name.attributes, true);
            TEST_EQ(ok, back.grab("B")->property_types_and_names ==
                        no_name.grab("B")->property_types_and_names, true);
        }
    }

    {
        std::filesystem::path const path = dir / "hand_written";
        spit(path, "# matchable text 1  \r\n# a comment\r\n\r\nattribute made by hand   \r\n"
                   "attribute   source     Moby  Project\r\n"
                   "attribute two\\ words    gap\r\n"
                   "attribute end\\    gap\r\n"
                   "attribute draft\r\n"
                   "attribute  solo  \r\n"
                   "include   word_key.h\r\n"
                   "matchable   A \r\n    names   strings\r\n  sortkey    word_key\r\n"
                   "  property   int    n\r\n  property int m  \r\n"
                   "  property unsigned int     seats\r\n"
                   "  property a\\   b\r\n"
                   "  property std::map<int,  int>  c\r\n"
                   "  \r\nx  n=1\r\n"
                   "wide        n=2     m=3\r\n"
                   "trailing  n=4    \r\n"
                   "one  m=5 \r\n"
                   "alone   \r\n"
                   "y n=6\r\n"
                   "\\   n=7\r\n"
                   "z\\  n=8  m=\\s9\\ \r\n");
        matchable::MatchableMaker mm;
        TEST_EQ(ok, mm.load(path.string()), loaded);
        std::vector<std::pair<std::string, std::string>> const attributes{
            {"made", "by hand"}, {"source", "Moby  Project"}, {"two words", "gap"}, {"end ", "gap"},
            {"draft", ""}, {"solo", ""}
        };
        TEST_EQ(ok, mm.attributes == attributes, true);
        TEST_EQ(ok, mm.includes == std::vector<std::string>{"word_key.h"}, true);
        TEST_EQ(ok, (int) mm.matchables.size(), 1);
        TEST_EQ(ok, mm.grab("A")->sortkey, std::string{"word_key"});
        std::vector<std::pair<std::string, std::string>> const properties{
            {"int", "n"}, {"int", "m"}, {"unsigned int", "seats"}, {"a ", "b"}, {"std::map<int,  int>", "c"}
        };
        TEST_EQ(ok, mm.grab("A")->property_types_and_names == properties, true);
        std::string value;
        mm.grab("A")->get_property("esc_x", "n", value);
        TEST_EQ(ok, value, std::string{"1"});
        TEST_EQ(ok, names(*mm.grab("A")),
                std::string{"esc_x\nesc_wide\nesc_trailing\nesc_one\nesc_alone\nesc_y_spc_n_eq_6\nesc_\n"
                            "esc_z\n"});
        std::filesystem::path const again = dir / "hand_written_again";
        TEST_EQ(ok, mm.save_as_text(again.string()), saved);
        std::string const expected{
            "# matchable text 1\n"
            "include word_key.h\n"
            "attribute made by hand\n"
            "attribute source Moby \\sProject\n"
            "attribute two\\ words gap\n"
            "attribute end\\s gap\n"
            "attribute draft\n"
            "attribute solo\n"
            "matchable A\n"
            "  names strings\n"
            "  sortkey word_key\n"
            "  property int n\n"
            "  property int m\n"
            "  property unsigned int seats\n"
            "  property a\\s b\n"
            "  property std::map<int, \\sint> c\n"
            "x  n=1\n"
            "wide  n=2  m=3\n"
            "trailing  n=4\n"
            "one  m=5\n"
            "alone\n"
            "y n=6\n"
            "\\  n=7\n"
            "z  n=8  m=\\s9\n"
        };
        TEST_EQ(ok, slurp(again), expected);
    }

    {
        std::filesystem::path const path = dir / "bad";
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
        TEST_EQ(ok, load_of(start + "matchable A\nx  n=1\n"), syntax_error);
        TEST_EQ(ok, load_of(start + "matchable A\n  property int n\nx  n\n"), syntax_error);
        TEST_EQ(ok, load_of(start + "matchable A\n  property int n\nx  n[=1\n"), syntax_error);
        TEST_EQ(ok, load_of(start + "matchable A\n  property int n\nx  n=1\n"), loaded);
        TEST_EQ(ok, load_of(start + "matchable A\n  property int n\nx\tn=1\n"), syntax_error);
        TEST_EQ(ok, load_of(start + "matchable A\n  property int n\nx  n=1\t\n"), syntax_error);
        TEST_EQ(ok, load_of(start + "matchable A\nx\ty\n"), syntax_error);

        // a tab stops the load on any line, the first and a comment too: save_as_text() writes \t
        TEST_EQ(ok, load_of("# matchable text 1\t\nmatchable A\n"), syntax_error);
        TEST_EQ(ok, load_of(start + "# a\tcomment\nmatchable A\n"), syntax_error);
        TEST_EQ(ok, load_of(start + "matchable A\nx\n#\t\n"), syntax_error);
        TEST_EQ(ok, load_of(start + "attribute key a\tb\n"), syntax_error);
        TEST_EQ(ok, load_of(start + "attribute key\t\n"), syntax_error);
        TEST_EQ(ok, load_of(start + "include a\tb\n"), syntax_error);
        TEST_EQ(ok, load_of(start + "matchable A\n  sortkey a\tb\n"), syntax_error);
        TEST_EQ(ok, load_of(start + "matchable A\n  property std::map<int,\tint> n\n"), syntax_error);
        TEST_EQ(ok, load_of(start + "matchable A\n  \t\nx\n"), syntax_error);
        TEST_EQ(ok, load_of(start + "# a\\tcomment\nattribute key a\\tb\nmatchable A\n"), loaded);
        TEST_EQ(ok, load_of(start + "matchable A\n  property int n\nx  n=1  y\n"), syntax_error);
        TEST_EQ(ok, load_of(start + "matchable A\nx\n  property int n\n"), syntax_error);
        TEST_EQ(ok, load_of(start + "matchable A\n  property int\n"), syntax_error);
        TEST_EQ(ok, load_of(start + "matchable A\n  shade red\n"), syntax_error);
        TEST_EQ(ok, load_of(start + "matchable A\n  names words\n"), syntax_error);
        TEST_EQ(ok, load_of(start + "matchable A\n  names strings\na_spc_b\n"), syntax_error);
        TEST_EQ(ok, load_of(start + "attribute\n"), syntax_error);
        TEST_EQ(ok, load_of(start + "attribute   \n"), syntax_error);
        TEST_EQ(ok, load_of(start + "attribute \\\n"), syntax_error);
        TEST_EQ(ok, load_of(start + "matchable A\n  property\n"), syntax_error);
        TEST_EQ(ok, load_of(start + "matchable A\n  property  n\n"), syntax_error);
        TEST_EQ(ok, load_of(start + "matchable A\n  property int \\\n"), syntax_error);
        TEST_EQ(ok, load_of(start + "matchable A\n  property a\\ b\n"), syntax_error);
        TEST_EQ(ok, load_of(start + "matchable A\n  property a\\ b c\n"), loaded);
        TEST_EQ(ok, load_of("MATCHABLE_ATTRIBUTE(dataset, \"tiny\")\n"), syntax_error);
        TEST_EQ(ok, load_of("MATCHABLE_NAMES_STRINGS(A, B)\n"), syntax_error);

        // a header that spells an empty key, type or name
        TEST_EQ(ok, load_of("MATCHABLE_ATTRIBUTE(\"key\", \"\")\nPROPERTYx1_MATCHABLE(int, n, A)\n"),
                loaded);
        TEST_EQ(ok, load_of("MATCHABLE_ATTRIBUTE(\"key\", \"v\")\nMATCHABLE_ATTRIBUTE(\"\", \"v\")\n"),
                syntax_error);
        TEST_EQ(ok, load_of("PROPERTYx1_MATCHABLE(, n, A)\n"), syntax_error);
        TEST_EQ(ok, load_of("PROPERTYx1_MATCHABLE(int, , A)\n"), syntax_error);
        TEST_EQ(ok, load_of("PROPERTYx1_MATCHABLE(int, n, A)\nPROPERTYx2_MATCHABLE(int, n, int, , B, x)\n"),
                syntax_error);
        TEST_EQ(ok, load_of(start + "matchable A\n  property int n\nx  n[]=1  n=2\n"), loaded);

        // a header that declares a variant the matchable already has, on the line that declares the
        // matchable, with any count of properties, or on a line that grows it; two matchables may each
        // have a variant of one name
        TEST_EQ(ok, load_of("MATCHABLE(A, x, y)\n"), loaded);
        TEST_EQ(ok, load_of("MATCHABLE(A, x, y, x)\n"), syntax_error);
        TEST_EQ(ok, load_of("MATCHABLE(A, x)\nGROW_MATCHABLE(A, y, x)\n"), syntax_error);
        TEST_EQ(ok, load_of("MATCHABLE(A, x)\nGROW_MATCHABLE(A, y)\nGROW_MATCHABLE(A, y)\n"), syntax_error);
        TEST_EQ(ok, load_of("MATCHABLE(A, x)\nMATCHABLE(B, x)\nGROW_MATCHABLE(A, y)\n"), loaded);
        for (int count = 1; count <= 21; ++count)
        {
            std::string declared{"PROPERTYx" + std::to_string(count) + "_MATCHABLE("};
            for (int p = 0; p < count; ++p)
                declared += "int, p" + std::to_string(p) + ", ";
            TEST_EQ(ok, load_of(declared + "A, x, y)\n"), loaded);
            TEST_EQ(ok, load_of(declared + "A, x, y, x)\n"), syntax_error);
        }

        // a plain space at the edge of a value comes from no save_as_text(), which writes \s there
        std::string const a{start + "matchable A\n  property int n\n"};
        TEST_EQ(ok, load_of(a + "x  n= 1\n"), syntax_error);
        TEST_EQ(ok, load_of(a + "x  n[]= 1,2\n"), syntax_error);
        TEST_EQ(ok, load_of(a + "x  n[]=1, 2\n"), syntax_error);
        TEST_EQ(ok, load_of(a + "x  n[]=1 ,2\n"), syntax_error);
        TEST_EQ(ok, load_of(a + "x  n[]=1,2, 3\n"), syntax_error);
        TEST_EQ(ok, load_of(a + "x  n[]=1\\\\ ,2\n"), syntax_error);
        TEST_EQ(ok, load_of(a + "x  n=1  n[]=1,2 ,3\n"), syntax_error);
        TEST_EQ(ok, load_of(a + "x  n=1\ny  n[]=1,2\nz  n[]=1, 2\n"), syntax_error);

        // a variant the matchable already has from an earlier line, however each line spells it; two
        // matchables may each have a variant of one name
        TEST_EQ(ok, load_of(a + "x\ny  n=1\nx  n=2\n"), syntax_error);
        TEST_EQ(ok, load_of(start + "matchable A\nx\nx\n"), syntax_error);
        TEST_EQ(ok, load_of(start + "matchable A\n  names strings\na b\nc\na\\sb\n"), syntax_error);
        TEST_EQ(ok, load_of(start + "matchable A\nx\nmatchable B\ny\nmatchable A\nx\n"), syntax_error);
        TEST_EQ(ok, load_of(start + "matchable A\nx\nmatchable B\nx\nmatchable A\ny\n"), loaded);
    }

    {
        // a matchable has each variant once, wherever the first one came from: a second file read into
        // the same maker may give the matchable more variants, and a line of it that names one the
        // matchable already has is refused, as is one that names a variant add_variant() gave. The
        // error names the line and the variant as the line spells it, and the variant keeps its values
        std::filesystem::path const first = dir / "named_once";
        std::filesystem::path const second = dir / "named_once_more";
        std::string const a{"# matchable text 1\nmatchable A\n  names strings\n  property int n\n"};
        spit(first, a + "x  n=1\ngaff sail  n=2\n");
        spit(second, a + "z\n");
        matchable::MatchableMaker mm;
        TEST_EQ(ok, mm.load(first.string()), loaded);
        TEST_EQ(ok, mm.load(second.string()), loaded);
        TEST_EQ(ok, names(*mm.grab("A")), std::string{"esc_x\nesc_gaff_spc_sail\nesc_z\n"});

        spit(second, a + "w\ngaff\\ssail  n=3\n");
        std::string said;
        TEST_EQ(ok, mm.load(second.string(), said), syntax_error);
        TEST_EQ(ok, said, std::string{"line 6: the variant gaff\\ssail, which the matchable already has"});
        mm.grab("A")->add_variant("esc_added");
        spit(second, a + "added\n");
        TEST_EQ(ok, mm.load(second.string(), said), syntax_error);
        TEST_EQ(ok, said, std::string{"line 5: the variant added, which the matchable already has"});
        std::string value;
        mm.grab("A")->get_property("esc_gaff_spc_sail", "n", value);
        TEST_EQ(ok, value, std::string{"2"});

        // a header read into the same maker is refused the same way, and its error names the line's
        // keyword, the variant and the matchable
        std::filesystem::path const header = dir / "named_once_more.h";
        spit(header, "GROW_MATCHABLE(A, esc_v, esc_x)\n");
        TEST_EQ(ok, mm.load(header.string(), said), syntax_error);
        TEST_EQ(ok, said, std::string{"GROW_MATCHABLE(): the variant esc_x, which A already has"});
        mm.grab("A")->get_property("esc_x", "n", value);
        TEST_EQ(ok, value, std::string{"1"});
    }

    {
        // load() gives the caller the reason a file doesn't load, the first reason of a header and the
        // line of the text form, and an empty one for a file that loads; neither load() prints
        std::filesystem::path const path = dir / "told";
        std::string const start{"# matchable text 1\n"};
        std::vector<std::pair<matchable::load__status::Type, std::string>> told;
        std::ostringstream printed;
        std::streambuf * const to_cout = std::cout.rdbuf(printed.rdbuf());
        auto const tell =
            [&](std::string const & text)
            {
                spit(path, text);
                matchable::MatchableMaker mm;
                std::string error{"an earlier reason"};
                auto const status = mm.load(path.string(), error);
                told.emplace_back(status, error);
                TEST_EQ(ok, matchable::MatchableMaker{}.load(path.string()), status);
            };
        tell(start + "matchable A\n  property int n\nx  n=1\n");
        tell("# matchable text 2\nmatchable A\n");
        tell(start + "matchable A\n  property int n\nx\tn=1\n");
        tell(start + "matchable A\n  property int n\nx  n\n");
        tell("MATCHABLE_FWD(A, B)\n");
        tell("MATCHABLE_FWD(A, B)\nMATCHABLE_SORTKEY(A)\n");
        tell("PROPERTYx21_MATCHABLE(int, n, A)\n");
        tell("MATCHABLE_VARIANT_PROPERTY_VALUE(A, x)\n");
        tell("PROPERTYx1_MATCHABLE(, n, A)\n");
        tell("MATCHABLE_ATTRIBUTE(dataset, \"tiny\")\n");
        std::string missing{"an earlier reason"};
        auto const opened = matchable::MatchableMaker{}.load((dir / "missing").string(), missing);
        std::cout.rdbuf(to_cout);

        auto const tells =
            [&](size_t i, matchable::load__status::Type status, std::string const & error)
            {
                TEST_EQ(ok, told[i].first, status);
                TEST_EQ(ok, told[i].second, error);
            };
        TEST_EQ(ok, told.size(), size_t{10});
        tells(0, loaded, "");
        tells(1, matchable::load__status::unsupported_version::grab(),
              "line 1: '# matchable text 2' is not '# matchable text 1'");
        tells(2, syntax_error, "line 4: a tab, which the text form writes as \\t");
        tells(3, syntax_error, "line 4: a field without = or []=");
        tells(4, syntax_error, "MATCHABLE_FWD(), expected 1 arg (got 2)");
        tells(5, syntax_error, "MATCHABLE_FWD(), expected 1 arg (got 2)");
        tells(6, syntax_error, "PROPERTYx21_MATCHABLE(), expected >= 43 args (got 3)");
        tells(7, syntax_error, "MATCHABLE_VARIANT_PROPERTY_VALUE(), expected 4 args (got 2)");
        tells(8, syntax_error, "an attribute's key or a property's type or name is empty");
        tells(9, syntax_error, "MATCHABLE_ATTRIBUTE(), expected 2 string literals");
        TEST_EQ(ok, opened, matchable::load__status::io_error::grab());
        TEST_EQ(ok, missing, std::string{"can't open the file"});
        TEST_EQ(ok, printed.str(), std::string{});
    }

    {
        // spaces a value may hold: \s or an escaped space at its edges, plain ones inside, and next to
        // the commas of a value that is no vector
        std::filesystem::path const path = dir / "edges";
        spit(path, "# matchable text 1\nmatchable A\n  property std::string n\n"
                   "x  n=\\s1\\s  n[]=\\s1,2\\s,3 4,\\s\n"
                   "y  n=a, b ,c  n[]=\\ 1,2\\ ,3\\\\\n"
                   "z  n=a = b\n");
        matchable::MatchableMaker mm;
        TEST_EQ(ok, mm.load(path.string()), loaded);
        matchable::Matchable * m = mm.grab("A");
        std::string value;
        std::vector<std::string> values;
        m->get_property("x", "n", value);
        m->get_propertyvect("x", "n", values);
        TEST_EQ(ok, value, std::string{" 1 "});
        TEST_EQ(ok, values == std::vector<std::string>({" 1", "2 ", "3 4", " "}), true);
        m->get_property("y", "n", value);
        m->get_propertyvect("y", "n", values);
        TEST_EQ(ok, value, std::string{"a, b ,c"});
        TEST_EQ(ok, values == std::vector<std::string>({" 1", "2 ", "3\\"}), true);
        m->get_property("z", "n", value);
        TEST_EQ(ok, value, std::string{"a = b"});

        std::filesystem::path const again = dir / "edges_again";
        TEST_EQ(ok, mm.save_as_text(again.string()), saved);
        std::string const expected{
            "# matchable text 1\n"
            "matchable A\n"
            "  property std::string n\n"
            "x  n=\\s1\\s  n[]=\\s1,2\\s,3 4,\\s\n"
            "y  n=a, b ,c  n[]=\\s1,2\\s,3\\\\\n"
            "z  n=a = b\n"
        };
        TEST_EQ(ok, slurp(again), expected);
    }

    {
        // a value of a property of a matchable's type is a variant name of that matchable: a header gets
        // its grab(), and the text form the name, or the string it escapes where names are strings
        matchable::MatchableMaker mm;
        matchable::Matchable * color = mm.grab("Color");
        color->add_variant("red");
        color->add_variant("green");
        matchable::Matchable * word = mm.grab("Word");
        word->names_are_strings = true;
        word->add_property("Word::Type", "syn");
        word->add_property("Color::Type", "ink");
        word->add_property("Other::Type", "kind");
        word->add_property("int", "count");
        std::vector<std::string> word_names;
        for (std::string const spelled : {"around", "give up", "a,b", " edge ", "caf\xc3\xa9"})
        {
            word_names.push_back("esc_" + matchable::escapable::escape_all(spelled));
            word->add_variant(word_names.back());
        }
        word->set_property("esc_around", "syn", "esc_give_spc_up");
        word->set_propertyvect("esc_around", "syn", word_names);
        word->set_property("esc_around", "ink", "red");
        word->set_propertyvect("esc_around", "ink", {"green", "red"});
        word->set_property("esc_around", "kind", "Other::plain::grab()");
        word->set_propertyvect("esc_around", "kind", {"red", "pick(1, 2)"});
        word->set_property("esc_around", "count", "red");
        word->set_property("esc_give_spc_up", "syn", "esc_around");

        std::string const expected{
            "# matchable text 1\n"
            "matchable Color\n"
            "red\n"
            "green\n"
            "matchable Word\n"
            "  names strings\n"
            "  property Word::Type syn\n"
            "  property Color::Type ink\n"
            "  property Other::Type kind\n"
            "  property int count\n"
            "around  syn=give up  syn[]=around,give up,a\\,b,\\sedge\\s,caf\xc3\xa9  ink=red"
            "  ink[]=green,red  kind=Other::plain::grab()  kind[]=red,pick(1\\, 2)  count=red\n"
            "give up  syn=around\n"
            "a,b\n"
            "\\sedge\\s\n"
            "caf\xc3\xa9\n"
        };
        std::vector<std::string> const header_lines{
            "(Word, esc_around, syn, Word::esc_give_spc_up::grab())\n",
            "(Word, esc_around, syn, Word::esc_around::grab(), Word::esc_give_spc_up::grab(), "
            "Word::esc_a_cma_b::grab(), Word::esc__spc_edge_spc_::grab(), "
            "Word::esc_caf_xc3__xa9_::grab())\n",
            "(Word, esc_around, ink, Color::red::grab())\n",
            "(Word, esc_around, ink, Color::green::grab(), Color::red::grab())\n",
            "(Word, esc_around, kind, Other::plain::grab())\n",
            "(Word, esc_around, kind, red, pick(1, 2))\n",
            "(Word, esc_around, count, red)\n",
            "(Word, esc_give_spc_up, syn, Word::esc_around::grab())\n",
        };

        std::filesystem::path const text = dir / "links";
        std::filesystem::path const header = dir / "links.h";
        TEST_EQ(ok, mm.save_as_text(text.string()), saved);
        TEST_EQ(ok, slurp(text), expected);
        TEST_EQ(ok, mm.save_as(header.string(), content, wrap), saved);
        std::string const header_text = slurp(header);
        for (auto const & line : header_lines)
            TEST_EQ(ok, header_text.find(line) != std::string::npos, true);

        // either form loads back to the names, and a second load of the file, which declares each
        // variant again, is refused
        for (auto const & file : {text, header})
        {
            matchable::MatchableMaker back;
            TEST_EQ(ok, back.load(file.string()), loaded);
            TEST_EQ(ok, same_values(*back.grab("Word"), *word), true);
            std::filesystem::path const again = dir / "links_again";
            TEST_EQ(ok, back.save_as_text(again.string()), saved);
            TEST_EQ(ok, slurp(again), expected);
            TEST_EQ(ok, back.save_as(again.string(), content, wrap), saved);
            TEST_EQ(ok, slurp(again), header_text);
            TEST_EQ(ok, back.load(file.string()), syntax_error);
        }

        // both saves refuse a value that names no variant of the property's matchable, whatever is
        // asked for, and write no file
        auto const not_a_variant = matchable::save__status::value_not_a_variant::grab();
        auto const always = matchable::save__grow_mode::always::grab();
        matchable::save__content::Flags const generated{
            matchable::save__content::generated_matchable::grab()
        };
        std::filesystem::path const refused = dir / "refused";
        std::filesystem::path const refused_header = dir / "refused.h";
        auto const check_refused = [&](matchable::MatchableMaker & maker)
        {
            TEST_EQ(ok, maker.save_as_text(refused.string()), not_a_variant);
            TEST_EQ(ok, maker.save_as(refused_header.string(), content, wrap), not_a_variant);
            TEST_EQ(ok, maker.save_as(refused_header.string(), generated, always), not_a_variant);
            TEST_EQ(ok, std::filesystem::exists(refused), false);
            TEST_EQ(ok, std::filesystem::exists(refused_header), false);
        };
        for (std::string const value : {"blue", "Color::red::grab()", "esc_around", "Red", ""})
        {
            word->set_property("esc_around", "ink", value);
            if (!value.empty())
                check_refused(mm);
            word->set_propertyvect("esc_around", "ink", {"green", value});
            check_refused(mm);
            word->set_property("esc_around", "ink", "red");
            check_refused(mm);
            word->set_propertyvect("esc_around", "ink", {value, "red"});
            check_refused(mm);
            word->set_propertyvect("esc_around", "ink", {"green", "red"});
        }
        for (std::string const value : {"around", "esc_give up", "red", "esc_missing"})
        {
            word->set_property("esc_caf_xc3__xa9_", "syn", value);
            check_refused(mm);
            word->set_property("esc_caf_xc3__xa9_", "syn", "");
            word->set_propertyvect("esc_caf_xc3__xa9_", "syn", {value});
            check_refused(mm);
            word->set_propertyvect("esc_caf_xc3__xa9_", "syn", {});
        }
        TEST_EQ(ok, mm.save_as_text(text.string()), saved);
        TEST_EQ(ok, slurp(text), expected);

        // a variant that leaves takes the values that name it along
        word->del_variant("esc_give_spc_up");
        check_refused(mm);

        // names that aren't strings stand in the text as they are, and a variant of another matchable
        // is no value
        matchable::MatchableMaker plain;
        plain.grab("A")->add_property("A::Type", "next");
        plain.grab("A")->add_variant("x");
        plain.grab("A")->add_variant("y_spc_z");
        plain.grab("B")->add_variant("z");
        plain.grab("A")->set_property("x", "next", "z");
        check_refused(plain);
        plain.grab("A")->set_property("x", "next", "y_spc_z");
        TEST_EQ(ok, plain.save_as_text(text.string()), saved);
        TEST_EQ(ok, slurp(text),
                std::string{"# matchable text 1\nmatchable A\n  property A::Type next\n"
                            "x  next=y_spc_z\ny_spc_z\nmatchable B\nz\n"});
        TEST_EQ(ok, plain.save_as(header.string(), content, wrap), saved);
        TEST_EQ(ok, slurp(header).find("(A, x, next, A::y_spc_z::grab())\n") != std::string::npos, true);
        for (auto const & file : {text, header})
        {
            matchable::MatchableMaker back;
            TEST_EQ(ok, back.load(file.string()), loaded);
            TEST_EQ(ok, same_values(*back.grab("A"), *plain.grab("A")), true);
        }

        // a type that names no matchable of the maker keeps its values as they are, ::Type alone too
        matchable::MatchableMaker other;
        other.grab("")->add_variant("v");
        other.grab("A")->add_property("::Type", "p");
        other.grab("A")->add_property("Color::Type *", "q");
        other.grab("A")->add_property("Type", "r");
        other.grab("A")->add_property("Color::Typo", "s");
        other.grab("Color")->add_variant("red");
        other.grab("A")->add_variant("x");
        for (auto const & property : {"p", "q", "r", "s"})
            other.grab("A")->set_property("x", property, "anything()");
        TEST_EQ(ok, other.save_as_text(text.string()), saved);
        std::string const values_line{"\nx  p=anything()  q=anything()  r=anything()  s=anything()\n"};
        TEST_EQ(ok, slurp(text).find(values_line) != std::string::npos, true);
        TEST_EQ(ok, other.save_as(header.string(), content, wrap), saved);
        TEST_EQ(ok, slurp(header).find("(A, x, p, anything())\n") != std::string::npos, true);
    }

    {
        // a header by hand: only the grab() of a variant of the property's matchable reads as a name,
        // and what stays an expression there names no variant, so both saves refuse it
        std::filesystem::path const header = dir / "links_by_hand.h";
        spit(header,
             "MATCHABLE(Color, red, green)\n"
             "PROPERTYx3_MATCHABLE(Color::Type, paint, Other::Type, kind, int, n, Car, sedan, coupe)\n"
             "MATCHABLE_VARIANT_PROPERTY_VALUE(Car, sedan, paint, Color::red::grab())\n"
             "MATCHABLE_VARIANT_PROPERTY_VALUES(Car, sedan, paint, Color::green::grab(), favorite(),\n"
             "    Color::red::grab ()  , Color::::grab(), Color::red, ::red::grab(), xColor::red::grab(),\n"
             "    Color::red::grab() + 0, Other::red::grab(), Color::blue::grab())\n"
             "MATCHABLE_VARIANT_PROPERTY_VALUE(Car, sedan, kind, Color::red::grab())\n"
             "MATCHABLE_VARIANT_PROPERTY_VALUE(Car, sedan, n, Color::red::grab())\n"
             "MATCHABLE_VARIANT_PROPERTY_VALUES(Car, coupe, kind, Color::green::grab())\n");
        matchable::MatchableMaker mm;
        TEST_EQ(ok, mm.load(header.string()), loaded);
        matchable::Matchable * car = mm.grab("Car");
        std::string value;
        std::vector<std::string> values;
        car->get_property("sedan", "paint", value);
        TEST_EQ(ok, value, std::string{"red"});
        car->get_propertyvect("sedan", "paint", values);
        std::vector<std::string> const paints{
            "green", "favorite()", "Color::red::grab ()", "Color::::grab()", "Color::red", "::red::grab()",
            "xColor::red::grab()", "Color::red::grab() + 0", "Other::red::grab()", "blue"
        };
        TEST_EQ(ok, values == paints, true);
        car->get_property("sedan", "kind", value);
        TEST_EQ(ok, value, std::string{"Color::red::grab()"});
        car->get_property("sedan", "n", value);
        TEST_EQ(ok, value, std::string{"Color::red::grab()"});
        car->get_propertyvect("coupe", "kind", values);
        TEST_EQ(ok, values == std::vector<std::string>{"Color::green::grab()"}, true);

        auto const not_a_variant = matchable::save__status::value_not_a_variant::grab();
        std::filesystem::path const text = dir / "links_by_hand";
        std::filesystem::path const again = dir / "links_by_hand_again.h";
        TEST_EQ(ok, mm.save_as_text(text.string()), not_a_variant);
        TEST_EQ(ok, mm.save_as(again.string(), content, wrap), not_a_variant);
        car->set_propertyvect("sedan", "paint", {"green", "red"});
        TEST_EQ(ok, mm.save_as_text(text.string()), saved);
        TEST_EQ(ok, slurp(text).find("\nsedan  paint=red  paint[]=green,red  kind=Color::red::grab()"
                                     "  n=Color::red::grab()\ncoupe  kind[]=Color::green::grab()\n") !=
                    std::string::npos, true);
        TEST_EQ(ok, mm.save_as(again.string(), content, wrap), saved);
        TEST_EQ(ok, slurp(again).find("(Car, sedan, paint, Color::green::grab(), Color::red::grab())\n") !=
                    std::string::npos, true);
    }

    {
        // a text by hand: a value is read by the declaration of its property's matchable, which may
        // stand further down, and a string that no variant name gives back is no value
        std::filesystem::path const path = dir / "links_by_hand";
        std::string const declarations{
            "# matchable text 1\n"
            "matchable Car\n"
            "  property Paint::Type paint\n"
            "  property Other::Type kind\n"
        };
        std::string const paints{
            "matchable Paint\n"
            "  names strings\n"
            "deep red\n"
            "sky, blue\n"
        };
        std::string const sedan{"sedan  paint=deep red  paint[]=sky\\, blue,deep red  kind=deep red\n"};
        spit(path, declarations + sedan + paints);
        matchable::MatchableMaker mm;
        TEST_EQ(ok, mm.load(path.string()), loaded);
        std::string value;
        std::vector<std::string> values;
        mm.grab("Car")->get_property("sedan", "paint", value);
        TEST_EQ(ok, value, std::string{"esc_deep_spc_red"});
        mm.grab("Car")->get_propertyvect("sedan", "paint", values);
        std::vector<std::string> const names_read{"esc_sky_cma__spc_blue", "esc_deep_spc_red"};
        TEST_EQ(ok, values == names_read, true);
        mm.grab("Car")->get_property("sedan", "kind", value);
        TEST_EQ(ok, value, std::string{"deep red"});
        std::filesystem::path const again = dir / "links_by_hand_again";
        TEST_EQ(ok, mm.save_as_text(again.string()), saved);
        TEST_EQ(ok, slurp(again), declarations + sedan + paints);

        auto const load_of = [&](std::string const & text)
        {
            spit(path, text);
            matchable::MatchableMaker maker;
            return maker.load(path.string());
        };
        TEST_EQ(ok, load_of(declarations + "sedan  kind=_spc_\n" + paints), loaded);
        TEST_EQ(ok, load_of(declarations + "sedan  paint=_spc_\n" + paints), syntax_error);
        TEST_EQ(ok, load_of(declarations + "sedan  paint[]=deep red,_spc_\n" + paints), syntax_error);
        TEST_EQ(ok, load_of(declarations + "sedan  paint[]=_spc_,deep red\n" + paints), syntax_error);

        // an error names its line, a declaration's as a variant's
        auto const reason_of = [&](std::string const & text)
        {
            spit(path, text);
            matchable::MatchableMaker maker;
            std::string error;
            TEST_EQ(ok, maker.load(path.string(), error), syntax_error);
            return error;
        };
        TEST_EQ(ok, reason_of(declarations + "  kind strings\n" + sedan + paints),
                std::string{"line 5: a declaration other than names, property or sortkey"});
        TEST_EQ(ok, reason_of(declarations + sedan + "coupe  paint=_spc_\n" + paints),
                std::string{"line 6: a string that no variant name gives back"});
    }

    std::filesystem::remove_all(dir);
    return ok();
}
