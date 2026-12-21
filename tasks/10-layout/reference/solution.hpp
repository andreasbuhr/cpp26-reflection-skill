#pragma once
#include <algorithm>
#include <cstddef>
#include <meta>
#include <string>
#include <string_view>
#include <vector>

namespace sol {
using std::meta::info;

struct member_info {
    std::string_view name;
    std::size_t byte_offset;
    std::size_t bit_offset;
    std::size_t bit_size;
    std::size_t alignment;
    std::size_t type_size;
    bool is_bit_field;
};
struct base_info {
    info type;
    std::size_t byte_offset;
    bool is_virtual;
};
struct hole {
    std::size_t bit_offset;
    std::size_t bit_count;
};
struct flat_member {
    info member;
    std::size_t bit_offset;
};

namespace detail {
consteval std::vector<info> data_members(info cls) {
    std::vector<info> out;
    for (info m : members_of(cls, std::meta::access_context::unchecked()))
        if (is_nonstatic_data_member(m) || is_bit_field(m)) out.push_back(m);  // unnamed bit-fields are not data members
    return out;
}
consteval std::vector<info> direct_bases(info cls) { return bases_of(cls, std::meta::access_context::unchecked()); }
consteval bool is_unnamed_bit_field(info m) { return is_bit_field(m) && !has_identifier(m); }
}  // namespace detail

consteval std::vector<member_info> members(info cls) {
    std::vector<member_info> out;
    for (info m : detail::data_members(cls)) {
        member_info r{};
        if (has_identifier(m)) r.name = identifier_of(m);
        r.byte_offset = offset_of(m).bytes;
        r.bit_offset = offset_of(m).bits;
        r.bit_size = bit_size_of(m);
        r.is_bit_field = is_bit_field(m);
        r.alignment = r.is_bit_field ? 0 : alignment_of(m);
        r.type_size = size_of(remove_reference(type_of(m)));
        out.push_back(r);
    }
    return out;
}

consteval std::vector<base_info> bases(info cls) {
    std::vector<base_info> out;
    for (info b : detail::direct_bases(cls))
        out.push_back({type_of(b), static_cast<std::size_t>(offset_of(b).bytes), is_virtual(b)});
    return out;
}

template <info M> constexpr std::size_t byte_offset_v = offset_of(M).bytes;
template <info M> constexpr std::size_t bit_offset_v = offset_of(M).total_bits();

namespace detail {
consteval std::vector<bool> occupancy(info cls) {
    std::vector<bool> bits(size_of(cls) * 8, false);
    auto mark = [&](std::size_t first, std::size_t count) {
        for (std::size_t i = first; i < first + count; ++i) bits[i] = true;
    };
    for (info b : direct_bases(cls))
        if (!is_empty_type(type_of(b))) mark(offset_of(b).total_bits(), bit_size_of(b));
    for (info m : data_members(cls))
        if (!is_unnamed_bit_field(m) && !is_empty_type(type_of(m))) mark(offset_of(m).total_bits(), bit_size_of(m));
    return bits;
}
}  // namespace detail

consteval std::vector<hole> holes(info cls) {
    std::vector<hole> out;
    std::vector<bool> bits = detail::occupancy(cls);
    for (std::size_t i = 0; i < bits.size();) {
        if (bits[i]) { ++i; continue; }
        std::size_t j = i;
        while (j < bits.size() && !bits[j]) ++j;
        out.push_back({i, j - i});
        i = j;
    }
    return out;
}
consteval std::size_t padding_bits(info cls) {
    std::size_t n = 0;
    for (hole h : holes(cls)) n += h.bit_count;
    return n;
}
consteval bool is_tightly_packed(info cls) { return padding_bits(cls) == 0; }

consteval std::size_t reordered_size(info cls) {
    std::vector<member_info> ms = members(cls);
    std::ranges::stable_sort(ms, std::ranges::greater{}, &member_info::alignment);
    std::size_t offset = 0, max_align = 1;
    for (const member_info& m : ms) {
        offset = (offset + m.alignment - 1) / m.alignment * m.alignment + m.bit_size / 8;
        max_align = std::max(max_align, m.alignment);
    }
    offset = (offset + max_align - 1) / max_align * max_align;
    return offset == 0 ? 1 : offset;
}

consteval std::string dump(info cls) {
    std::string out(identifier_of(cls));
    out += " size=" + std::to_string(size_of(cls)) + " align=" + std::to_string(alignment_of(cls)) + "\n";
    for (const base_info& b : bases(cls)) {
        out += b.is_virtual ? "  virtual base " : "  base ";
        out += identifier_of(b.type);
        out += " @" + std::to_string(b.byte_offset) + "\n";
    }
    for (const member_info& m : members(cls)) {
        out += "  ";
        out += m.name.empty() ? std::string_view("-") : m.name;
        out += " @" + std::to_string(m.byte_offset);
        if (m.is_bit_field)
            out += "." + std::to_string(m.bit_offset) + " bits=" + std::to_string(m.bit_size);
        else
            out += " size=" + std::to_string(m.bit_size / 8) + " align=" + std::to_string(m.alignment);
        out += "\n";
    }
    return out;
}

namespace detail {
consteval void flatten_into(info cls, std::size_t start, std::vector<flat_member>& out) {
    for (info s : subobjects_of(cls, std::meta::access_context::unchecked())) {
        std::size_t at = start + offset_of(s).total_bits();
        info t = type_of(s);
        if (is_class_type(t))
            flatten_into(t, at, out);
        else
            out.push_back({s, at});
    }
}
}  // namespace detail
consteval std::vector<flat_member> flatten(info cls) {
    std::vector<flat_member> out;
    detail::flatten_into(cls, 0, out);
    return out;
}
}  // namespace sol
