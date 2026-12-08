#include "cpp_tools/contract.h"
#include <cstring>

#include "./string_view.manip.h"
namespace mto::no_stl::string::string_view {
namespace string_view = mto::no_stl::string::string_view;
}
#include "cpp_tools/defines.h"
namespace mto::no_stl::string::string_view {

size_t parse_valid_size_t(string_view_t str) {
  REQUIRES(str.size() > 0);
  size_t res = 0;
  for (let c : str) {
    REQUIRES(c >= '0' && c <= '9');
    res *= 10;
    res += c - '0';
  }
  return res;
}

bool starts_with(string_view_t view, string_view_t pattern) {
  if (view.size() < pattern.size())
    return false;

  for (let i : pattern.foreach_index()) {
    if (view[i] != pattern[i])
      return false;
  }

  return true;
}

opt_uint_t<size_t> find_first_pos(string_view_t str, string_view_t pattern) {
  for (let i : str.foreach_index()) {
    let remaining = str.slice(i);
    if (starts_with(remaining, pattern)) {
      return i;
    }
  }
  return opt_uint_t<size_t>::create_nullopt();
}

opt_uint_t<size_t> find_first(string_view_t str, char c) {
  for (let i : str.foreach_index()) {
    if (str[i] == c)
      return i;
  }
  return opt_uint_t<size_t>::create_nullopt();
}

string_view_t extract_line(string_view_t &str) {
  let opt_eol = find_first(str, '\n');
  if (!opt_eol) {
    let res = str;
    str = str.slice(str.size());
    return res;
  } else {
    let res = string_view_t{str._data, *opt_eol};
    str = str.slice(res.size() + 1);
    return res;
  }
}

string_view_t get_line(string_view_t str) {
  return extract_line(str);
}

void split(string_view_t str, char sep,
           function_t<void(string_view_t elt)> const &on_elt) {
  auto cur = string_view_t{str.data(), 0};
  for (auto const &c : str) {
    if (c != sep) {
      cur._size++;
    } else {
      on_elt(cur);
      cur = string_view_t{
          cur.data() + cur.size() + 1,
          0,
      };
    }
  }
  on_elt(cur);
}

bool copy_to_c_str(char *dst, size_t dst_size, string_view_t str) {
  if (str.size() + 1 > dst_size) {
    return false;
  } else {
    memcpy(dst, str.begin(), str.size());
    dst[str.size()] = 0;
    return true;
  }
}

}
