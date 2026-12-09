#include <matchable/MatchableMaker.h>

#include <algorithm>
#include <cstdio>
#include <functional>
#include <map>
#include <iostream>
#include <string_view>

#include <matchable/matchable.h>



namespace matchable
{
    namespace
    {
        size_t const no_position{(size_t) -1};
    }


    void Matchable::add_variant(std::string const & variant_name)
    {
        if (position_of(variant_name) != no_position)
            return;

        MatchableVariant v;
        v.variant_name = variant_name;
        variant_list.push_back(v);
        index_last_variant();
    }


    void Matchable::add_variant(MatchableVariant const & variant)
    {
        if (position_of(variant.variant_name) != no_position)
            return;

        variant_list.push_back(variant);
        index_last_variant();
    }


    void Matchable::del_variant(std::string const & variant_name)
    {
        size_t const position = position_of(variant_name);
        if (position == no_position)
            return;

        variant_list.erase(variant_list.begin() + position);
        reindex();
    }


    std::vector<MatchableVariant> const & Matchable::variants() const
    {
        return variant_list;
    }


    void Matchable::variants_starting_with(std::string const & prefix, std::vector<std::string> & result)
    {
        result.clear();
        for (auto const & v : variant_list)
        {
            if (v.variant_name.size() < prefix.size())
                continue;

            if (prefix == v.variant_name.substr(0, prefix.size()))
                result.push_back(v.variant_name);
        }
    }


    bool Matchable::has_variant(std::string const & variant_name)
    {
        return position_of(variant_name) != no_position;
    }


    bool Matchable::add_property(std::string const & property_type, std::string const & property_name)
    {
        for (auto const & [type, name] : property_types_and_names)
            if (name == property_name)
                return false;

        property_types_and_names.push_back(std::make_pair(property_type, property_name));
        return true;
    }


    set_property_status::Type Matchable::set_property(
        std::string const & variant_name,
        std::string const & property_name,
        std::string const & value
    )
    {
        size_t position{0};
        set_property_status::Type ret = verify_property_and_variant(property_name, variant_name, position);
        if (ret != set_property_status::success::grab())
            return ret;

        auto & properties = variant_list[position].properties;
        auto property_iter = std::find_if(
            properties.begin(),
            properties.end(),
            [&](auto const & s) { return std::get<0>(s) == property_name; }
        );

        if (property_iter != properties.end())
            std::get<1>(*property_iter) = value;
        else
            properties.push_back(std::make_tuple(property_name, value, std::vector<std::string>{}));

        return ret;
    }


    set_propertyvect_status::Type Matchable::set_propertyvect(
        std::string const & variant_name,
        std::string const & property_name,
        std::vector<std::string> const & values
    )
    {
        size_t position{0};
        set_property_status::Type ret = verify_property_and_variant(property_name, variant_name, position);
        if (ret != set_property_status::success::grab())
            return ret;

        auto & properties = variant_list[position].properties;
        auto property_iter = std::find_if(
            properties.begin(),
            properties.end(),
            [&](auto const & s) { return std::get<0>(s) == property_name; }
        );

        if (property_iter != properties.end())
            std::get<2>(*property_iter) = values;
        else
            properties.push_back(std::make_tuple(property_name, "", values));

        return ret;
    }


    void Matchable::get_property(
        std::string const & variant_name,
        std::string const & property_name,
        std::string & property_value
    )
    {
        size_t position{0};
        set_property_status::Type ret = verify_property_and_variant(property_name, variant_name, position);
        if (ret != set_property_status::success::grab())
            return;

        auto const & properties = variant_list[position].properties;
        auto property_iter = std::find_if(
            properties.begin(),
            properties.end(),
            [&](auto const & s) { return std::get<0>(s) == property_name; }
        );

        if (property_iter != properties.end())
            property_value = std::get<1>(*property_iter);
    }



    void Matchable::get_propertyvect(
        std::string const & variant_name,
        std::string const & property_name,
        std::vector<std::string> & property_values
    )
    {
        size_t position{0};
        set_property_status::Type ret = verify_property_and_variant(property_name, variant_name, position);
        if (ret != set_property_status::success::grab())
        {
            std::cout << "verify failed with: " << ret << std::endl;
            return;
        }

        auto const & properties = variant_list[position].properties;
        auto property_iter = std::find_if(
            properties.begin(),
            properties.end(),
            [&](auto const & s) { return std::get<0>(s) == property_name; }
        );

        if (property_iter != properties.end())
            property_values = std::get<2>(*property_iter);
    }


    set_property_status::Type Matchable::verify_property_and_variant(
        std::string const & property,
        std::string const & variant,
        size_t & position
    ) const
    {
        // verify property exists (has been added by add_property())
        {
            auto t_and_n_iter = std::find_if(
                property_types_and_names.begin(),
                property_types_and_names.end(),
                [&](auto const & t_and_n) { return t_and_n.second == property; }
            );
            if (t_and_n_iter == property_types_and_names.end())
                return set_property_status::property_lookup_failed::grab();
        }

        // verify add_variant() called for given variant
        size_t const found = position_of(variant);
        if (found == no_position)
            return set_property_status::variant_lookup_failed::grab();

        // only change position on success
        position = found;
        return set_property_status::success::grab();
    }


    size_t Matchable::position_of(std::string const & variant_name) const
    {
        if (slots.empty())
            return no_position;

        size_t const mask{slots.size() - 1};
        for (size_t s = std::hash<std::string>{}(variant_name) & mask; slots[s] != 0; s = (s + 1) & mask)
            if (variant_list[slots[s] - 1].variant_name == variant_name)
                return slots[s] - 1;

        return no_position;
    }


    // at least half of the slots stay free, so a probe for a missing name soon reaches a free slot
    void Matchable::index_last_variant()
    {
        if (2 * variant_list.size() > slots.size())
            reindex();
        else
            place(variant_list.size() - 1);
    }


    void Matchable::place(size_t position)
    {
        size_t const mask{slots.size() - 1};
        size_t s = std::hash<std::string>{}(variant_list[position].variant_name) & mask;
        while (slots[s] != 0)
            s = (s + 1) & mask;
        slots[s] = position + 1;
    }


    void Matchable::reindex()
    {
        size_t size{16};
        while (size < 2 * variant_list.size())
            size *= 2;

        slots.assign(size, 0);
        for (size_t position = 0; position < variant_list.size(); ++position)
            place(position);
    }



    MatchableMaker::MatchableMaker()
    {
    }


    MatchableMaker::~MatchableMaker()
    {
        for (auto & [n, m] : matchables)
            delete m;

        matchables.clear();
    }


    Matchable * MatchableMaker::grab(std::string const & m)
    {
        auto lb = matchables.lower_bound(m);
        if (lb != matchables.end() && !(matchables.key_comp()(m, lb->first)))
            return lb->second;

        Matchable * new_m = new Matchable;
        new_m->name = m;
        matchables.insert(lb, std::make_pair(m, new_m));
        return new_m;
    }


    // the first word of each line a variant doesn't start; esc_matchable is the word matchable, which as a
    // plain name would hide the namespace
    MATCHABLE(TextLine, attribute, include, esc_matchable);

    // the first word of each declaration, the indented lines under a matchable line
    MATCHABLE(TextDeclaration, names, property, sortkey);


    namespace
    {
        std::string const text_form_start{"# matchable text "};
        std::string const text_form_line{text_form_start + "1"};
        constexpr size_t npos{std::string_view::npos};

        // characters written as a backslash and a letter, and those letters; the space comes first, since
        // only text_escaped() writes it that way
        std::string_view const lettered{" \t\n\r"};
        std::string_view const letters{"stnr"};


        // adds ch with tabs, line ends and backslashes escaped, and a backslash before a character in extra
        void add_escaped(std::string & to, char const ch, std::string_view extra)
        {
            size_t const letter = lettered.find(ch, 1);
            if (letter != npos || ch == '\\' || extra.find(ch) != npos)
                to += '\\';
            to += letter == npos ? ch : letters[letter];
        }


        // escapes tabs, line ends and backslashes, and puts a backslash before each character in extra
        std::string escaped(std::string const & s, std::string_view extra = "")
        {
            std::string ret;
            ret.reserve(s.size());
            for (char const ch : s)
                add_escaped(ret, ch, extra);
            return ret;
        }


