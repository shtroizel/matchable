// a unit whose matchables are its own, built as a loadable module with MATCHABLE_DESTROY_STATICS. Its one
// function builds each kind of storage matchable keeps and gives the number of checks that failed
#include <string>
#include <vector>

#include "matchable/matchable.h"



PROPERTYx2_MATCHABLE(int, id, std::string, note, Kept, alpha, esc_bravo_spc_charlie, delta)
GROW_MATCHABLE(Kept, echo)
MATCHABLE_VARIANT_PROPERTY_VALUE(Kept, alpha, id, 1)
MATCHABLE_VARIANT_PROPERTY_VALUES(Kept, delta, note, "a note long enough to be kept on the heap", "two")
MATCHABLE_NIL_PROPERTY_VALUE(Kept, note, "the nil note, long enough to be kept on the heap")
MATCHABLE_NIL_PROPERTY_VALUES(Kept, note, "the nil notes, long enough to be kept on the heap")



namespace
{
    int observed{0};
}


extern "C" int destroy_statics_unit_failures()
{
    int failures = 0;
    auto const check = [&failures](bool passed) { if (!passed) ++failures; };

    check(Kept::variants().size() == 4);
    check(Kept::from_string("bravo charlie") == Kept::esc_bravo_spc_charlie::grab());
    check(Kept::from_string("echo").as_by_string_index() == 3);
#ifndef MATCHABLE_OMIT_BY_INDEX
    check(Kept::from_index(3) == Kept::echo::grab());
#endif
    check(Kept::alpha::grab().as_id() == 1);
    check(Kept::delta::grab().as_note_vect().size() == 2);
    check(Kept::nil.as_string() == "nil");
    check(Kept::nil.as_identifier_string() == "nil");
    check(Kept::nil.as_note_vect().size() == 1);
    check(matchable::escapable::escape_all("a b") == "a_spc_b");

    Kept::alpha::grab().add_id_observer("count", []() { ++observed; });
    Kept::delta::grab().add_note_vect_observer("count", []() { ++observed; });
    Kept::nil.add_note_observer("count", []() { ++observed; });
    Kept::nil.add_note_vect_observer("count", []() { ++observed; });
    Kept::alpha::grab().set_id(2);
    Kept::delta::grab().set_note_vect({"another note, long enough to be kept on the heap"});
    Kept::nil.set_note("another nil note, long enough to be kept on the heap");
    Kept::nil.set_note_vect({});
    check(observed == 4);
    check(Kept::alpha::grab().as_id() == 2);

    return failures;
}
