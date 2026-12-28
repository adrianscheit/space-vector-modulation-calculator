#pragma once

#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <string>
#include <vector>

namespace svm
{

/// Mathematical constants shared by the calculator.
inline constexpr long double kPi = 3.141592653589793238462643383279502884L;
inline constexpr long double kTwoPi = 2.0L * kPi;
inline constexpr long double kDegToRad = kPi / 180.0L;
/// 120 degrees in radians: the phase offset between the three phases.
inline constexpr long double kPhaseOffsetRad = 120.0L * kDegToRad;

/// Number of significant digits written to CSV files.
inline constexpr int kCsvPrecision = 12;

/// One sample of the three-phase reference and the derived PWM duties.
struct Sample
{
    long double angle_rad = 0.0L;
    long double phase_a = 0.0L;
    long double phase_b = 0.0L;
    long double phase_c = 0.0L;
    long double v_min = 0.0L;
    long double v_max = 0.0L;
    long double v_center = 0.0L;
    /// (phase_a - v_min) / max_amplitude, in [0, 1].
    long double pwm_min_shift = 0.0L;
    /// (v_max - phase_a) / max_amplitude, in [0, 1].
    long double pwm_max_shift = 0.0L;
    /// (phase_a - v_center) / max_amplitude + 0.5, in [0, 1].
    long double pwm_centered = 0.0L;
};

/// Peak-to-peak amplitude of the three-phase reference:
/// sin(60 degrees) - sin(-60 degrees) = sqrt(3).
long double max_amplitude() noexcept;

/// Compute all quantities for a single electrical angle (in radians).
Sample compute_sample(long double angle_rad) noexcept;

/// Compute `resolution` evenly spaced samples over [0, 2*pi).
/// Throws std::invalid_argument when `resolution` is zero.
std::vector<Sample> compute_table(std::size_t resolution);

/// Convert a normalized duty cycle in [0, 1] to an 8-bit PWM value.
/// Values outside [0, 1] are clamped; rounding is half away from zero.
std::uint8_t duty_to_u8(long double duty) noexcept;

/// Write the samples as CSV with a header row.
void write_csv(std::ostream& out, const std::vector<Sample>& table);

/// Write a C source fragment declaring `const uint8_t symbol[]` containing
/// duty_to_u8(sample.pwm_min_shift) for every sample.
void write_c_table(std::ostream& out,
                   const std::vector<Sample>& table,
                   const std::string& symbol);

}  // namespace svm