        // escaped() for the text form, where two or more spaces in a row part a line's fields: a space at
        // either edge or after another space is written \s, so no text ends in a space or holds two spaces
        std::string text_escaped(std::string const & s, std::string_view extra = "")
        {
            std::string ret;
            ret.reserve(s.size());
            for (size_t i = 0; i < s.size(); ++i)
            {
                if (s[i] == ' ' && (i == 0 || i + 1 == s.size() || s[i - 1] == ' '))
                    ret += "\\s";
                else
                    add_escaped(ret, s[i], extra);
            }
            return ret;
        }


        // the characters from begin to end, where a backslash keeps the next one and \s, \t, \n and \r
        // stand for a space, a tab and line ends
        std::string unescaped(std::string const & s, size_t begin, size_t end)
        {
            std::string ret;
            ret.reserve(end - begin);
            for (size_t i = begin; i < end; ++i)
            {
                if (s[i] != '\\')
                {
                    ret += s[i];
                }
                else if (++i < end)
                {
                    size_t const letter = letters.find(s[i]);
                    ret += letter == npos ? s[i] : lettered[letter];
                }
            }
            return ret;
        }


        // the first of chars from begin, or end
        size_t find_in(std::string const & s, size_t begin, size_t end, std::string_view chars)
        {
            for (size_t i = begin; i < end; ++i)
                if (chars.find(s[i]) != npos)
                    return i;
            return end;
        }


        // where the first run of two or more spaces starts from begin, or end
        size_t find_gap(std::string const & s, size_t begin, size_t end)
        {
            for (size_t i = begin; i + 1 < end; ++i)
                if (s[i] == ' ' && s[i + 1] == ' ')
                    return i;
            return end;
        }


        // the first character from begin that is no space, or end
        size_t find_non_space(std::string const & s, size_t begin, size_t end)
        {
            return std::min(s.find_first_not_of(' ', begin), end);
        }


        // the first of stops from begin that no backslash escapes, or end
        size_t find_unescaped(std::string const & s, size_t begin, size_t end, std::string_view stops)
        {
            for (size_t i = begin; i < end; ++i)
            {
                if (s[i] == '\\')
                    ++i;
                else if (stops.find(s[i]) != npos)
                    return i;
            }
            return end;
        }


        // where the last run of spaces that no backslash escapes starts and where it ends, from begin, or
        // end for both
        std::pair<size_t, size_t> last_spaces(std::string const & s, size_t begin, size_t end)
        {
            std::pair<size_t, size_t> ret{end, end};
            for (size_t i = begin; i < end; ++i)
            {
                if (s[i] == '\\')
                {
                    ++i;
                }
                else if (s[i] == ' ')
                {
                    if (ret.second != i)
                        ret.first = i;
                    ret.second = i + 1;
                }
            }
            return ret;
        }


        // whether the characters from begin to end start or end with a space that no backslash escapes
        bool edged_by_space(std::string const & s, size_t begin, size_t end)
        {
            bool space{false};
            for (size_t i = begin; i < end; ++i)
            {
                space = s[i] == ' ';
                if (space && i == begin)
                    return true;
                if (s[i] == '\\')
                    ++i;
            }
            return space;
        }


        // whether a value from begin to end, or for a vector any of its values, is edged by a space
        bool has_edge_space(std::string const & s, size_t begin, size_t end, bool const is_vector)
        {
            for (size_t element = begin;;)
            {
                size_t const element_end = is_vector ? find_unescaped(s, element, end, ",") : end;
                if (edged_by_space(s, element, element_end))
                    return true;
                if (element_end == end)
                    return false;
                element = element_end + 1;
            }
        }


        // the values of a vector, split at the commas no backslash escapes
        std::vector<std::string> unescaped_values(std::string const & s, size_t begin, size_t end)
        {
            std::vector<std::string> ret;
            for (size_t element = begin;;)
            {
                size_t const element_end = find_unescaped(s, element, end, ",");
                ret.push_back(unescaped(s, element, element_end));
                if (element_end == end)
                    return ret;
                element = element_end + 1;
            }
        }


        bool starts_with(std::string const & s, size_t begin, size_t end, std::string_view prefix)
        {
            return end - begin >= prefix.size() && s.compare(begin, prefix.size(), prefix) == 0;
        }


        // a variant's name starts its line, with a backslash in front where the line would otherwise read
        // as blank, a comment or a TextLine
        std::string name_field(std::string const & name)
        {
            std::string ret = text_escaped(name);
            bool const reads_as_other_line = ret.empty() || ret[0] == '#' ||
                    !TextLine::from_string(ret.substr(0, ret.find(' '))).is_nil();
            if (reads_as_other_line)
                ret.insert(0, "\\");
            return ret;
        }


        // a space and s, or nothing for an empty s, so that no line ends in a space
        std::string spaced(std::string const & s)
        {
            return s.empty() ? s : " " + s;
        }


        // s as a C++ string literal; ? takes a backslash too, so no trigraph forms
        std::string string_literal(std::string const & s)
        {
            return "\"" + escaped(s, "\"?") + "\"";
        }


        // whether an attribute's key or a property's type or name is empty: none of them means anything,
        // the text form can't write one, and a header that declares such a property doesn't compile
        bool has_empty_name(
            std::vector<std::pair<std::string, std::string>> const & attributes,
            std::map<std::string, Matchable *> const & matchables
        )
        {
            for (auto const & [key, value] : attributes)
                if (key.empty())
                    return true;
            for (auto const & [name, m] : matchables)
                for (auto const & [type, property] : m->property_types_and_names)
                    if (type.empty() || property.empty())
                        return true;
            return false;
        }


        bool is_string_name(std::string const & name)
        {
            return name.compare(0, 4, "esc_") == 0 &&
                    "esc_" + escapable::escape_all(escapable::unescape_all(name)) == name;
        }


        // turns a string into the variant name that escapes it; false for a string no name gives back
        bool name_of_string(std::string & s)
        {
            std::string name = "esc_" + escapable::escape_all(s);
            if (escapable::unescape_all(name) != s)
                return false;
            s = std::move(name);
            return true;
        }


        // the matchable whose variants a property's values name: the maker's X for a property of type
        // X::Type, and nullptr for a property of any other type
        Matchable * named_by(
            Matchable const & m,
            std::string const & property,
            std::map<std::string, Matchable *> const & matchables
        )
        {
            static std::string const ending{"::Type"};
            for (auto const & [type, name] : m.property_types_and_names)
            {
                if (name != property)
                    continue;
                if (type.size() <= ending.size() ||
                        type.compare(type.size() - ending.size(), ending.size(), ending) != 0)
                    return nullptr;
                auto const found = matchables.find(type.substr(0, type.size() - ending.size()));
                return found == matchables.end() ? nullptr : found->second;
            }
            return nullptr;
        }


        // whether every value of a property of a matchable's type names a variant of that matchable
        bool values_name_variants(std::map<std::string, Matchable *> const & matchables)
        {
            for (auto const & [matchable_name, m] : matchables)
            {
                for (auto const & variant : m->variants())
                {
                    for (auto const & [property, value, values] : variant.properties)
                    {
                        Matchable * const named = named_by(*m, property, matchables);
                        if (nullptr == named)
                            continue;
                        if (!value.empty() && !named->has_variant(value))
                            return false;
                        for (auto const & element : values)
                            if (!named->has_variant(element))
                                return false;
                    }
                }
            }
            return true;
        }


        // a value as a header spells it: the name for the grab() of a variant of named, and the value
        // itself for anything else
        std::string value_read(Matchable const * const named, std::string const & value)
        {
            static std::string const ending{"::grab()"};
            if (nullptr == named)
                return value;
            std::string const start{named->name + "::"};
            if (value.size() <= start.size() + ending.size() ||
                    value.compare(0, start.size(), start) != 0 ||
                    value.compare(value.size() - ending.size(), ending.size(), ending) != 0)
                return value;
            return value.substr(start.size(), value.size() - start.size() - ending.size());
        }


        // adds a value as a header spells it: the grab() of the variant of named, or the value itself
        void add_value(std::string & to, Matchable const * const named, std::string const & value)
        {
            if (nullptr == named)
            {
                to += value;
                return;
            }
            to += named->name;
            to += "::";
            to += value;
            to += "::grab()";
        }


