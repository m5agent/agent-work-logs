// Includes only DataWrapper.hpp, then asks whether DataWrapperT<void> is the
// stdio-backed wrapper. Fails to even name FILE on the base revision.
#include <type_traits>
#include "lgfx/v1/misc/DataWrapper.hpp"
static_assert(std::is_base_of<lgfx::v1::DataWrapperT<FILE>, lgfx::v1::DataWrapperT<void> >::value,
              "DataWrapperT<void> is not derived from DataWrapperT<FILE>");
