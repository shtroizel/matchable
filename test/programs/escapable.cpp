#include <cstdio>
#include <iostream>
#include <random>
#include <string>
#include <vector>

#include "matchable/matchable.h"
#include "test_ok.h"



MATCHABLE(
    special,
    esc_alignas,
    esc_alignof,
    esc_and,
    esc_and_eq,
    esc_asm,
    esc_atomic_cancel,
    esc_atomic_commit,
    esc_atomic_noexcept,
    esc_auto,
    esc_bitand,
    esc_bitor,
    esc_bool,
    esc_break,
    esc_case,
    esc_catch,
    esc_char,
    esc_char8_t,
    esc_char16_t,
    esc_char32_t,
    esc_class,
    esc_compl,
    esc_concept,
    esc_const,
    esc_consteval,
    esc_constexpr,
    esc_constinit,
    esc_const_cast,
    esc_continue,
    esc_co_await,
    esc_co_return,
    esc_co_yield,
    esc_decltype,
    esc_default,
    esc_delete,
    esc_do,
    esc_double,
    esc_dynamic_cast,
    esc_else,
    esc_enum,
    esc_explicit,
    esc_export,
    esc_extern,
    esc_false,
    esc_float,
    esc_for,
    esc_friend,
    esc_goto,
    esc_if,
    esc_inline,
    esc_int,
    esc_long,
    esc_mutable,
    esc_namespace,
    esc_new,
    esc_noexcept,
    esc_not,
    esc_not_eq,
    esc_nullptr,
    esc_operator,
    esc_or,
    esc_or_eq,
    esc_private,
    esc_protected,
    esc_public,
    esc_reflexpr,
    esc_register,
    esc_reinterpret_cast,
    esc_requires,
    esc_return,
    esc_short,
    esc_signed,
    esc_sizeof,
    esc_static,
    esc_static_assert,
    esc_static_cast,
    esc_struct,
    esc_switch,
    esc_synchronized,
    esc_template,
    esc_this,
    esc_thread_local,
    esc_throw,
    esc_true,
    esc_try,
    esc_typedef,
    esc_typeid,
    esc_typename,
    esc_union,
    esc_unsigned,
    esc_using,
    esc_virtual,
    esc_void,
    esc_volatile,
    esc_wchar_t,
    esc_while,
    esc_xor,
    esc_xor_eq,
    esc_assert,
    esc_clone,
    esc_create,
    esc_grab,
    esc_std
)
MATCHABLE(utf8, caf_xc3__xa9_, _xc3__x9c_ber, esc__xc3__xa9_t_xc3__xa9_)



// escape_all() and unescape_all() round trip symbols and bytes 128 and up next to each other and to text
// that spells no code
void check_round_trips(test_ok & ok)
{
    std::vector<std::string> const pieces{
        "a", "Z", "0", "q", " ", "&", "(", ")", "~", "-", "\xc3", "\xa9", "\xff", "\x80"
    };
    std::mt19937 rng{20261122};
    for (int i = 0; i < 20000; ++i)
    {
        std::string s;
        for (int n = (int) (rng() % 6) + 1; n > 0; --n)
            s += pieces[rng() % pieces.size()];
        TEST_EQ(ok, matchable::escapable::unescape_all(matchable::escapable::escape_all(s)), s);
    }
}



// unescape_all() as first written: each code in table order, replaced wherever it is found
std::string unescape_each_code_in_turn(std::string const & input)
{
    std::string unescaped{input};
    if (unescaped.substr(0, 4) == "esc_")
        unescaped.erase(0, 4);
    for (auto const & [code, symbol] : matchable::escapable::code_symbol_pairs())
    {
        size_t index = 0;
        while ((index = unescaped.find(code, index)) != std::string::npos)
        {
            unescaped.replace(index, code.size(), symbol);
            index += symbol.size();
        }
    }
    return unescaped;
}



bool codes_share_an_underscore(std::string const & s)
{
    bool code_before{false};
    for (size_t at = s.find('_'); at != std::string::npos;)
    {
        size_t const next = s.find('_', at + 1);
        if (next == std::string::npos)
            break;
        bool const code = matchable::escapable::unescape(s.substr(at, next - at + 1)).size() == 1;
        if (code && code_before)
            return true;
        code_before = code;
        at = next;
    }
    return false;
}