        bool write_all(FILE * f, std::string & text)
        {
            bool const written = fwrite(text.data(), 1, text.size(), f) == text.size();
            text.clear();
            return written;
        }
    }


    save__status::Type MatchableMaker::save_as(
        std::string const & filename,
        save__content::Flags const & content,
        save__grow_mode::Type mode
    )
    {
        if (
            !content.is_set(save__content::generated_matchable::grab()) &&
            !content.is_set(save__content::matchables::grab())
        )
            return save__status::no_content::grab();

        bool handled{false};
        bool grow_always{false};
        mode.match_strict({
            {save__grow_mode::wrap::grab(), [&](){ handled = true; }},
            {save__grow_mode::always::grab(), [&](){ handled = true; grow_always = true; }},
        });
        if (!handled)
            return save__status::no_grow_mode::grab();
        if (has_empty_name(attributes, matchables))
            return save__status::empty_name::grab();
        if (!values_name_variants(matchables))
            return save__status::value_not_a_variant::grab();

        FILE * f = fopen(filename.c_str(), "w");
        if (nullptr == f)
            return save__status::io_error::grab();

        save__status::Type ret{save__status::success::grab()};

        {
            std::string preamble{"#pragma once\n\n\n#include <matchable/matchable.h>\n"
                                 "#include <matchable/matchable_fwd.h>\n"};
            for (auto const & header : includes)
                preamble += "#include <" + header + ">\n";
            if (!attributes.empty())
                preamble += "\n";
            for (auto const & [key, value] : attributes)
                preamble +=
                        "MATCHABLE_ATTRIBUTE(" + string_literal(key) + ", " + string_literal(value) + ")\n";
            preamble += "\n\n\n";
            if (fputs(preamble.c_str(), f) == EOF)
                goto save_io_error;
        }

        // if we need matchable 'generated_matchable' with variants for each matchable in the maker
        if (content.is_set(save__content::generated_matchable::grab()))
        {
            char const * opener =
                    grow_always ? "GROW_MATCHABLE(generated_matchable" : "MATCHABLE(generated_matchable";
            if (fputs(opener, f) == EOF)
                goto save_io_error;
            int matchable_count{0};
            for (auto const & [name, m] : matchables)
            {
                ++matchable_count;
                if (matchable_count % 17 == 0)
                {
                    if (fputs(")\nGROW_MATCHABLE(generated_matchable", f) == EOF)
                        goto save_io_error;
                }
                if (fputs(", ", f) == EOF)
                    goto save_io_error;

                if (fputs(name.c_str(), f) == EOF)
                    goto save_io_error;
            }
            if (fputs(")\n", f) == EOF)
                goto save_io_error;
        }

        if (content.is_set(save__content::matchables::grab()))
        {
            // table recording whether each matchable has been written/saved (processed)
            std::map<std::string, bool> processed;
            for (auto const & [name, m] : matchables)
                processed.insert({name, false});

            // if just growing then the order does not matter,
            // so just go through them all and grow grow grow
            if (grow_always)
            {
                for (auto const & [name, m] : matchables)
                {
                    std::string printed_matchable = print_matchable(*m, mode);
                    assert(printed_matchable.size());
                    processed[name] = true;
                    if (fputs(printed_matchable.c_str(), f) == EOF)
                        goto save_io_error;
                }
            }
            // not always growing means we provide definitions
            // initial definitions must be resolved so that dependency definitions occur first
            //   - this is an issue when matchables and their matchable properties are saved together
            else
            {
                // first forward declare all matchables resolving any dependency to self
                for (auto const & [name, m] : matchables)
                    if (fputs(print_matchable_fwd(*m).c_str(), f) == EOF)
                        goto save_io_error;

                // for each iteration of the following while(), processed_count must be incremented...
                // unchanged processed_count at end of iteration means we have cyclic dependencies!
                int processed_count{0};
                while (processed_count < (int) processed.size())
                {
                    int const prev_processed_count{processed_count};

                    for (auto const & [name, m] : matchables)
                    {
                        if (processed[name])
                            continue;

                        // ready means all dependencies to other matchables within this maker have already
                        // been printed.
                        bool ready{true};
                        for (auto const & [s_type, s_name] : m->property_types_and_names)
                        {
                            static std::string const matchable_type_ending{"::Type"};
                            size_t const ending_size{matchable_type_ending.size()};
                            size_t const ending_at{s_type.size() - ending_size};
                            if (
                                s_type.size() > ending_size &&
                                s_type.compare(ending_at, ending_size, matchable_type_ending) == 0
                            )
                            {
                                // get the matchable's 'namespace' name (if it is indeed a matchable at all)
                                std::string const s_type_without_ending{
                                    s_type.substr(0, s_type.size() - matchable_type_ending.size())
                                };

                                // if not self dependency (would be ok since we forward declared earlier) &&
                                // if this matchable dependency is also one of those to be saved &&
                                // if this matchable dependency has yet to be written then
                                //     we still have unprocessed dependencies
                                //     we must wait (stop looking at properties and skip to next matchable)
                                auto const dependency = processed.find(s_type_without_ending);
                                if (
                                    s_type_without_ending != name &&
                                    dependency != processed.end() &&
                                    !dependency->second
                                )
                                {
                                    ready = false;
                                    break;
                                }
                            }
                        }
                        if (!ready) // dependencies exist that have yet to be written, skip and try later
                            continue;

                        // we are ready so write the matchable and record that we did so...
                        std::string const printed_matchable{print_matchable(*m, mode)};
                        if (fputs(printed_matchable.c_str(), f) == EOF)
                            goto save_io_error;

                        processed[name] = true;
                        processed_count++;
                    }

                    // if we went through all the matchables and none of them were ready
                    if (prev_processed_count == processed_count)
                    {
                        ret = save__status::cyclic_dependencies::grab();
                        std::cout << "WARNING! cyclic dependencies detected and omitted!" << std::endl;
                        for (auto const & [name, p] : processed)
                        {
                            if (!p)
                            {
                                std::cout << "    " << name << " : ";
                                for (auto const & [t, n] : matchables[name]->property_types_and_names)
                                    std::cout << " " << n;
                                std::cout << std::endl;
                            }
                        }
                        break;
                    }
                } // while matchables still need to be processed
            } // not always growing

            // initialize properties
            for (auto const & [name, m] : matchables)
                if (processed[name])
                    if (fputs(print_set_property(*m).c_str(), f) == EOF)
                        goto save_io_error;
        }

        goto save_cleanup;

save_io_error:
        ret = save__status::io_error::grab();

save_cleanup:
        if (fclose(f) == EOF)
            ret = save__status::io_error::grab();
        return ret;
    }


    save__status::Type MatchableMaker::save_as_text(std::string const & filename)
    {
        if (has_empty_name(attributes, matchables))
            return save__status::empty_name::grab();
        for (auto const & [name, m] : matchables)
            if (m->names_are_strings)
                for (auto const & v : m->variant_list)
                    if (!is_string_name(v.variant_name))
                        return save__status::name_not_a_string::grab();
        if (!values_name_variants(matchables))
            return save__status::value_not_a_variant::grab();

        FILE * f = fopen(filename.c_str(), "wb");
        if (nullptr == f)
            return save__status::io_error::grab();

        bool written{true};
        std::string text{text_form_line + "\n"};
        for (auto const & header : includes)
            text += "include" + spaced(text_escaped(header)) + "\n";
        for (auto const & [key, value] : attributes)
            text += "attribute " + text_escaped(key, " ") + spaced(text_escaped(value)) + "\n";

        for (auto const & [name, m] : matchables)
        {
            text += "matchable" + spaced(text_escaped(name)) + "\n";
            if (m->names_are_strings)
                text += "  names strings\n";
            if (!m->sortkey.empty())
                text += "  sortkey " + text_escaped(m->sortkey) + "\n";
            for (auto const & [type, property] : m->property_types_and_names)
                text += "  property " + text_escaped(type) + " " + text_escaped(property, " ") + "\n";

            for (auto const & v : m->variant_list)
            {
                text += name_field(
                    m->names_are_strings ? escapable::unescape_all(v.variant_name) : v.variant_name
                );
                for (auto const & [property, value, values] : v.properties)
                {
                    Matchable const * const named = named_by(*m, property, matchables);
                    bool const spelled = nullptr != named && named->names_are_strings;
                    auto const written = [spelled](std::string const & s, std::string_view extra)
                    {
                        return text_escaped(spelled ? escapable::unescape_all(s) : s, extra);
                    };
                    if (!value.empty())
                        text += "  " + text_escaped(property, "=[") + "=" + written(value, "");
                    if (!values.empty())
                    {
                        text += "  " + text_escaped(property, "=[") + "[]=";
                        for (size_t i = 0; i < values.size(); ++i)
                            text += (i == 0 ? "" : ",") + written(values[i], ",");
                    }
                }
                text += "\n";

                if (text.size() >= 1 << 20)
                    written = write_all(f, text) && written;
            }
        }
        written = write_all(f, text) && written;

        if (fclose(f) == EOF || !written)
            return save__status::io_error::grab();
        return save__status::success::grab();
    }


