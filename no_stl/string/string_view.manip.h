#pragma once


#include "./string_view.h"
#include "no_stl/optional/optional_integer.h"
#include "no_stl/function/function.h"
namespace mto::no_stl::string::string_view {
namespace string_view = mto::no_stl::string::string_view;
using mto::no_stl::optional::optional_integer::opt_uint_t;
using mto::no_stl::function::function::function_t;
}
#include "cpp_tools/defines.h"
namespace mto::no_stl::string::string_view {

size_t parse_valid_size_t(string_view_t str);

/**
 * find family
 */
bool starts_with(string_view_t view, string_view_t pattern);
opt_uint_t<size_t> find_first(string_view_t str, char c);
opt_uint_t<size_t> find_first_pos(string_view_t str, string_view_t pattern);

string_view_t extract_line(string_view_t &str);
string_view_t get_line(string_view_t str);

void split(string_view_t str, char sep,
           function_t<void(string_view_t elt)> const &on_elt);

bool copy_to_c_str(char *dst, size_t dst_size, string_view_t str);

}
