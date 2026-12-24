#ifndef UTIL_H
#define UTIL_H

#include <array>


template<class... A>
constexpr auto Array( A&&... a ) {
    return std::array<int64_t, sizeof...( a )>{ static_cast<int64_t>( a )... };
}


#endif