    MATCHABLE(
        MatchableKeyword,
        esc_MATCHABLE_FWD,
        esc_MATCHABLE_SORTKEY,
        esc_MATCHABLE_ATTRIBUTE,
        esc_MATCHABLE_NAMES_STRINGS,
        esc_MATCHABLE,
        esc_PROPERTYx1_MATCHABLE,
        esc_PROPERTYx2_MATCHABLE,
        esc_PROPERTYx3_MATCHABLE,
        esc_PROPERTYx4_MATCHABLE,
        esc_PROPERTYx5_MATCHABLE,
        esc_PROPERTYx6_MATCHABLE,
        esc_PROPERTYx7_MATCHABLE,
        esc_PROPERTYx8_MATCHABLE,
        esc_PROPERTYx9_MATCHABLE,
        esc_PROPERTYx10_MATCHABLE,
        esc_PROPERTYx11_MATCHABLE,
        esc_PROPERTYx12_MATCHABLE,
        esc_PROPERTYx13_MATCHABLE,
        esc_PROPERTYx14_MATCHABLE,
        esc_PROPERTYx15_MATCHABLE,
        esc_PROPERTYx16_MATCHABLE,
        esc_PROPERTYx17_MATCHABLE,
        esc_PROPERTYx18_MATCHABLE,
        esc_PROPERTYx19_MATCHABLE,
        esc_PROPERTYx20_MATCHABLE,
        esc_PROPERTYx21_MATCHABLE,
        esc_GROW_MATCHABLE,
        esc_MATCHABLE_VARIANT_PROPERTY_VALUE,
        esc_MATCHABLE_VARIANT_PROPERTY_VALUES
    );


    namespace
    {
        std::string trim(std::string const & s)
        {
            static char const * const whitespace{" \t\r\n"};
            size_t const first = s.find_first_not_of(whitespace);
            if (first == std::string::npos)
                return "";
            return s.substr(first, s.find_last_not_of(whitespace) - first + 1);
        }


        // records the header of an #include line (spaces already removed) that save_as() did not write
        // itself, once
        void read_include(std::string const & line, std::vector<std::string> & includes)
        {
            static std::string const directive{"#include<"};
            if (line.compare(0, directive.size(), directive) != 0 || line.back() != '>')
                return;
            std::string const header = line.substr(directive.size(), line.size() - directive.size() - 1);
            if (header == "matchable/matchable.h" || header == "matchable/matchable_fwd.h")
                return;
            if (std::find(includes.begin(), includes.end(), header) == includes.end())
                includes.push_back(header);
        }
    }


