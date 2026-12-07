#pragma once

#include "core/types.h"
#include <string>

namespace parkuchet {

std::string serializeState(const ParkingState& state);
bool deserializeState(const std::string& content, ParkingState& out_state, std::string& out_error);

} // namespace parkuchet
