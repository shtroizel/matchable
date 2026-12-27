# Changelog

All notable changes to matchable are listed here. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and versions follow
[Semantic Versioning](https://semver.org/spec/v2.0.0.html). For a macro library, a removed or renamed
name, a changed signature or a new overload that stops a function being passed by name is a major change.
Each release is tagged vX.Y.Z.

## [Unreleased]

## [16.0.0] - 2026-12-26

### Added
- matchable::Variant, a base of every type's variants with as_string(), as_by_string_index() and
  as_index()
- Escape codes `_x80_` through `_xff_` for bytes 128 to 255, so a variant name can hold any UTF-8 text,
  for example `caf_xc3__xa9_` for "café"
- MATCHABLE_SORTKEY(type, key), written before a type is declared, orders its variants by key(name) and
  then by name. Lookups and lt_by_string() follow that order
- VariantNames::lower_bound_by(less), which searches a type's names where they are with the caller's
  comparison, so a caller that knows the type's order looks a string up without building a key
- MatchableMaker: Matchable::sortkey names a key function, and save_as() in wrap mode writes
  MATCHABLE_SORTKEY once before the line that declares the type (always mode declares nothing).
  MatchableMaker::includes lists headers a saved file includes after the standard two, such as one
  declaring the key function. load() reads both back
- MatchableMaker: Matchable::add_variant(MatchableVariant) adds a variant with its values, unless one of
  that name is there already
- MatchableMaker: a text form, one variant per line with its values, each after two spaces. \s stands for
  a space at an edge or after another space, so the text holds no tab and no line ends in a space, and
  load() stops at a tab on any line and at a plain space at the edge of a value, which only an edit by
  hand leaves there, and at a line that names a variant the matchable already has. The lines above the
  variants hold one space between their parts, and more spaces there read as that one.
  save_as_text() writes it, and load() reads either form. MatchableMaker::attributes holds keys and
  values for the whole file, and Matchable::names_are_strings writes each variant name as the string it
  escapes, "gaff sail" for esc_gaff_spc_sail. Either form saved in the other and back comes back byte
  for byte. New statuses: save__status::name_not_a_string, save__status::empty_name (an attribute's key
  or a property's type or name is empty, in either form) and load__status::unsupported_version
- MATCHABLE_ATTRIBUTE(key, value) and MATCHABLE_NAMES_STRINGS(type), which declare nothing: save_as()
  writes them for MatchableMaker::attributes and Matchable::names_are_strings, and load() reads them back
- MatchableMaker: load(filename, error) gives the reason a file doesn't load, with its line in the text
  form and its macro in a header, and an empty reason for a file that loads. With the second overload,
  passing &MatchableMaker::load by name takes a cast that picks one
- MATCHABLE_DESTROY_STATICS: code compiled with it destroys the storage its matchables keep (variants,
  names, property values, observers, nil values and the escapable tables) with its other static objects,
  when it is unloaded or the program exits, so code that is loaded and unloaded again and again gives back
  what it allocated. It is for code whose matchables no other code shares, and the build stops if
  MATCHABLE_UNLOADABLE is defined too. Without it the storage is never destroyed, as before

### Changed
- grab() and copying or assigning a Type allocate nothing. Each variant has one instance, a static that
  grab() holds, and a Type points to it, where grab() and each copy made a new one through
  std::shared_ptr. A Type is one pointer, and a moved-from Type is nil as before. The constructor that
  took a std::shared_ptr takes that pointer, `explicit MatchableType(T *)`. A Type's destructor is
  trivial now, so a compiler reports a Type that is copied and never used, a loop variable among them
  (-Wunused-but-set-variable with GCC, -Wunused-variable with Clang), where it said nothing before. A
  build with -Werror stops at such a line
- MatchableMaker: load() takes a header that declares a variant its matchable already has as a syntax
  error, whether the first one came from the same line, another line, another file read into the same
  maker or add_variant(), where it read the two as one variant with nothing said. add_variant() still
  passes over a name that is there
- MatchableMaker: load() answers with its status alone, and load(filename, error) gives the reason, where
  load() printed each error to standard output. A header's count errors name the macro as the header
  spells it, MATCHABLE_VARIANT_PROPERTY_VALUE() where the print said SET_PROPERTY(), and
  PROPERTYx21_MATCHABLE() expects 43 arguments, where the print said 21
- MatchableMaker: the values of a property of type X::Type, X a matchable of the same maker, are names of
  X's variants, `red` where a caller gave the expression `Color::red::grab()`. save_as() writes the grab()
  call and load() reads it back as the name; the text form holds the name, or the string it escapes where
  X's names are strings. Both saves return the new save__status::value_not_a_variant for a value that
  names no variant of X, so a link in a saved header always names a declared variant
- MatchableMaker: save_as() returns save__status::empty_name for a property with an empty type or name,
  where it wrote a header that doesn't compile, and load() takes a header that spells one as a syntax
  error
- MatchableMaker: each Matchable keeps an index of its variant names, so add_variant(), has_variant() and
  every property set and get find a name in constant time instead of searching every variant, and a
  load of n variants takes linear time instead of quadratic. Matchable::variants is read-only now:
  variants() returns it, and add_variant() and del_variant() change it
- By-string order (variants_by_string(), as_by_string_index(), lt_by_string() and, with
  MATCHABLE_OMIT_BY_INDEX, variants() and operator<) compares names as unsigned bytes, std::string's
  order, instead of putting symbols and digits before letters and comparing char values. It is now the
  same on every platform; before, names with bytes above 127 sorted differently where char is unsigned.
  Without MATCHABLE_OMIT_BY_INDEX, variants() and operator< keep declaration order
- Variant destructors are trivial and protected instead of virtual, and variant classes are final
- escapable::unescape_all() goes over the string once to find the codes it holds and replaces only those,
  where it searched the string for each of the 160 codes. Its results are the same. Each variant calls
  it for its first as_string(), and MatchableMaker for each name it reads as a string

### Removed
- matchable::str_lt_str(). Compare names with std::string's operator< instead

### Fixed
- A property of type bool and a MatchBox<M, bool> compile. A MatchBox kept its values in a std::vector<T>,
  and a std::vector<bool> has no bool to refer to, so a MatchBox of bool now keeps each in a byte of its own
- The tests build with libc++. Each test had the build folder on its include path, where the test program
  `version` is linked, and libc++'s headers include `<version>`
- The test destroy_statics counts its unit's allocations when the unit has a C++ library of its own
  linked in, as a build with a static libc++ gives it. The program exports its symbols, so the unit
  calls the operator new the program counts with
- The test matchable_maker_scale passes on a slow or busy machine and in an unoptimized build. Its limit
  was a number of seconds. It now times one pass over its names first, each put into a hash table and
  found again, and gives its run 1,000 such passes, so the limit follows the machine and the build

## [15.1.0] - 2026-11-20

### Added
- MATCHABLE_UNLOADABLE: code compiled with it unregisters the variants its GROW_MATCHABLE lines added when
  it is unloaded (dlclose, or removal from a JIT), so a program can load, unload and swap code that grows
  its types. Without it, GROW_MATCHABLE works as before
- unregister_variants() on each type, which removes variants by as_index() in one pass

### Changed
- Registering a name that is already registered is refused, so lookups keep finding the first
- Once variants are removed, from_index() finds the rest by binary search, since as_index() values are
  not reused
- Registry tables, property storage, observers, nil values and the escapable tables are never destroyed.
  Rebuild everything compiled against an earlier version

### Fixed
- Storage that loaded code built first is no longer destroyed when that code is unloaded, so the program
  no longer reads freed memory afterward

## [15.0.0] - 2026-11-18

### Removed
- UNMATCHABLE, NAMESPACEx1_UNMATCHABLE through NAMESPACEx5_UNMATCHABLE and matchable::Unmatchable. Filter
  at the point of use instead, for example with MATCHABLE_INSTANCE_IN
- The separate per-variant slot: as_index() is now the one registration number, and MatchBox storage is
  keyed by it

### Added
- MATCHABLE_VERSION_MAJOR, MATCHABLE_VERSION_MINOR and MATCHABLE_VERSION_PATCH in matchable.h, usable in
  `#if` and `static_assert`
- match_strict(): when any non-nil variant lacks a handler, every call acts as nil (the nil handler if
  there is one, otherwise nothing). Both match() overloads have a match_strict() counterpart
- `-s` (`--sanitize`) in build_and_install.py, which sets the new SANITIZE CMake option for
  AddressSanitizer and UndefinedBehaviorSanitizer on GCC and Clang

### Changed
- as_index() exists in MATCHABLE_OMIT_BY_INDEX builds too
- from_string(), from_string_as_ref() and variants_by_string_index_of() gain `char const *` overloads, so
  they can no longer be passed by name. Wrap them in a lambda
- Flags equality compares the nil flag. Two Flags that differ only in nil now compare unequal
- currently_set() on Flags and MatchBox<M, T> includes nil, last, when nil is set. Its as_index() is -1
- A MatchBox built with a fill value starts nil at that value too, not at T{}
- During a notify, an observer added mid-notify waits for the next notify, a removed one no longer runs,
  and a replaced one runs its current function

### Fixed
- Registration is correct when a type is grown from several translation units: variants no longer go
  missing or share an index depending on link order
- An observer that removes itself or another observer during a notify no longer reads freed memory
- A nil-checked scalar property getter no longer returns a reference to a temporary under GCC 4.8
- Property reads and by-string lookups no longer allocate
- Startup with many variants per type no longer renumbers every variant through a virtual call
- MatchableMaker::save_as: dependency ordering looks up the dependency's matchable, not the property name;
  generated_matchable grows itself past 16 entries; a write error closes the file; flush errors at close
  are reported
- MatchableMaker::load splits arguments the way the preprocessor does, keeping spaces inside values and
  commas inside strings
- test_ok.h includes `<string>`, so the tests build with MSVC
- build_and_install.py builds on Windows with CMake's default generator