    load__status::Type MatchableMaker::load(std::string const & filename)
    {
        FILE * f = fopen(filename.c_str(), "r");

        if (nullptr == f)
            return load__status::io_error::grab();

        {
            std::string start(text_form_start.size(), '\0');
            if (fread(start.data(), 1, start.size(), f) == start.size() && start == text_form_start)
            {
                std::string text{start};
                char buffer[1 << 16];
                for (size_t got; (got = fread(buffer, 1, sizeof buffer, f)) > 0;)
                    text.append(buffer, got);
                bool const read_error{ferror(f) != 0};
                fclose(f);
                if (read_error)
                    return load__status::io_error::grab();
                return load_text(text);
            }
            rewind(f);
        }

        load__status::Type ret{load__status::success::grab()};

        int ch;
        std::string str;
        MatchableKeyword::Type keyword;
        std::vector<std::string> args;
        int paren_balance{0};
        char quote{0};
        bool escaped{false};

        // loop over header file containing matchable keywords character by character
        while (true)
        {
            keyword = MatchableKeyword::nil;
            args.clear();

            // read next valid keyword
            while (keyword.is_nil())
            {
                str.clear();

                while (true)
                {
                    ch = fgetc(f);

                    if (ch == EOF)
                        goto load_end;

                    if (ch == '(' || ch == 10 || ch == 13)
                        break;

                    if (ch == ' ')
                        continue;

                    str += (char) ch;
                }

                if (ch == '(')
                    keyword = MatchableKeyword::from_string(str);
                else
                    read_include(str, includes);
            }

            // read keyword's arguments (populate "args"), splitting where the preprocessor would
            while (true)
            {
                str.clear();
                paren_balance = 0;
                quote = 0;
                escaped = false;

                while (true)
                {
                    ch = fgetc(f);

                    if (ch == EOF)
                        goto load_end;

                    if (quote != 0)
                    {
                        if (escaped)
                            escaped = false;
                        else if (ch == '\\')
                            escaped = true;
                        else if (ch == quote)
                            quote = 0;
                    }
                    else if (ch == '"' || ch == '\'')
                    {
                        quote = (char) ch;
                    }
                    else if (ch == '(')
                    {
                        ++paren_balance;
                    }
                    else if (ch == ')' && paren_balance > 0)
                    {
                        --paren_balance;
                    }
                    else if (paren_balance == 0 && (ch == ',' || ch == ')'))
                    {
                        break;
                    }

                    str += (char) ch;
                }

                args.push_back(trim(str));

                if (ch == ')')
                    break;
            }


            // perform loading...

            keyword.match({
                {MatchableKeyword::esc_MATCHABLE_FWD::grab(),
                    [&](){
                        if (args.size() != 1)
                        {
                            std::cout << "Error loading MATCHABLE_FWD(), expected 1 arg (got "
                                      << args.size() << ")" << std::endl;
                            ret = load__status::syntax_error::grab();
                            return;
                        }
                        grab(args[0]);
                    }},

                {MatchableKeyword::esc_MATCHABLE_SORTKEY::grab(),
                    [&](){
                        if (args.size() != 2)
                        {
                            std::cout << "Error loading MATCHABLE_SORTKEY(), expected 2 args (got "
                                      << args.size() << ")" << std::endl;
                            ret = load__status::syntax_error::grab();
                            return;
                        }
                        grab(args[0])->sortkey = args[1];
                    }},

                {MatchableKeyword::esc_MATCHABLE_ATTRIBUTE::grab(),
                    [&](){
                        auto const is_literal = [](std::string const & arg)
                            { return arg.size() >= 2 && arg.front() == '"' && arg.back() == '"'; };
                        if (args.size() != 2 || !is_literal(args[0]) || !is_literal(args[1]))
                        {
                            std::cout << "Error loading MATCHABLE_ATTRIBUTE(), expected 2 string literals"
                                      << std::endl;
                            ret = load__status::syntax_error::grab();
                            return;
                        }
                        attributes.emplace_back(
                            unescaped(args[0], 1, args[0].size() - 1),
                            unescaped(args[1], 1, args[1].size() - 1)
                        );
                    }},

                {MatchableKeyword::esc_MATCHABLE_NAMES_STRINGS::grab(),
                    [&](){
                        if (args.size() != 1)
                        {
                            std::cout << "Error loading MATCHABLE_NAMES_STRINGS(), expected 1 arg (got "
                                      << args.size() << ")" << std::endl;
                            ret = load__status::syntax_error::grab();
                            return;
                        }
                        grab(args[0])->names_are_strings = true;
                    }},

                {MatchableKeyword::esc_MATCHABLE::grab(),
                    [&](){
                        if (args.size() < 1)
                        {
                            std::cout << "Error loading MATCHABLE(), expected >= 1 arg (got "
                                      << args.size() << ")" << std::endl;
                            ret = load__status::syntax_error::grab();
                            return;
                        }
                        auto m = grab(args[0]);
                        for (int i = 1; i < (int) args.size(); ++i)
                            m->add_variant(args[i]);
                    }},

                {MatchableKeyword::esc_PROPERTYx1_MATCHABLE::grab(),
                    [&](){
                        if (args.size() < 3)
                        {
                            std::cout << "Error loading PROPERTYx1_MATCHABLE(), expected >= 3 args (got "
                                      << args.size() << ")" << std::endl;
                            ret = load__status::syntax_error::grab();
                            return;
                        }
                        auto m = grab(args[2]);
                        m->add_property(args[0], args[1]);
                        for (int i = 3; i < (int) args.size(); ++i)
                            m->add_variant(args[i]);
                    }},

                {MatchableKeyword::esc_PROPERTYx2_MATCHABLE::grab(),
                    [&](){
                        if (args.size() < 5)
                        {
                            std::cout << "Error loading PROPERTYx2_MATCHABLE(), expected >= 5 args (got "
                                      << args.size() << ")" << std::endl;
                            ret = load__status::syntax_error::grab();
                            return;
                        }
                        auto m = grab(args[4]);
                        m->add_property(args[0], args[1]);
                        m->add_property(args[2], args[3]);
                        for (int i = 5; i < (int) args.size(); ++i)
                            m->add_variant(args[i]);
                    }},

                {MatchableKeyword::esc_PROPERTYx3_MATCHABLE::grab(),
                    [&](){
                        if (args.size() < 7)
                        {
                            std::cout << "Error loading PROPERTYx3_MATCHABLE(), expected >= 7 args (got "
                                      << args.size() << ")" << std::endl;
                            ret = load__status::syntax_error::grab();
                            return;
                        }
                        auto m = grab(args[6]);
                        m->add_property(args[0], args[1]);
                        m->add_property(args[2], args[3]);
                        m->add_property(args[4], args[5]);
                        for (int i = 7; i < (int) args.size(); ++i)
                            m->add_variant(args[i]);
                    }},

                {MatchableKeyword::esc_PROPERTYx4_MATCHABLE::grab(),
                    [&](){
                        if (args.size() < 9)
                        {
                            std::cout << "Error loading PROPERTYx4_MATCHABLE(), expected >= 9 args (got "
                                      << args.size() << ")" << std::endl;
                            ret = load__status::syntax_error::grab();
                            return;
                        }
                        auto m = grab(args[8]);
                        m->add_property(args[0], args[1]);
                        m->add_property(args[2], args[3]);
                        m->add_property(args[4], args[5]);
                        m->add_property(args[6], args[7]);
                        for (int i = 9; i < (int) args.size(); ++i)
                            m->add_variant(args[i]);
                    }},

                {MatchableKeyword::esc_PROPERTYx5_MATCHABLE::grab(),
                    [&](){
                        if (args.size() < 11)
                        {
                            std::cout << "Error loading PROPERTYx5_MATCHABLE(), expected >= 11 args (got "
                                      << args.size() << ")" << std::endl;
                            ret = load__status::syntax_error::grab();
                            return;
                        }
                        auto m = grab(args[10]);
                        m->add_property(args[0], args[1]);
                        m->add_property(args[2], args[3]);
                        m->add_property(args[4], args[5]);
                        m->add_property(args[6], args[7]);
                        m->add_property(args[8], args[9]);
                        for (int i = 11; i < (int) args.size(); ++i)
                            m->add_variant(args[i]);
                    }},

                {MatchableKeyword::esc_PROPERTYx6_MATCHABLE::grab(),
                    [&](){
                        if (args.size() < 13)
                        {
                            std::cout << "Error loading PROPERTYx6_MATCHABLE(), expected >= 13 args (got "
                                      << args.size() << ")" << std::endl;
                            ret = load__status::syntax_error::grab();
                            return;
                        }
                        auto m = grab(args[12]);
                        m->add_property(args[0], args[1]);
                        m->add_property(args[2], args[3]);
                        m->add_property(args[4], args[5]);
                        m->add_property(args[6], args[7]);
                        m->add_property(args[8], args[9]);
                        m->add_property(args[10], args[11]);
                        for (int i = 13; i < (int) args.size(); ++i)
                            m->add_variant(args[i]);
                    }},

                {MatchableKeyword::esc_PROPERTYx7_MATCHABLE::grab(),
                    [&](){
                        if (args.size() < 15)
                        {
                            std::cout << "Error loading PROPERTYx7_MATCHABLE(), expected >= 15 args (got "
                                      << args.size() << ")" << std::endl;
                            ret = load__status::syntax_error::grab();
                            return;
                        }
                        auto m = grab(args[14]);
                        m->add_property(args[0], args[1]);
                        m->add_property(args[2], args[3]);
                        m->add_property(args[4], args[5]);
                        m->add_property(args[6], args[7]);
                        m->add_property(args[8], args[9]);
                        m->add_property(args[10], args[11]);
                        m->add_property(args[12], args[13]);
                        for (int i = 15; i < (int) args.size(); ++i)
                            m->add_variant(args[i]);
                    }},

                {MatchableKeyword::esc_PROPERTYx8_MATCHABLE::grab(),
                    [&](){
                        if (args.size() < 17)
                        {
                            std::cout << "Error loading PROPERTYx8_MATCHABLE(), expected >= 17 args (got "
                                      << args.size() << ")" << std::endl;
                            ret = load__status::syntax_error::grab();
                            return;
                        }
                        auto m = grab(args[16]);
                        m->add_property(args[0], args[1]);
                        m->add_property(args[2], args[3]);
                        m->add_property(args[4], args[5]);
                        m->add_property(args[6], args[7]);
                        m->add_property(args[8], args[9]);
                        m->add_property(args[10], args[11]);
                        m->add_property(args[12], args[13]);
                        m->add_property(args[14], args[15]);
                        for (int i = 17; i < (int) args.size(); ++i)
                            m->add_variant(args[i]);
                    }},

                {MatchableKeyword::esc_PROPERTYx9_MATCHABLE::grab(),
                    [&](){
                        if (args.size() < 19)
                        {
                            std::cout << "Error loading PROPERTYx9_MATCHABLE(), expected >= 19 args (got "
                                      << args.size() << ")" << std::endl;
                            ret = load__status::syntax_error::grab();
                            return;
                        }
                        auto m = grab(args[18]);
                        m->add_property(args[0], args[1]);
                        m->add_property(args[2], args[3]);
                        m->add_property(args[4], args[5]);
                        m->add_property(args[6], args[7]);
                        m->add_property(args[8], args[9]);
                        m->add_property(args[10], args[11]);
                        m->add_property(args[12], args[13]);
                        m->add_property(args[14], args[15]);
                        m->add_property(args[16], args[17]);
                        for (int i = 19; i < (int) args.size(); ++i)
                            m->add_variant(args[i]);
                    }},

                {MatchableKeyword::esc_PROPERTYx10_MATCHABLE::grab(),
                    [&](){
                        if (args.size() < 21)
                        {
                            std::cout << "Error loading PROPERTYx10_MATCHABLE(), expected >= 21 args (got "
                                      << args.size() << ")" << std::endl;
                            ret = load__status::syntax_error::grab();
                            return;
                        }
                        auto m = grab(args[20]);
                        m->add_property(args[0], args[1]);
                        m->add_property(args[2], args[3]);
                        m->add_property(args[4], args[5]);
                        m->add_property(args[6], args[7]);
                        m->add_property(args[8], args[9]);
                        m->add_property(args[10], args[11]);
                        m->add_property(args[12], args[13]);
                        m->add_property(args[14], args[15]);
                        m->add_property(args[16], args[17]);
                        m->add_property(args[18], args[19]);
                        for (int i = 21; i < (int) args.size(); ++i)
                            m->add_variant(args[i]);
                    }},

                {MatchableKeyword::esc_PROPERTYx10_MATCHABLE::grab(),
                    [&](){
                        if (args.size() < 21)
                        {
                            std::cout << "Error loading PROPERTYx10_MATCHABLE(), expected >= 21 args (got "
                                      << args.size() << ")" << std::endl;
                            ret = load__status::syntax_error::grab();
                            return;
                        }
                        auto m = grab(args[20]);
                        m->add_property(args[0], args[1]);
                        m->add_property(args[2], args[3]);
                        m->add_property(args[4], args[5]);
                        m->add_property(args[6], args[7]);
                        m->add_property(args[8], args[9]);
                        m->add_property(args[10], args[11]);
                        m->add_property(args[12], args[13]);
                        m->add_property(args[14], args[15]);
                        m->add_property(args[16], args[17]);
                        m->add_property(args[18], args[19]);
                        for (int i = 21; i < (int) args.size(); ++i)
                            m->add_variant(args[i]);
                    }},

                {MatchableKeyword::esc_PROPERTYx11_MATCHABLE::grab(),
                    [&](){
                        if (args.size() < 23)
                        {
                            std::cout << "Error loading PROPERTYx11_MATCHABLE(), expected >= 23 args (got "
                                      << args.size() << ")" << std::endl;
                            ret = load__status::syntax_error::grab();
                            return;
                        }
                        auto m = grab(args[22]);
                        m->add_property(args[0], args[1]);
                        m->add_property(args[2], args[3]);
                        m->add_property(args[4], args[5]);
                        m->add_property(args[6], args[7]);
                        m->add_property(args[8], args[9]);
                        m->add_property(args[10], args[11]);
                        m->add_property(args[12], args[13]);
                        m->add_property(args[14], args[15]);
                        m->add_property(args[16], args[17]);
                        m->add_property(args[18], args[19]);
                        m->add_property(args[20], args[21]);
                        for (int i = 23; i < (int) args.size(); ++i)
                            m->add_variant(args[i]);
                    }},

                {MatchableKeyword::esc_PROPERTYx12_MATCHABLE::grab(),
                    [&](){
                        if (args.size() < 25)
                        {
                            std::cout << "Error loading PROPERTYx12_MATCHABLE(), expected >= 25 args (got "
                                      << args.size() << ")" << std::endl;
                            ret = load__status::syntax_error::grab();
                            return;
                        }
                        auto m = grab(args[24]);
                        m->add_property(args[0], args[1]);
                        m->add_property(args[2], args[3]);
                        m->add_property(args[4], args[5]);
                        m->add_property(args[6], args[7]);
                        m->add_property(args[8], args[9]);
                        m->add_property(args[10], args[11]);
                        m->add_property(args[12], args[13]);
                        m->add_property(args[14], args[15]);
                        m->add_property(args[16], args[17]);
                        m->add_property(args[18], args[19]);
                        m->add_property(args[20], args[21]);
                        m->add_property(args[22], args[23]);
                        for (int i = 25; i < (int) args.size(); ++i)
                            m->add_variant(args[i]);
                    }},

                {MatchableKeyword::esc_PROPERTYx13_MATCHABLE::grab(),
                    [&](){
                        if (args.size() < 27)
                        {
                            std::cout << "Error loading PROPERTYx13_MATCHABLE(), expected >= 27 args (got "
                                      << args.size() << ")" << std::endl;
                            ret = load__status::syntax_error::grab();
                            return;
                        }
                        auto m = grab(args[26]);
                        m->add_property(args[0], args[1]);
                        m->add_property(args[2], args[3]);
                        m->add_property(args[4], args[5]);
                        m->add_property(args[6], args[7]);
                        m->add_property(args[8], args[9]);
                        m->add_property(args[10], args[11]);
                        m->add_property(args[12], args[13]);
                        m->add_property(args[14], args[15]);
                        m->add_property(args[16], args[17]);
                        m->add_property(args[18], args[19]);
                        m->add_property(args[20], args[21]);
                        m->add_property(args[22], args[23]);
                        m->add_property(args[24], args[25]);
                        for (int i = 27; i < (int) args.size(); ++i)
                            m->add_variant(args[i]);
                    }},

                {MatchableKeyword::esc_PROPERTYx14_MATCHABLE::grab(),
                    [&](){
                        if (args.size() < 29)
                        {
                            std::cout << "Error loading PROPERTYx14_MATCHABLE(), expected >= 29 args (got "
                                      << args.size() << ")" << std::endl;
                            ret = load__status::syntax_error::grab();
                            return;
                        }
                        auto m = grab(args[28]);
                        m->add_property(args[0], args[1]);
                        m->add_property(args[2], args[3]);
                        m->add_property(args[4], args[5]);
                        m->add_property(args[6], args[7]);
                        m->add_property(args[8], args[9]);
                        m->add_property(args[10], args[11]);
                        m->add_property(args[12], args[13]);
                        m->add_property(args[14], args[15]);
                        m->add_property(args[16], args[17]);
                        m->add_property(args[18], args[19]);
                        m->add_property(args[20], args[21]);
                        m->add_property(args[22], args[23]);
                        m->add_property(args[24], args[25]);
                        m->add_property(args[26], args[27]);
                        for (int i = 29; i < (int) args.size(); ++i)
                            m->add_variant(args[i]);
                    }},

                {MatchableKeyword::esc_PROPERTYx15_MATCHABLE::grab(),
                    [&](){
                        if (args.size() < 31)
                        {
                            std::cout << "Error loading PROPERTYx15_MATCHABLE(), expected >= 31 args (got "
                                      << args.size() << ")" << std::endl;
                            ret = load__status::syntax_error::grab();
                            return;
                        }
                        auto m = grab(args[30]);
                        m->add_property(args[0], args[1]);
                        m->add_property(args[2], args[3]);
                        m->add_property(args[4], args[5]);
                        m->add_property(args[6], args[7]);
                        m->add_property(args[8], args[9]);
                        m->add_property(args[10], args[11]);
                        m->add_property(args[12], args[13]);
                        m->add_property(args[14], args[15]);
                        m->add_property(args[16], args[17]);
                        m->add_property(args[18], args[19]);
                        m->add_property(args[20], args[21]);
                        m->add_property(args[22], args[23]);
                        m->add_property(args[24], args[25]);
                        m->add_property(args[26], args[27]);
                        m->add_property(args[28], args[29]);
                        for (int i = 31; i < (int) args.size(); ++i)
                            m->add_variant(args[i]);
                    }},

                {MatchableKeyword::esc_PROPERTYx16_MATCHABLE::grab(),
                    [&](){
                        if (args.size() < 33)
                        {
                            std::cout << "Error loading PROPERTYx16_MATCHABLE(), expected >= 33 args (got "
                                      << args.size() << ")" << std::endl;
                            ret = load__status::syntax_error::grab();
                            return;
                        }
                        auto m = grab(args[32]);
                        m->add_property(args[0], args[1]);
                        m->add_property(args[2], args[3]);
                        m->add_property(args[4], args[5]);
                        m->add_property(args[6], args[7]);
                        m->add_property(args[8], args[9]);
                        m->add_property(args[10], args[11]);
                        m->add_property(args[12], args[13]);
                        m->add_property(args[14], args[15]);
                        m->add_property(args[16], args[17]);
                        m->add_property(args[18], args[19]);
                        m->add_property(args[20], args[21]);
                        m->add_property(args[22], args[23]);
                        m->add_property(args[24], args[25]);
                        m->add_property(args[26], args[27]);
                        m->add_property(args[28], args[29]);
                        m->add_property(args[30], args[31]);
                        for (int i = 33; i < (int) args.size(); ++i)
                            m->add_variant(args[i]);
                    }},

                {MatchableKeyword::esc_PROPERTYx17_MATCHABLE::grab(),
                    [&](){
                        if (args.size() < 35)
                        {
                            std::cout << "Error loading PROPERTYx17_MATCHABLE(), expected >= 35 args (got "
                                      << args.size() << ")" << std::endl;
                            ret = load__status::syntax_error::grab();
                            return;
                        }
                        auto m = grab(args[34]);
                        m->add_property(args[0], args[1]);
                        m->add_property(args[2], args[3]);
                        m->add_property(args[4], args[5]);
                        m->add_property(args[6], args[7]);
                        m->add_property(args[8], args[9]);
                        m->add_property(args[10], args[11]);
                        m->add_property(args[12], args[13]);
                        m->add_property(args[14], args[15]);
                        m->add_property(args[16], args[17]);
                        m->add_property(args[18], args[19]);
                        m->add_property(args[20], args[21]);
                        m->add_property(args[22], args[23]);
                        m->add_property(args[24], args[25]);
                        m->add_property(args[26], args[27]);
                        m->add_property(args[28], args[29]);
                        m->add_property(args[30], args[31]);
                        m->add_property(args[32], args[33]);
                        for (int i = 35; i < (int) args.size(); ++i)
                            m->add_variant(args[i]);
                    }},

                {MatchableKeyword::esc_PROPERTYx18_MATCHABLE::grab(),
                    [&](){
                        if (args.size() < 37)
                        {
                            std::cout << "Error loading PROPERTYx18_MATCHABLE(), expected >= 37 args (got "
                                      << args.size() << ")" << std::endl;
                            ret = load__status::syntax_error::grab();
                            return;
                        }
                        auto m = grab(args[36]);
                        m->add_property(args[0], args[1]);
                        m->add_property(args[2], args[3]);
                        m->add_property(args[4], args[5]);
                        m->add_property(args[6], args[7]);
                        m->add_property(args[8], args[9]);
                        m->add_property(args[10], args[11]);
                        m->add_property(args[12], args[13]);
                        m->add_property(args[14], args[15]);
                        m->add_property(args[16], args[17]);
                        m->add_property(args[18], args[19]);
                        m->add_property(args[20], args[21]);
                        m->add_property(args[22], args[23]);
                        m->add_property(args[24], args[25]);
                        m->add_property(args[26], args[27]);
                        m->add_property(args[28], args[29]);
                        m->add_property(args[30], args[31]);
                        m->add_property(args[32], args[33]);
                        m->add_property(args[34], args[35]);
                        for (int i = 37; i < (int) args.size(); ++i)
                            m->add_variant(args[i]);
                    }},

                {MatchableKeyword::esc_PROPERTYx19_MATCHABLE::grab(),
                    [&](){
                        if (args.size() < 39)
                        {
                            std::cout << "Error loading PROPERTYx19_MATCHABLE(), expected >= 39 args (got "
                                      << args.size() << ")" << std::endl;
                            ret = load__status::syntax_error::grab();
                            return;
                        }
                        auto m = grab(args[38]);
                        m->add_property(args[0], args[1]);
                        m->add_property(args[2], args[3]);
                        m->add_property(args[4], args[5]);
                        m->add_property(args[6], args[7]);
                        m->add_property(args[8], args[9]);
                        m->add_property(args[10], args[11]);
                        m->add_property(args[12], args[13]);
                        m->add_property(args[14], args[15]);
                        m->add_property(args[16], args[17]);
                        m->add_property(args[18], args[19]);
                        m->add_property(args[20], args[21]);
                        m->add_property(args[22], args[23]);
                        m->add_property(args[24], args[25]);
                        m->add_property(args[26], args[27]);
                        m->add_property(args[28], args[29]);
                        m->add_property(args[30], args[31]);
                        m->add_property(args[32], args[33]);
                        m->add_property(args[34], args[35]);
                        m->add_property(args[36], args[37]);
                        for (int i = 39; i < (int) args.size(); ++i)
                            m->add_variant(args[i]);
                    }},

                {MatchableKeyword::esc_PROPERTYx20_MATCHABLE::grab(),
                    [&](){
                        if (args.size() < 41)
                        {
                            std::cout << "Error loading PROPERTYx20_MATCHABLE(), expected >= 41 args (got "
                                      << args.size() << ")" << std::endl;
                            ret = load__status::syntax_error::grab();
                            return;
                        }
                        auto m = grab(args[40]);
                        m->add_property(args[0], args[1]);
                        m->add_property(args[2], args[3]);
                        m->add_property(args[4], args[5]);
                        m->add_property(args[6], args[7]);
                        m->add_property(args[8], args[9]);
                        m->add_property(args[10], args[11]);
                        m->add_property(args[12], args[13]);
                        m->add_property(args[14], args[15]);
                        m->add_property(args[16], args[17]);
                        m->add_property(args[18], args[19]);
                        m->add_property(args[20], args[21]);
                        m->add_property(args[22], args[23]);
                        m->add_property(args[24], args[25]);
                        m->add_property(args[26], args[27]);
                        m->add_property(args[28], args[29]);
                        m->add_property(args[30], args[31]);
                        m->add_property(args[32], args[33]);
                        m->add_property(args[34], args[35]);
                        m->add_property(args[36], args[37]);
                        m->add_property(args[38], args[39]);
                        for (int i = 41; i < (int) args.size(); ++i)
                            m->add_variant(args[i]);
                    }},

                {MatchableKeyword::esc_PROPERTYx21_MATCHABLE::grab(),
                    [&](){
                        if (args.size() < 43)
                        {
                            std::cout << "Error loading PROPERTYx21_MATCHABLE(), expected >= 21 args (got "
                                      << args.size() << ")" << std::endl;
                            ret = load__status::syntax_error::grab();
                            return;
                        }
                        auto m = grab(args[42]);
                        m->add_property(args[0], args[1]);
                        m->add_property(args[2], args[3]);
                        m->add_property(args[4], args[5]);
                        m->add_property(args[6], args[7]);
                        m->add_property(args[8], args[9]);
                        m->add_property(args[10], args[11]);
                        m->add_property(args[12], args[13]);
                        m->add_property(args[14], args[15]);
                        m->add_property(args[16], args[17]);
                        m->add_property(args[18], args[19]);
                        m->add_property(args[20], args[21]);
                        m->add_property(args[22], args[23]);
                        m->add_property(args[24], args[25]);
                        m->add_property(args[26], args[27]);
                        m->add_property(args[28], args[29]);
                        m->add_property(args[30], args[31]);
                        m->add_property(args[32], args[33]);
                        m->add_property(args[34], args[35]);
                        m->add_property(args[36], args[37]);
                        m->add_property(args[38], args[39]);
                        m->add_property(args[40], args[41]);
                        for (int i = 43; i < (int) args.size(); ++i)
                            m->add_variant(args[i]);
                    }},

                {MatchableKeyword::esc_GROW_MATCHABLE::grab(),
                    [&](){
                        if (args.size() < 1)
                        {
                            std::cout << "Error loading GROW_MATCHABLE(), expected >= 1 arg (got "
                                      << args.size() << ")" << std::endl;
                            ret = load__status::syntax_error::grab();
                            return;
                        }
                        auto m = grab(args[0]);
                        for (int i = 1; i < (int) args.size(); ++i)
                            m->add_variant(args[i]);
                    }},

                {MatchableKeyword::esc_MATCHABLE_VARIANT_PROPERTY_VALUE::grab(),
                    [&](){
                        if (args.size() != 4)
                        {
                            std::cout << "Error loading SET_PROPERTY(), expected 4 args (got "
                                      << args.size() << ")" << std::endl;
                            ret = load__status::syntax_error::grab();
                            return;
                        }
                        auto m = grab(args[0]);
                        Matchable const * const named = named_by(*m, args[2], matchables);
                        m->set_property(args[1], args[2], value_read(named, args[3]));
                    }},

                {MatchableKeyword::esc_MATCHABLE_VARIANT_PROPERTY_VALUES::grab(),
                    [&](){
                        if (args.size() < 3)
                        {
                            std::cout << "Error loading SET_PROPERTY_VECT(), expected >= 3 args (got "
                                      << args.size() << ")" << std::endl;
                            ret = load__status::syntax_error::grab();
                            return;
                        }
                        auto m = grab(args[0]);
                        Matchable const * const named = named_by(*m, args[2], matchables);
                        std::vector<std::string> property_values;
                        for (int i = 3; i < (int) args.size(); ++i)
                            property_values.push_back(value_read(named, args[i]));
                        m->set_propertyvect(args[1], args[2], property_values);
                    }},
            });
        }

load_end:
        fclose(f);
        if (has_empty_name(attributes, matchables))
        {
            std::cout << "Error loading: an attribute's key or a property's type or name is empty"
                      << std::endl;
            ret = load__status::syntax_error::grab();
        }
        return ret;
    }


