#pragma once

// Fern Engine - Component Base Class

#include "fern/core/core.hpp"

namespace fern {

// =============================================================================
// Component Base
// =============================================================================

struct Component {
    virtual ~Component() = default;
    EntityID entity = INVALID_ENTITY_ID;
    bool enabled = true;
};

} // namespace fern