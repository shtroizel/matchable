// generate <header>: saves the matchables that main.cpp checks, during the build
#include <string>
#include <vector>

#include "matchable/MatchableMaker.h"



int main(int argc, char ** argv)
{
    if (argc != 2)
        return 2;

    matchable::MatchableMaker mm;
    mm.includes.push_back("matchable_maker_key.h");

    // more than 16 variants, so the type is grown after the line that declares it
    std::vector<std::string> const words{
        "apple", "Apple", "APPLE", "Banana", "banana", "b", "Cherry", "cherry", "d", "D", "e", "E",
        "f", "F", "g", "G", "h", "H", "zebra", "Zebra"
    };
    auto word = mm.grab("Word");
    word->sortkey = "fold_case";
    for (auto const & w : words)
        word->add_variant(w);

    // the attribute and the strings mark declare nothing, so the header compiles with them
    mm.attributes.push_back({"source", "say \"hi\" ?\?= (a, b)\tand a tab"});
    auto spelled = mm.grab("Spelled");
    spelled->names_are_strings = true;
    spelled->add_variant("esc_gaff_spc_sail");

    auto plain = mm.grab("Plain");
    for (auto const & w : {"apple", "Apple", "Banana", "banana"})
        plain->add_variant(w);

    // values of a property of a matchable's type are variant names, written as grab() calls: of the type
    // itself, more of them than one line holds, and of a type that comes after it by name
    auto linked = mm.grab("Linked");
    linked->names_are_strings = true;
    linked->add_property("Linked::Type", "syn");
    linked->add_property("Plain::Type", "fruit");
    std::vector<std::string> numbered;
    for (int i = 0; i < 40; ++i)
    {
        numbered.push_back("esc_" + matchable::escapable::escape_all("w " + std::to_string(i)));
        linked->add_variant(numbered.back());
    }
    linked->add_variant("esc_give_spc_up");
    linked->set_property("esc_give_spc_up", "syn", "esc_give_spc_up");
    linked->set_propertyvect("esc_give_spc_up", "syn", numbered);
    linked->set_property("esc_give_spc_up", "fruit", "Banana");
    linked->set_propertyvect("esc_give_spc_up", "fruit", {"banana", "Apple"});

    matchable::save__content::Flags const content{matchable::save__content::matchables::grab()};
    auto const status = mm.save_as(argv[1], content, matchable::save__grow_mode::wrap::grab());
    return status == matchable::save__status::success::grab() ? 0 : 1;
}
