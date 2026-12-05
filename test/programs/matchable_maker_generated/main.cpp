// compiles the header generate.cpp saved during the build and checks the order its sort key gives and
// the variants its links name
#include <string>
#include <vector>

#include "matchable_maker_generated.h"
#include "test_ok.h"



template<typename T>
std::vector<std::string> names_by_string()
{
    std::vector<std::string> names;
    for (auto const & v : T::variants_by_string())
        names.push_back(v.as_string());
    return names;
}



int main()
{
    test_ok ok;

    std::vector<std::string> const keyed{
        "APPLE", "Apple", "apple", "b", "Banana", "banana", "Cherry", "cherry", "D", "d", "E", "e",
        "F", "f", "G", "g", "H", "h", "Zebra", "zebra"
    };
    TEST_EQ(ok, names_by_string<Word::Type>() == keyed, true);
    for (int i = 0; i < (int) keyed.size(); ++i)
        TEST_EQ(ok, Word::from_string(keyed[i]).as_by_string_index(), i);

    std::vector<std::string> const plain{"Apple", "Banana", "apple", "banana"};
    TEST_EQ(ok, names_by_string<Plain::Type>() == plain, true);

    Linked::Type const give_up = Linked::esc_give_spc_up::grab();
    TEST_EQ(ok, give_up.as_syn(), give_up);
    TEST_EQ(ok, (int) give_up.as_syn_vect().size(), 40);
    for (int i = 0; i < (int) give_up.as_syn_vect().size(); ++i)
        TEST_EQ(ok, give_up.as_syn_vect()[i], Linked::from_string("w " + std::to_string(i)));
    TEST_EQ(ok, Linked::from_string("w 39").is_nil(), false);
    TEST_EQ(ok, Linked::from_string("w 0").as_syn().is_nil(), true);
    TEST_EQ(ok, give_up.as_fruit(), Plain::Banana::grab());
    std::vector<Plain::Type> const fruit{Plain::banana::grab(), Plain::Apple::grab()};
    TEST_EQ(ok, give_up.as_fruit_vect() == fruit, true);

    return ok();
}