// unescape_all() gives what replacing each code in turn gives: for every string of up to 8 characters
// over "_ltg" (the codes _lt_ and _gt_, apart or sharing an underscore), and for strings made of codes,
// their names, underscores and other text
void check_unescapes_as_each_code_in_turn(test_ok & ok)
{
    int differ{0};
    auto const check = [&](std::string const & s)
    {
        if (matchable::escapable::unescape_all(s) != unescape_each_code_in_turn(s) && ++differ <= 10)
            TEST_EQ(ok, matchable::escapable::unescape_all(s), unescape_each_code_in_turn(s));
    };

    std::string const letters{"_ltg"};
    int checked{0};
    for (int length = 0, count = 1; length <= 8; ++length, count *= (int) letters.size())
    {
        for (int n = 0; n < count; ++n)
        {
            std::string s;
            for (int i = 0, rest = n; i < length; ++i, rest /= (int) letters.size())
                s += letters[rest % letters.size()];
            check(s);
            ++checked;
        }
    }
    TEST_EQ(ok, checked, 87381);

    auto const & pairs = matchable::escapable::code_symbol_pairs();
    std::vector<std::string> const other{"esc_", "esc", "x", "x8", "ff", "a", "Z", "0", " ", "!", "-"};
    std::mt19937 rng{20261205};
    int shared{0};
    for (int i = 0; i < 100000; ++i)
    {
        std::string s;
        for (int n = (int) (rng() % 8) + 1; n > 0; --n)
        {
            int const kind = (int) (rng() % 10);
            std::string const & code = pairs[rng() % (kind % 2 == 0 ? 32 : pairs.size())].first;
            if (kind < 3)
                s += code;
            else if (kind < 6)
                s += code.substr(1, code.size() - 2);
            else if (kind < 9)
                s += "_";
            else
                s += other[rng() % other.size()];
        }
        check(s);
        if (codes_share_an_underscore(s))
            ++shared;
    }
    TEST_EQ(ok, shared > 5000, true);
    TEST_EQ(ok, differ, 0);
}



void check_unescapes(test_ok & ok)
{
    using matchable::escapable::unescape_all;
    using S = std::string;

    TEST_EQ(ok, unescape_all(""), S(""));
    TEST_EQ(ok, unescape_all("plain"), S("plain"));
    TEST_EQ(ok, unescape_all("_"), S("_"));
    TEST_EQ(ok, unescape_all("__"), S("__"));
    TEST_EQ(ok, unescape_all("a_b"), S("a_b"));
    TEST_EQ(ok, unescape_all("a_b_c"), S("a_b_c"));
    TEST_EQ(ok, unescape_all("_spc"), S("_spc"));
    TEST_EQ(ok, unescape_all("spc_"), S("spc_"));
    TEST_EQ(ok, unescape_all("_spc_"), S(" "));
    TEST_EQ(ok, unescape_all("a_spc_b"), S("a b"));
    TEST_EQ(ok, unescape_all("_spc__spc_"), S("  "));
    TEST_EQ(ok, unescape_all("__spc_"), S("_ "));
    TEST_EQ(ok, unescape_all("_spc__"), S(" _"));
    TEST_EQ(ok, unescape_all("_spcx_"), S("_spcx_"));
    TEST_EQ(ok, unescape_all("_xspc_"), S("_xspc_"));
    TEST_EQ(ok, unescape_all("_SPC_"), S("_SPC_"));

    // only "esc_" at the start goes, and only once
    TEST_EQ(ok, unescape_all("esc_"), S(""));
    TEST_EQ(ok, unescape_all("esc"), S("esc"));
    TEST_EQ(ok, unescape_all("esc_esc_"), S("esc_"));
    TEST_EQ(ok, unescape_all("esc__spc_"), S(" "));
    TEST_EQ(ok, unescape_all("esc_spc_"), S("spc_"));
    TEST_EQ(ok, unescape_all("_esc_spc_"), S("_esc "));
    TEST_EQ(ok, unescape_all("a_spc_esc_"), S("a esc_"));

    // of two codes that share an underscore, the one first in code_symbol_pairs() is the code
    TEST_EQ(ok, unescape_all("_spc_bng_"), S(" bng_"));
    TEST_EQ(ok, unescape_all("_bng_spc_"), S("_bng "));
    TEST_EQ(ok, unescape_all("_lt_gt_"), S("<gt_"));
    TEST_EQ(ok, unescape_all("_gt_lt_"), S("_gt<"));
    TEST_EQ(ok, unescape_all("_tld_x80_"), S("~x80_"));
    TEST_EQ(ok, unescape_all("_x80_tld_"), S("_x80~"));
    TEST_EQ(ok, unescape_all("_xff_x80_"), S("_xff\x80"));
    // and of one code three times over, the first and the third
    TEST_EQ(ok, unescape_all("_spc_spc_spc_"), S(" spc "));
    TEST_EQ(ok, unescape_all("_bng_spc_bng_"), S("_bng bng_"));
    TEST_EQ(ok, unescape_all("_spc_bng_spc_"), S(" bng "));
    TEST_EQ(ok, unescape_all("_gt_lt_gt_eq_"), S("_gt<gt="));

    // bytes 128 and up have codes in lower case only, and bytes below have none
    TEST_EQ(ok, unescape_all("_x80_"), S("\x80"));
    TEST_EQ(ok, unescape_all("_xFF_"), S("_xFF_"));
    TEST_EQ(ok, unescape_all("_x7f_"), S("_x7f_"));
    TEST_EQ(ok, unescape_all("_x20_"), S("_x20_"));

    // every code: alone, within text, and all together in table order and against it
    std::string codes;
    std::string codes_reversed;
    std::string symbols;
    std::string symbols_reversed;
    for (auto const & [code, symbol] : matchable::escapable::code_symbol_pairs())
    {
        TEST_EQ(ok, unescape_all(code), symbol);
        TEST_EQ(ok, unescape_all("esc_" + code), symbol);
        TEST_EQ(ok, unescape_all("a_b" + code + "c_d"), "a_b" + symbol + "c_d");
        codes += code;
        symbols += symbol;
        codes_reversed = code + codes_reversed;
        symbols_reversed = symbol + symbols_reversed;
    }
    TEST_EQ(ok, (int) symbols.size(), 160);
    TEST_EQ(ok, unescape_all(codes), symbols);
    TEST_EQ(ok, unescape_all(codes_reversed), symbols_reversed);
    TEST_EQ(ok, unescape_all(codes + codes_reversed + codes), symbols + symbols_reversed + symbols);

    std::string long_name{"esc_"};
    std::string long_string;
    for (int i = 0; i < 2000; ++i)
    {
        long_name += i % 3 == 0 ? "word_spc_" : i % 3 == 1 ? "_xc3__xa9__mns_" : "a_b_sqt_";
        long_string += i % 3 == 0 ? "word " : i % 3 == 1 ? "\xc3\xa9-" : "a_b'";
    }
    TEST_EQ(ok, unescape_all(long_name), long_string);
}



