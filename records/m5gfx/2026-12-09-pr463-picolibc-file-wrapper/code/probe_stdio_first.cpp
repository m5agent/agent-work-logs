// Simulates a build where some earlier header already pulled <stdio.h> in,
// so the only remaining question is which FILE marker the libc defines.
#include <stdio.h>
#include <type_traits>
#include "lgfx/v1/misc/DataWrapper.hpp"
static_assert(std::is_base_of<lgfx::v1::DataWrapperT<FILE>, lgfx::v1::DataWrapperT<void> >::value,
              "DataWrapperT<void> is not derived from DataWrapperT<FILE>");
static_assert(sizeof(lgfx::v1::DataWrapperT<void>) == sizeof(lgfx::v1::DataWrapperT<FILE>),
              "DataWrapperT<void> layout differs from DataWrapperT<FILE>");
