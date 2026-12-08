#pragma once


#include "cpp_tools/contract.h"

#include "./opt_value.h"
namespace mto::no_stl::optional::optional_integer {
namespace opt_value = mto::no_stl::optional::opt_value;
}
#include "cpp_tools/defines.h"
namespace mto::no_stl::optional::optional_integer {

using nullopt_uint_t = opt_value::nullopt_t;
inline constexpr auto nullopt_uint = opt_value::nullopt;

template <typename unsigned_int_t>
using opt_uint_t = opt_value::opt_value_t<
      unsigned_int_t, 
      opt_value::constexpr_t<unsigned_int_t, unsigned_int_t(-1)>>;

}

namespace mto::no_stl::optional {
  using namespace mto::no_stl::optional::optional_integer;
}
