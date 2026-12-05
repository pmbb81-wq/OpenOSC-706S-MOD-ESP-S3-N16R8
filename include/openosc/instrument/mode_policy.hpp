#pragma once
#include "openosc/instrument/mode.hpp"

namespace openosc {
// MODE tap cycles DMM -> Scope -> Generator -> DMM.
constexpr MeasurementMode nextMode(MeasurementMode mode) {
    switch (mode) {
    case MeasurementMode::Multimeter: return MeasurementMode::Oscilloscope;
    case MeasurementMode::Oscilloscope: return MeasurementMode::Generator;
    default: return MeasurementMode::Multimeter;
    }
}
// MODE hold: open the generator from Scope or DMM. From the generator, open DMM.
constexpr MeasurementMode heldMode(MeasurementMode mode) {
    return mode == MeasurementMode::Generator ? MeasurementMode::Multimeter : MeasurementMode::Generator;
}
} // namespace openosc
