#pragma once
#include "cli.hpp"

#include <array>
#include <charconv>
#include <cstddef>
#include <cstdlib>
#include <expected>
#include <format>
#include <meta>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

namespace sol {
template <class T> std::expected<T, std::string> parse(std::span<const std::string_view> args);

namespace impl {
using std::meta::info;
constexpr auto ctx = std::meta::access_context::unchecked();

// ------------------------------------------------------------------ annotations
// The type of an annotation is const-qualified; extract<> wants the exact unqualified type.
template <class A> consteval std::optional<A> annotation(info r) {
    for (info a : annotations_of(r))
        if (remove_const(type_of(a)) == ^^A) return extract<A>(a);
    return std::nullopt;
}
template <class A> consteval bool has(info r) { return annotation<A>(r).has_value(); }
consteval bool is_specialization(info t, info tmpl) { return has_template_arguments(t) && template_of(t) == tmpl; }
// the cli::range<X> annotation of a member (X unknown here), or the null reflection
consteval info range_annotation(info m) {
    for (info a : annotations_of(m))
        if (is_specialization(remove_const(type_of(a)), ^^cli::range)) return a;
    return info{};
}

// ------------------------------------------------------------------ type classification
enum class kind { unsupported, flag, single, optional, list, group, command };
enum class vkind { none, integer, floating, string, enumeration };
struct shape {
    kind k = kind::unsupported;
    vkind v = vkind::none;
    info value{};
};
consteval vkind value_kind(info t) {
    t = dealias(t);
    if (t == dealias(^^std::string)) return vkind::string;
    if (is_enum_type(t)) return vkind::enumeration;
    if (t == ^^float || t == ^^double) return vkind::floating;
    for (info i : {^^signed char, ^^unsigned char, ^^short, ^^unsigned short, ^^int, ^^unsigned, ^^long,
                   ^^unsigned long, ^^long long, ^^unsigned long long})
        if (t == i) return vkind::integer;
    return vkind::none;
}
consteval shape classify(info t) {
    t = dealias(t);
    if (t == ^^bool) return {kind::flag};
    if (vkind v = value_kind(t); v != vkind::none) return {kind::single, v, t};
    if (is_specialization(t, ^^std::optional) || is_specialization(t, ^^std::vector)) {
        info arg = dealias(template_arguments_of(t)[0]);
        vkind v = value_kind(arg);
        if (v == vkind::none) return {};
        return {is_specialization(t, ^^std::optional) ? kind::optional : kind::list, v, arg};
    }
    if (is_specialization(t, ^^std::variant)) {
        std::vector<info> alts = template_arguments_of(t);
        std::size_t first = !alts.empty() && dealias(alts[0]) == ^^std::monostate ? 1 : 0;
        if (alts.size() == first) return {};
        for (std::size_t i = first; i < alts.size(); ++i)
            if (!is_class_type(alts[i]) || dealias(alts[i]) == ^^std::monostate) return {};
        return {kind::command};
    }
    if (is_class_type(t)) return {kind::group};
    return {};
}
consteval kind member_kind(info m) { return classify(type_of(m)).k; }

// ------------------------------------------------------------------ names
consteval std::string dashed(std::string_view id) {
    std::string s(id);
    for (char& c : s)
        if (c == '_') c = '-';
    return s;
}
consteval std::string lowered(std::string_view id) {
    std::string s(id);
    for (char& c : s)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return s;
}
consteval std::string value_name(info enumerator) {
    if (auto n = annotation<cli::name>(enumerator)) return n->text;
    return std::string(identifier_of(enumerator));
}
consteval std::string class_name(info cls) {
    if (auto n = annotation<cli::name>(cls)) return n->text;
    // a class template specialization has no identifier of its own
    return lowered(identifier_of(has_template_arguments(cls) ? template_of(cls) : cls));
}
consteval std::string class_help(info cls) {
    if (auto h = annotation<cli::help>(cls)) return h->text;
    return "";
}
template <class C> constexpr std::string_view command_name = std::define_static_string(class_name(^^C));

// ------------------------------------------------------------------ the entries of a spec
struct entry {  // only exists during constant evaluation
    info member{};
    shape type{};
    std::string id, name, display, help, env;
    char letter = 0;
    bool has_letter = false, positional = false, required = false, counter = false, count_marked = false;
    bool has_default = false, has_env = false, has_range = false;
};
consteval void collect(info cls, const std::string& prefix, std::vector<entry>& out) {
    for (info b : bases_of(cls, ctx)) collect(type_of(b), prefix, out);
    for (info m : nonstatic_data_members_of(cls, ctx)) {
        entry e;
        e.member = m;
        e.type = classify(type_of(m));
        if (e.type.k == kind::group) {
            auto p = annotation<cli::prefix>(m);
            collect(dealias(type_of(m)), p ? prefix + p->text : prefix, out);
            continue;
        }
        e.id = has_identifier(m) ? std::string(identifier_of(m)) : std::string();
        auto renamed = annotation<cli::name>(m);
        e.name = prefix + (renamed ? std::string(renamed->text) : dashed(e.id));
        e.positional = has<cli::positional_t>(m);
        e.display = e.positional ? "<" + e.name + ">" : "--" + e.name;
        if (auto s = annotation<cli::short_name>(m)) {
            e.has_letter = true;
            e.letter = s->letter;
        }
        if (auto h = annotation<cli::help>(m)) e.help = h->text;
        if (auto v = annotation<cli::env>(m)) {
            e.has_env = true;
            e.env = v->variable;
        }
        e.has_default = has_default_member_initializer(m);
        e.count_marked = has<cli::count_t>(m);
        e.counter = e.count_marked && !e.positional && e.type.k == kind::single && e.type.v == vkind::integer;
        e.required = has<cli::required_t>(m) || (e.positional && e.type.k == kind::single && !e.has_default);
        e.has_range = range_annotation(m) != info{};
        out.push_back(e);
    }
}
consteval std::vector<entry> entries(info cls) {
    std::vector<entry> out;
    collect(cls, "", out);
    return out;
}
consteval bool is_option(const entry& e) { return e.type.k != kind::unsupported && e.type.k != kind::command; }
consteval std::vector<entry> options(info cls) {
    std::vector<entry> out;
    for (const entry& e : entries(cls))
        if (is_option(e)) out.push_back(e);
    return out;
}
consteval info command_type(info cls) {  // the std::variant of the first sub-command member, or null
    for (const entry& e : entries(cls))
        if (e.type.k == kind::command) return dealias(type_of(e.member));
    return info{};
}
consteval std::vector<info> alternatives(info variant) {
    std::vector<info> out;
    for (info a : template_arguments_of(variant))
        if (dealias(a) != ^^std::monostate) out.push_back(dealias(a));
    return out;
}
consteval bool command_optional(info variant) { return dealias(template_arguments_of(variant)[0]) == ^^std::monostate; }

// ------------------------------------------------------------------ validation
consteval std::vector<std::string> problems_of(info cls) {
    std::vector<entry> es = entries(cls);
    bool has_command = command_type(cls) != info{};
    std::vector<std::string> out;
    std::size_t commands = 0;
    std::string variadic, optional_positional;
    for (std::size_t i = 0; i < es.size(); ++i) {
        const entry& e = es[i];
        if (e.type.k == kind::unsupported) {
            out.push_back("unsupported type for member '" + e.id + "'");
            continue;
        }
        if (e.type.k == kind::command) {
            if (++commands > 1) out.push_back("more than one sub-command member");
            continue;
        }
        if (!e.positional) {
            for (std::size_t j = 0; j < i; ++j)
                if (is_option(es[j]) && !es[j].positional && es[j].name == e.name) {
                    out.push_back("duplicate option '--" + e.name + "'");
                    break;
                }
        }
        if (e.has_letter) {
            char c = e.letter;
            if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')))
                out.push_back("invalid short name for '" + e.display + "'");
            for (std::size_t j = 0; j < i; ++j)
                if (is_option(es[j]) && es[j].has_letter && es[j].letter == c) {
                    out.push_back(std::string("duplicate short name '-") + c + "' for '" + e.display + "'");
                    break;
                }
        }
        if (e.count_marked && !(e.type.k == kind::single && e.type.v == vkind::integer))
            out.push_back("count on non-integer option '" + e.display + "'");
        if (e.has_range && e.type.v != vkind::integer && e.type.v != vkind::floating)
            out.push_back("range on non-numeric option '" + e.display + "'");
        if (e.positional) {
            if (!variadic.empty()) out.push_back("positional '" + e.display + "' after variadic '" + variadic + "'");
            if (e.required && !optional_positional.empty())
                out.push_back("required positional '" + e.display + "' after optional '" + optional_positional + "'");
            if (has_command) out.push_back("positional '" + e.display + "' in a spec with sub-commands");
            if (e.type.k == kind::list && variadic.empty()) variadic = e.display;
            if (e.type.k != kind::list && !e.required && optional_positional.empty()) optional_positional = e.display;
        }
    }
    return out;
}
consteval std::vector<std::string> names_of(info cls) {
    std::vector<std::string> out;
    for (const entry& e : options(cls)) out.push_back(e.display);
    return out;
}
// A static array of string_view (string_view is not structural, so not define_static_array).
template <info List, class T> constexpr std::size_t list_size = [:List:](^^T).size();
template <info List, class T>
constexpr auto list = [] {
    std::array<std::string_view, list_size<List, T>> a{};
    std::size_t i = 0;
    for (const std::string& s : [:List:](^^T)) a[i++] = std::define_static_string(s);
    return a;
}();
template <class T>
constexpr std::string_view spec_error =
    std::define_static_string(list_size<^^problems_of, T> == 0 ? std::string() : "invalid cli spec: " + problems_of(^^T)[0]);

// ------------------------------------------------------------------ walking the options of an object
// Calls f.option<m>(member, index) for every option (m reflects the data member) and
// f.command(member) for a sub-command member, in entry order; `index` counts the options.
template <class O, class F> constexpr void walk(O& obj, std::size_t& index, F& f) {
    using S = std::remove_const_t<O>;
    template for (constexpr info b : std::define_static_array(bases_of(^^S, ctx))) {
        using B = typename [:type_of(b):];
        walk<std::conditional_t<std::is_const_v<O>, const B, B>, F>(obj, index, f);
    }
    template for (constexpr info m : std::define_static_array(nonstatic_data_members_of(^^S, ctx))) {
        if constexpr (member_kind(m) == kind::group)
            walk(obj.[:m:], index, f);
        else if constexpr (member_kind(m) == kind::command)
            f.command(obj.[:m:]);
        else if constexpr (member_kind(m) == kind::unsupported) {
        } else if constexpr (is_bit_field(m)) {  // a reference cannot bind to a bit-field: go through a copy
            auto copy = obj.[:m:];
            f.template option<m>(copy, index++);
            if constexpr (!std::is_const_v<O>) obj.[:m:] = copy;
        } else
            f.template option<m>(obj.[:m:], index++);
    }
}

// ------------------------------------------------------------------ usage text
template <class E> constexpr std::string enum_text(E value) {
    template for (constexpr info e : std::define_static_array(enumerators_of(^^E)))
        if (value == [:e:]) return value_name(e);
    return std::to_string(std::to_underlying(value));
}
struct default_texts {
    std::vector<std::string> texts;
    template <info, class F> constexpr void option(const F& field, std::size_t) {
        if constexpr (std::is_same_v<F, std::string>) texts.push_back(field);
        else if constexpr (std::is_enum_v<F>) texts.push_back(enum_text(field));
        else if constexpr (std::is_integral_v<F> && !std::is_same_v<F, bool>) texts.push_back(std::format("{}", +field));
        else texts.push_back("");
    }
    constexpr void command(const auto&) {}
};
consteval std::string type_text(const entry& e) {
    switch (e.type.v) {
        case vkind::integer: return "int";
        case vkind::floating: return "float";
        case vkind::string: return "string";
        default: break;
    }
    std::string s;
    for (info en : enumerators_of(e.type.value)) {
        if (!s.empty()) s += '|';
        s += value_name(en);
    }
    return s;
}
consteval std::string table(const std::vector<std::pair<std::string, std::string>>& rows) {
    std::size_t width = 0;
    for (const auto& r : rows) width = std::max(width, r.first.size());
    std::string out;
    for (const auto& [left, text] : rows) {
        out += "  " + left;
        if (!text.empty()) out += std::string(width - left.size() + 2, ' ') + text;
        out += '\n';
    }
    return out;
}
template <class T> consteval std::string usage_text() {
    std::vector<entry> opts = options(^^T);
    default_texts defaults;
    {
        T object{};  // (GCC rejects a `const T` here when a default member initializer builds a std::string)
        std::size_t index = 0;
        walk(std::as_const(object), index, defaults);
    }
    std::string out;
    if (std::string h = class_help(^^T); !h.empty()) out += h + "\n\n";
    out += "Usage: " + class_name(^^T);
    std::vector<std::pair<std::string, std::string>> arguments, named, commands;
    std::string synopsis;
    for (std::size_t i = 0; i < opts.size(); ++i) {
        const entry& e = opts[i];
        std::string dots = e.type.k == kind::list ? "..." : "";
        std::string token = (e.required ? e.display : "[" + e.name + "]") + dots;  // for a positional
        std::string text = e.help;
        auto add = [&](const std::string& part) { text += (text.empty() ? "" : " ") + part; };
        if (e.has_default && e.type.k == kind::single && !e.counter && e.type.v != vkind::floating)
            add("[default: " + defaults.texts[i] + "]");
        if (e.has_env) add("[env: " + e.env + "]");
        if (e.positional) {
            arguments.emplace_back(token, text);
            synopsis += " " + token;
        } else {
            if (e.required) add("[required]");
            std::string left = e.has_letter ? std::string("-") + e.letter + ", " : std::string("    ");
            left += e.display;
            if (e.type.k != kind::flag && !e.counter) left += " <" + type_text(e) + ">" + dots;
            named.emplace_back(left, text);
        }
    }
    if (!named.empty()) out += " [OPTIONS]";
    out += synopsis;
    if (info v = command_type(^^T); v != info{}) {
        out += command_optional(v) ? " [COMMAND]" : " <COMMAND>";
        for (info a : alternatives(v)) commands.emplace_back(class_name(a), class_help(a));
    }
    out += '\n';
    if (!arguments.empty()) out += "\nArguments:\n" + table(arguments);
    if (!named.empty()) out += "\nOptions:\n" + table(named);
    if (!commands.empty()) out += "\nCommands:\n" + table(commands);
    return out;
}
template <class T> consteval std::string_view checked_usage() {
    static_assert(list_size<^^problems_of, T> == 0, spec_error<T>);
    if constexpr (list_size<^^problems_of, T> == 0)
        return std::define_static_string(usage_text<T>());
    else
        return {};
}

// ------------------------------------------------------------------ run time
struct option_data {  // structural: the strings point into static storage
    const char* name;
    const char* display;
    const char* env;  // null if none
    char letter;      // 0 if none
    bool positional, required, counter, flag, list;
};
consteval std::vector<option_data> make_option_data(info cls) {
    std::vector<option_data> out;
    for (const entry& e : options(cls))
        out.push_back({std::define_static_string(e.name), std::define_static_string(e.display),
                       e.has_env ? std::define_static_string(e.env) : nullptr, e.has_letter ? e.letter : '\0',
                       e.positional, e.required, e.counter, e.type.k == kind::flag, e.type.k == kind::list});
    return out;
}
template <class T> constexpr std::span<const option_data> option_table = std::define_static_array(make_option_data(^^T));
template <class T> constexpr bool has_command = command_type(^^T) != info{};

template <class V> bool convert(std::string_view text, V& out) {
    if constexpr (std::is_same_v<V, std::string>) {
        out = text;
        return true;
    } else if constexpr (std::is_enum_v<V>) {
        template for (constexpr info e : std::define_static_array(enumerators_of(^^V))) {
            static constexpr std::string_view name = std::define_static_string(value_name(e));
            if (text == name) {
                out = [:e:];
                return true;
            }
        }
        return false;
    } else {
        auto [end, ec] = std::from_chars(text.data(), text.data() + text.size(), out);
        return ec == std::errc() && end == text.data() + text.size();
    }
}
template <class F> constexpr bool is_optional = false;
template <class V> constexpr bool is_optional<std::optional<V>> = true;
template <class F> constexpr bool is_vector = false;
template <class V, class A> constexpr bool is_vector<std::vector<V, A>> = true;

enum class action { occurrence, value, environment };
struct setter {  // applies one action to option number `target`
    std::span<const option_data> table;
    std::size_t target;
    action what;
    std::string_view text;
    std::string& error;