    load__status::Type MatchableMaker::load_text(std::string const & text)
    {
        Matchable * m{nullptr};
        bool variants_started{false};
        std::string error;

        // the line being read runs from begin to end, without the spaces it ends with, its first word to
        // the first space, and its value from after the spaces that follow the word
        size_t begin{0};
        size_t end{0};
        size_t value{0};

        auto const read_variant = [&]()
        {
            if (nullptr == m)
            {
                error = "a variant before any matchable";
                return;
            }
            variants_started = true;

            size_t field_end = find_gap(text, begin, end);
            std::string name = unescaped(text, begin, field_end);
            if (m->names_are_strings && !name_of_string(name))
            {
                error = "a string that no variant name gives back";
                return;
            }
            if (m->has_variant(name))
            {
                error = "the variant " + text.substr(begin, field_end - begin) +
                        ", which the matchable already has";
                return;
            }
            m->add_variant(name);

            while (field_end < end)
            {
                size_t const field_begin = text.find_first_not_of(' ', field_end);
                field_end = find_gap(text, field_begin, end);
                size_t const key_end = find_unescaped(text, field_begin, field_end, "=[");
                bool const is_vector = starts_with(text, key_end, field_end, "[]=");
                if (!is_vector && !starts_with(text, key_end, field_end, "="))
                {
                    error = "a field without = or []=";
                    return;
                }

                std::string const property = unescaped(text, field_begin, key_end);
                size_t const start = key_end + (is_vector ? 3 : 1);
                if (has_edge_space(text, start, field_end, is_vector))
                {
                    error = "a space at the edge of a value, which the text form writes as \\s";
                    return;
                }
                Matchable const * const named = named_by(*m, property, matchables);
                bool const spelled = nullptr != named && named->names_are_strings;
                std::vector<std::string> values = is_vector ?
                        unescaped_values(text, start, field_end) :
                        std::vector<std::string>{unescaped(text, start, field_end)};
                for (auto & element : values)
                {
                    if (spelled && !name_of_string(element))
                    {
                        error = "a string that no variant name gives back";
                        return;
                    }
                }
                auto const status = is_vector ?
                        m->set_propertyvect(name, property, values) :
                        m->set_property(name, property, values[0]);
                if (status != set_property_status::success::grab())
                {
                    error = "a value of a property the matchable doesn't declare";
                    return;
                }
            }
        };

        TextLine::Type::MatchParam const read_line{
            {TextLine::attribute::grab(),
                [&]()
                {
                    size_t const key_end = find_unescaped(text, value, end, " ");
                    size_t const gap_end = find_non_space(text, key_end, end);
                    std::string const key = unescaped(text, value, key_end);
                    if (key.empty())
                        error = "an attribute without a key";
                    else
                        attributes.emplace_back(key, unescaped(text, gap_end, end));
                }},
            {TextLine::include::grab(),
                [&]()
                {
                    std::string const header = unescaped(text, value, end);
                    if (std::find(includes.begin(), includes.end(), header) == includes.end())
                        includes.push_back(header);
                }},
            {TextLine::esc_matchable::grab(),
                [&]()
                {
                    m = grab(unescaped(text, value, end));
                    variants_started = false;
                }},
            {TextLine::nil, read_variant},
        };

        TextDeclaration::Type::MatchParam const read_declaration{
            {TextDeclaration::names::grab(),
                [&]()
                {
                    if (text.compare(value, end - value, "strings") == 0)
                        m->names_are_strings = true;
                    else
                        error = "names other than strings";
                }},
            {TextDeclaration::property::grab(),
                [&]()
                {
                    auto const [type_end, name_begin] = last_spaces(text, value, end);
                    std::string const name = unescaped(text, name_begin, end);
                    if (name.empty())
                        error = "a property without both a type and a name";
                    else
                        m->add_property(unescaped(text, value, type_end), name);
                }},
            {TextDeclaration::sortkey::grab(), [&]() { m->sortkey = unescaped(text, value, end); }},
            {TextDeclaration::nil,
                [&]() { error = "a declaration other than names, property or sortkey"; }},
        };

        // the matchables and their declarations are read first, and then every line: a value is read by
        // the declaration of its property's matchable, which may stand further down
        int line_number{0};
        for (bool const declaring : {true, false})
        {
            if (!error.empty())
                break;
            m = nullptr;
            variants_started = false;
            line_number = 0;
            for (size_t next = 0; next < text.size() && error.empty();)
            {
                begin = next;
                end = std::min(text.find('\n', begin), text.size());
                next = end + 1;
                if (end > begin && text[end - 1] == '\r')
                    --end;
                while (end > begin && text[end - 1] == ' ')
                    --end;
                ++line_number;

                if (find_in(text, begin, end, "\t") != end)
                {
                    error = "a tab, which the text form writes as \\t";
                    continue;
                }
                if (line_number == 1)
                {
                    if (text.compare(begin, end - begin, text_form_line) != 0)
                    {
                        std::cout << "Error loading the text form: '" << text.substr(begin, end - begin)
                                  << "' is not '" << text_form_line << "'" << std::endl;
                        return load__status::unsupported_version::grab();
                    }
                    continue;
                }

                size_t const at = find_non_space(text, begin, end);
                if (at == end || text[begin] == '#')
                    continue;

                size_t const word_end = find_in(text, at, end, " ");
                value = find_non_space(text, word_end, end);
                std::string const word = text.substr(at, word_end - at);
                TextLine::Type const kind = TextLine::from_string(word);
                if (at == begin && declaring && kind != TextLine::esc_matchable::grab())
                    continue;
                if (at == begin)
                    kind.match(read_line);
                else if (nullptr == m)
                    error = "a declaration before any matchable";
                else if (variants_started)
                    error = "a declaration after the matchable's variants";
                else
                    TextDeclaration::from_string(word).match(read_declaration);
            }
        }

        if (!error.empty())
        {
            std::cout << "Error loading the text form, line " << line_number << ": " << error << std::endl;
            return load__status::syntax_error::grab();
        }
        return load__status::success::grab();
    }


