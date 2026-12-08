// Host adapters for Arduino interfaces used by the real engine and FastLED stub.
#include <string>
#include <type_traits>

using String = std::string;

template<typename A, typename B, std::enable_if_t<!std::is_same_v<A, B>, int> = 0>
constexpr auto min(A a, B b) -> std::common_type_t<A, B> { return a < b ? a : b; }

template<typename A, typename B, std::enable_if_t<!std::is_same_v<A, B>, int> = 0>
constexpr auto max(A a, B b) -> std::common_type_t<A, B> { return a > b ? a : b; }