    template <info M, class V> bool value(V& out, const option_data& o) {
        V v{};
        if (!convert(text, v)) {
            error = std::format("invalid value '{}' for '{}'", text, o.display);
            return false;
        }
        if constexpr (std::is_arithmetic_v<V> && range_annotation(M) != info{}) {
            // extract<> needs the exact type of the annotation: cli::range<X> for whatever X was used
            constexpr auto r = extract<typename [:remove_const(type_of(range_annotation(M))):]>(range_annotation(M));
            if (static_cast<long double>(v) < static_cast<long double>(r.min) ||
                static_cast<long double>(v) > static_cast<long double>(r.max)) {
                error = std::format("value '{}' for '{}' is out of range {}..{}", text, o.display, r.min, r.max);
                return false;
            }
        }
        out = std::move(v);
        return true;
    }
    template <info M, class F> void option(F& field, std::size_t index) {
        if (index != target) return;
        const option_data& o = table[index];
        if constexpr (std::is_same_v<F, bool>) {
            if (what == action::occurrence || text == "1" || text == "true") field = true;
            else if (text == "0" || text == "false") field = false;
            else error = std::format("invalid value '{}' for '{}'", text, o.display);
        } else if constexpr (is_optional<F>) {
            typename F::value_type v{};
            if (value<M>(v, o)) field = std::move(v);
        } else if constexpr (is_vector<F>) {
            typename F::value_type v{};
            if (value<M>(v, o)) field.push_back(std::move(v));
        } else {
            if constexpr (std::is_integral_v<F>) {
                if (what == action::occurrence) {
                    ++field;
                    return;
                }
            }
            value<M>(field, o);
        }
    }
    void command(auto&) {}
};
struct command_runner {  // parses the remaining arguments with the alternative called `name`
    std::string_view name;
    std::span<const std::string_view> rest;
    bool run;  // false: only check that a command was given
    bool given;
    std::string& error;

