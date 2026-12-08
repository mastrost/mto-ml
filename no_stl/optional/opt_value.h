#pragma once


#include "cpp_tools/contract.h"
namespace mto::no_stl::optional::opt_value {
}
#include "cpp_tools/defines.h"
namespace mto::no_stl::optional::opt_value {

struct nullopt_t {};
inline constexpr auto nullopt = nullopt_t{};

// utils
template <typename _t, _t _value>
struct constexpr_t {
  static constexpr _t value = _value;
};

template <typename _t, typename _s, _s _value>
struct cast_constexpr_t {
  static constexpr _t value = _t(_value);
};

template <typename _t, typename null_value_t>
struct opt_value_t {
public:
  opt_value_t(_t _value) : value(_value) {
    REQUIRES(_value != _null_value);
  }

  opt_value_t(nullopt_t) : opt_value_t{private_t{_null_value}} {
  }

  static opt_value_t create_nullopt() {
    return opt_value_t{private_t{_null_value}};
  }

  explicit operator bool() const {
    return value != _null_value;
  }

  bool operator==(opt_value_t o) const {
    if (!bool(*this) && !bool(o))
      return true;
    if (bool(*this) != bool(o))
      return false;
    return (**this) == *o;
  }

  _t const &operator*() const {
    REQUIRES(value != _null_value);
    return value;
  }

private:
  struct private_t {
    _t unchecked_value;
  };
  opt_value_t(private_t p) : value(p.unchecked_value) {
  }
  static constexpr _t _null_value = null_value_t::value;
  _t value;
};

#ifdef IDE

template struct opt_value_t<int, constexpr_t<int, -1>>;

#endif

}

namespace mto::no_stl::optional {
  using namespace mto::no_stl::optional::opt_value;
}
