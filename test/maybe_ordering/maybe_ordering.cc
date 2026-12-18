#include <algorithm>
#include <set>
#include <type_traits>
#include <utility>
#include <vector>
#include "napi.h"

using namespace Napi;

namespace {

// Like many generic helpers, these use `<` when the type has it and `==`
// otherwise, so the same code compiles as C++17 and as C++20.
template <typename T, typename = void>
struct HasLess : std::false_type {};

template <typename T>
struct HasLess<
    T,
    std::void_t<decltype(std::declval<const T&>() < std::declval<const T&>())>>
    : std::true_type {};

template <typename T>
bool AreEquivalent(const T& a, const T& b) {
  if constexpr (HasLess<T>::value) {
    return !(a < b) && !(b < a);
  } else {
    return a == b;
  }
}

template <typename T>
size_t CountDistinct(const std::vector<T>& values) {
  if constexpr (HasLess<T>::value) {
    return std::set<T>(values.begin(), values.end()).size();
  } else {
    std::vector<T> distinct;
    for (const T& value : values) {
      if (std::find(distinct.begin(), distinct.end(), value) ==
          distinct.end()) {
        distinct.push_back(value);
      }
    }
    return distinct.size();
  }
}

template <typename T>
Value Equivalent(const CallbackInfo& info) {
  bool result = AreEquivalent(Just(info[0].As<T>()), Just(info[1].As<T>()));
  return Boolean::New(info.Env(), result);
}

Value CountDistinctValues(const CallbackInfo& info) {
  std::vector<Maybe<Value>> values;
  for (size_t i = 0; i < info.Length(); ++i) {
    values.push_back(Just(info[i]));
  }
  return Number::New(info.Env(), static_cast<double>(CountDistinct(values)));
}

}  // namespace

static Object InitMaybeOrdering(Env env, Object exports) {
#if defined(_MSVC_LANG)
  exports["cplusplus"] = Number::New(env, _MSVC_LANG);
#else
  exports["cplusplus"] = Number::New(env, __cplusplus);
#endif
  exports["equivalentValues"] = Function::New(env, Equivalent<Value>);
  exports["equivalentObjects"] = Function::New(env, Equivalent<Object>);
  exports["equivalentStrings"] = Function::New(env, Equivalent<String>);
  exports["countDistinctValues"] = Function::New(env, CountDistinctValues);
  return exports;
}

NODE_API_MODULE(addon, InitMaybeOrdering)
