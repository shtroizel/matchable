#pragma once

#include <cstddef>
#include <map>
#include <string>
#include <tuple>
#include <vector>
#include <matchable/matchable.h>



namespace matchable
{
    MATCHABLE(
        save__status,
        success,
        no_content,
        no_grow_mode,
        io_error,
        cyclic_dependencies,
        name_not_a_string,
        empty_name,
        value_not_a_variant
    );
    MATCHABLE(save__content, generated_matchable, matchables);
    MATCHABLE(save__grow_mode, wrap, always);
    MATCHABLE(load__status, success, io_error, syntax_error, unsupported_version);
    MATCHABLE(set_property_status, success, variant_lookup_failed, property_lookup_failed);
    namespace set_propertyvect_status = set_property_status;

    struct MatchableVariant
    {
        std::string variant_name;
        //                     property name, property value, property vector value
        std::vector<std::tuple<std::string, std::string, std::vector<std::string>>> properties;
        bool operator==(std::string const & other) const { return variant_name == other; }
    };

    class Matchable
    {
        friend class MatchableMaker;
    public:
        void add_variant(std::string const & variant_name);
        // adds the variant with its values, unless a variant of that name is there already
        void add_variant(MatchableVariant const & variant);
        void del_variant(std::string const & variant_name);
        std::vector<MatchableVariant> const & variants() const;
        void variants_starting_with(std::string const & prefix, std::vector<std::string> & result);
        bool has_variant(std::string const & variant_name);
        // a property of type X::Type, X a matchable of the same maker, takes names of X's variants as its
        // values: a header gets X::name::grab() for each, and the text form the name, or the string it
        // escapes where X's names are strings. The values of any other property are C++ expressions
        bool add_property(std::string const & property_type, std::string const & property_name);
        set_property_status::Type set_property(
            std::string const & variant,
            std::string const & property_name,
            std::string const & property_value
        );
        set_propertyvect_status::Type set_propertyvect(
            std::string const & variant,
            std::string const & property_name,
            std::vector<std::string> const & property_values
        );
        void get_property(
            std::string const & variant_name,
            std::string const & property_name,
            std::string & property_value
        );
        void get_propertyvect(
            std::string const & variant_name,
            std::string const & property_name,
            std::vector<std::string> & property_values
        );
        std::string name;
        std::vector<std::pair<std::string, std::string>> property_types_and_names;
        // the key function MATCHABLE_SORTKEY names when this is saved, or empty for plain byte order
        std::string sortkey;
        // the text form writes each variant name as the string it escapes, "gaff sail" for
        // esc_gaff_spc_sail, and reads each string back as that name; a header keeps the mark as
        // MATCHABLE_NAMES_STRINGS
        bool names_are_strings{false};
    private:
        set_property_status::Type verify_property_and_variant(
            std::string const & property,
            std::string const & variant,
            size_t & position
        ) const;
        size_t position_of(std::string const & variant_name) const;
        void index_last_variant();
        void place(size_t position);
        void reindex();
        std::vector<MatchableVariant> variant_list;
        // each variant's position in variant_list plus one, at the slot its name hashes to; 0 is free
        std::vector<size_t> slots;
    };

    class MatchableMaker
    {
    public:
        MatchableMaker();
        ~MatchableMaker();
        Matchable * grab(std::string const & m);
        // wrap: declares each matchable, growing it past the first 16 variants; always: only grows
        // matchables declared elsewhere, so it writes no MATCHABLE_FWD or MATCHABLE_SORTKEY
        save__status::Type save_as(
            std::string const & filename,
            save__content::Flags const & content,
            save__grow_mode::Type mode
        );
        // one variant per line with its values, after the file's includes and attributes; load() reads
        // either form
        save__status::Type save_as_text(std::string const & filename);
        load__status::Type load(std::string const & filename);
        // also gives the reason a file doesn't load, naming the line in the text form, and an empty reason
        // for a file that loads
        load__status::Type load(std::string const & filename, std::string & error);
        std::map<std::string, Matchable *> matchables;
        // headers a saved file includes after matchable.h and matchable_fwd.h, such as one declaring a
        // sort key function
        std::vector<std::string> includes;
        // keys and values for the whole file, such as a dataset's name; a header keeps them as
        // MATCHABLE_ATTRIBUTE lines
        std::vector<std::pair<std::string, std::string>> attributes;
    private:
        load__status::Type load_text(std::string const & text, std::string & error);
        std::string print_matchable_fwd(Matchable const & m);
        std::string print_matchable(Matchable const & m, save__grow_mode::Type mode);
        std::string print_set_property(Matchable const & m);
    };
}