int main()
{
    test_ok ok;

    std::cout << "special by index:" << std::endl;
    for (auto s : special::variants())
    {
        std::cout << "    " << s << std::endl;
        TEST_EQ(ok, s.as_identifier_string().substr(0, 4), std::string("esc_"));
        TEST_EQ(ok, s.as_identifier_string().substr(4, s.as_identifier_string().size()), s.as_string());
        TEST_EQ(ok, matchable::escapable::unescape_all(s.as_identifier_string()), s.as_string());
    }
    std::cout << std::endl << "special by string:" << std::endl;
    for (auto s : special::variants_by_string())
        std::cout << "    " << s << std::endl;

    std::cout << "\nescape codes:" << std::endl;
    for (auto const & [code, symbol] : matchable::escapable::code_symbol_pairs())
        std::cout << "    " << code << " matches '" << symbol << "'" << std::endl;

    auto s = special::from_string("xor_eq");
    TEST_EQ(ok, s, special::esc_xor_eq::grab());
    TEST_EQ(ok, s, special::from_identifier_string("esc_xor_eq"));

    std::string esc{"_"};
    TEST_EQ(ok, esc, matchable::escapable::escape(esc));

    esc = "1";
    TEST_EQ(ok, esc, matchable::escapable::escape(esc));

    esc = "s";
    TEST_EQ(ok, esc, matchable::escapable::escape(esc));

    for (int byte = 128; byte < 256; ++byte)
    {
        char code[8];
        std::snprintf(code, sizeof(code), "_x%02x_", byte);
        std::string const raw(1, (char) byte);
        TEST_EQ(ok, matchable::escapable::escape(raw), std::string(code));
        TEST_EQ(ok, matchable::escapable::unescape(code), raw);
        TEST_EQ(ok, matchable::escapable::unescape_all(code), raw);
    }
    check_round_trips(ok);
    check_unescapes_as_each_code_in_turn(ok);
    check_unescapes(ok);

    // codes next to each other each keep both of their own underscores
    TEST_EQ(ok, matchable::escapable::unescape_all("_parl__und__parl_"), std::string("(&("));
    TEST_EQ(ok, matchable::escapable::unescape_all("_parl_und_parl_"), std::string("_parl&parl_"));

    TEST_EQ(ok, utf8::caf_xc3__xa9_::grab().as_string(), std::string("caf\xc3\xa9"));
    TEST_EQ(ok, utf8::_xc3__x9c_ber::grab().as_string(), std::string("\xc3\x9c" "ber"));
    TEST_EQ(ok, utf8::esc__xc3__xa9_t_xc3__xa9_::grab().as_string(), std::string("\xc3\xa9t\xc3\xa9"));
    TEST_EQ(ok, utf8::from_string("caf\xc3\xa9"), utf8::caf_xc3__xa9_::grab());
    TEST_EQ(ok, utf8::variants_by_string()[0], utf8::caf_xc3__xa9_::grab());
    TEST_EQ(ok, utf8::variants_by_string()[1], utf8::_xc3__x9c_ber::grab());
    TEST_EQ(ok, matchable::escapable::escape_all("caf\xc3\xa9"), std::string("caf_xc3__xa9_"));

    return ok();
}