    std::string MatchableMaker::print_matchable_fwd(Matchable const & m)
    {
        std::string ret{"MATCHABLE_FWD("};
        ret += m.name;
        ret += ")\n";
        return ret;
    }


    std::string MatchableMaker::print_matchable(
        matchable::Matchable const & m,
        save__grow_mode::Type mode
    )
    {
        std::string ret;
        bool handled{false};

        mode.match_strict({
            {save__grow_mode::wrap::grab(),
                [&](){
                    handled = true;
                    if (!m.sortkey.empty())
                        ret += "MATCHABLE_SORTKEY(" + m.name + ", " + m.sortkey + ")\n";
                    if (m.names_are_strings)
                        ret += "MATCHABLE_NAMES_STRINGS(" + m.name + ")\n";
                    if (m.property_types_and_names.size() > 0)
                    {
                        ret += "PROPERTYx";
                        ret += std::to_string(m.property_types_and_names.size());
                        ret += "_";
                    }
                    ret += "MATCHABLE(";
                    for (auto const & [t, n] : m.property_types_and_names)
                    {
                        ret += t;
                        ret += ", ";
                        ret += n;
                        ret += ", ";
                    }
                }},
            {save__grow_mode::always::grab(),
                [&](){
                    handled = true;
                    ret += "GROW_MATCHABLE(";
                }},
        });

        if (!handled)
            return ret;

        ret += m.name;
        int variant_count{0};
        for (auto const & v : m.variant_list)
        {
            ++variant_count;
            if (variant_count % 17 == 0)
            {
                ret += ")\nGROW_MATCHABLE(";
                ret += m.name;
            }

            ret += ", ";
            ret += v.variant_name;
        }
        ret += ")\n";

        return ret;
    }


    std::string MatchableMaker::print_set_property(Matchable const & m)
    {
        std::string ret;
        for (auto const & variant : m.variant_list)
        {
            for (auto const & [s_name, s_value, s_values] : variant.properties)
            {
                Matchable const * const named = named_by(m, s_name, matchables);
                if (s_value.size() > 0)
                {
                    ret += "MATCHABLE_VARIANT_PROPERTY_VALUE(";
                    ret += m.name;
                    ret += ", ";
                    ret += variant.variant_name;
                    ret += ", ";
                    ret += s_name;
                    ret += ", ";
                    add_value(ret, named, s_value);
                    ret += ")\n";
                }
                if (s_values.size() > 0)
                {
                    ret += "MATCHABLE_VARIANT_PROPERTY_VALUES(";
                    ret += m.name;
                    ret += ", ";
                    ret += variant.variant_name;
                    ret += ", ";
                    ret += s_name;
                    int element_count{0};
                    for (auto const & v : s_values)
                    {
                        ++element_count;
                        if (element_count % 17 == 0)
                            ret += ",\n                  ";
                        else
                            ret += ", ";
                        add_value(ret, named, v);
                    }
                    ret += ")\n";
                }
            }
        }

        return ret;
    }
}
