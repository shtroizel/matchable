// Xlib defines these words as macros (X11/Xlib.h and X11/X.h), and FLTK's FL/x.H brings them in, so a
// file that includes either before matchable's header must still compile, and its bool properties work
#define Bool int
#define Status int
#define True 1
#define False 0
#define None 0L
#define Success 0

#include "matchable/matchable.h"
#include "test_ok.h"



PROPERTYx1_MATCHABLE(bool, mapped, Pane, top, bottom)
MATCHABLE_VARIANT_PROPERTY_VALUE(Pane, top, mapped, true)

static matchable::MatchBox<Pane::Type, bool> shown(false);



int main()
{
    test_ok ok;

    TEST_EQ(ok, Pane::top::grab().as_mapped(), true);
    TEST_EQ(ok, Pane::bottom::grab().as_mapped(), false);
    Pane::bottom::grab().set_mapped(true);
    TEST_EQ(ok, Pane::bottom::grab().as_mapped(), true);

    shown.set(Pane::top::grab(), true);
    TEST_EQ(ok, shown.at(Pane::top::grab()), true);
    TEST_EQ(ok, shown.at(Pane::bottom::grab()), false);

    Bool const x_bool = True;
    TEST_EQ(ok, x_bool, 1);

    return ok();
}
