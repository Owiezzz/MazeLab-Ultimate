#include "core/types.hpp"

namespace mazelab {
bool supports(Mode mode, Algorithm algorithm) noexcept {
    return algorithm != Algorithm::BidirectionalBfs || mode == Mode::Classic;
}
}