    template <class... A> void command(std::variant<A...>& member) {
        if (!run) {
            if (!given && !std::is_same_v<A...[0], std::monostate>) error = "missing command";
            return;
        }
        bool found = false;
        template for (constexpr info alt : std::define_static_array(alternatives(^^std::variant<A...>))) {
            using Alt = typename [:alt:];
            if (!found && name == command_name<Alt>) {
                found = true;
                if (auto sub = sol::parse<Alt>(rest)) member = std::move(*sub);
                else error = sub.error();
            }
        }
        if (!found) error = std::format("unknown command '{}'", name);
    }
    template <info> void option(auto&, std::size_t) {}
};

template <class T> std::expected<T, std::string> parse_valid(std::span<const std::string_view> args) {
    T result{};
    std::span<const option_data> table = option_table<T>;
    std::vector<bool> given(table.size(), false);
    std::string error;
    auto apply = [&](std::size_t target, action what, std::string_view text) {
        const option_data& o = table[target];
        if (what != action::environment && !o.list && !o.counter && given[target]) {
            error = std::format("option '{}' given more than once", o.display);
            return false;
        }
        setter s{table, target, what, text, error};
        std::size_t index = 0;
        walk(result, index, s);
        given[target] = true;
        return error.empty();
    };
    auto find = [&](auto&& pred) {
        std::size_t i = 0;
        while (i < table.size() && !pred(table[i])) ++i;
        return i;
    };
    bool options_ended = false, command_given = false;
    std::size_t next_positional = 0;
    for (std::size_t a = 0; a < args.size(); ++a) {
        std::string_view arg = args[a];
        if (!options_ended && arg == "--") {
            options_ended = true;
        } else if (!options_ended && arg.starts_with("--")) {
            std::size_t eq = arg.find('=');
            std::string_view name = arg.substr(2, eq == arg.npos ? arg.npos : eq - 2);
            std::size_t i = find([&](const option_data& o) { return !o.positional && name == o.name; });
            if (i == table.size()) return std::unexpected(std::format("unknown option '--{}'", name));
            if (table[i].flag || table[i].counter) {
                if (eq != arg.npos) return std::unexpected(std::format("option '--{}' takes no value", name));
                if (!apply(i, action::occurrence, {})) return std::unexpected(error);
            } else {
                std::string_view text;
                if (eq != arg.npos) text = arg.substr(eq + 1);
                else if (a + 1 < args.size()) text = args[++a];
                else return std::unexpected(std::format("option '--{}' requires a value", name));
                if (!apply(i, action::value, text)) return std::unexpected(error);
            }
        } else if (!options_ended && arg.size() >= 2 && arg[0] == '-') {
            for (std::size_t c = 1; c < arg.size(); ++c) {
                std::size_t i = find([&](const option_data& o) { return !o.positional && o.letter == arg[c]; });
                if (i == table.size()) return std::unexpected(std::format("unknown option '-{}'", arg[c]));
                if (table[i].flag || table[i].counter) {
                    if (!apply(i, action::occurrence, {})) return std::unexpected(error);
                    continue;
                }
                std::string_view text;
                if (c + 1 < arg.size()) text = arg.substr(c + 1);
                else if (a + 1 < args.size()) text = args[++a];
                else return std::unexpected(std::format("option '{}' requires a value", table[i].display));
                if (!apply(i, action::value, text)) return std::unexpected(error);
                break;
            }
        } else if (has_command<T>) {
            command_runner r{arg, args.subspan(a + 1), true, true, error};
            std::size_t index = 0;
            walk(result, index, r);
            if (!error.empty()) return std::unexpected(error);
            command_given = true;
            break;
        } else {
            while (next_positional < table.size() && !table[next_positional].positional) ++next_positional;
            if (next_positional == table.size()) return std::unexpected(std::format("unexpected argument '{}'", arg));
            if (!apply(next_positional, action::value, arg)) return std::unexpected(error);
            if (!table[next_positional].list) ++next_positional;
        }
    }
    for (std::size_t i = 0; i < table.size(); ++i)
        if (!given[i] && table[i].env)
            if (const char* text = std::getenv(table[i].env))
                if (!apply(i, action::environment, text)) return std::unexpected(error);
    for (std::size_t i = 0; i < table.size(); ++i)
        if (table[i].required && !given[i]) return std::unexpected(std::format("missing required '{}'", table[i].display));
    if (has_command<T>) {
        command_runner r{{}, {}, false, command_given, error};
        std::size_t index = 0;
        walk(result, index, r);
        if (!error.empty()) return std::unexpected(error);
    }
    return result;
}
}  // namespace impl

template <class T> constexpr std::span<const std::string_view> problems{impl::list<^^impl::problems_of, T>};
template <class T> constexpr bool valid = impl::list_size<^^impl::problems_of, T> == 0;
template <class T> constexpr std::span<const std::string_view> option_names{impl::list<^^impl::names_of, T>};
template <class T> constexpr std::string_view usage = impl::checked_usage<T>();

template <class T> std::expected<T, std::string> parse(std::span<const std::string_view> args) {
    static_assert(valid<T>, impl::spec_error<T>);
    if constexpr (valid<T>)
        return impl::parse_valid<T>(args);
    else
        return std::unexpected(std::string(impl::spec_error<T>));
}
}  // namespace sol
