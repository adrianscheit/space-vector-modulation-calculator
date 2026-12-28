#pragma once

#include <cstddef>
#include <iosfwd>
#include <string>

namespace svm
{

inline constexpr const char* kVersion = "1.0.0";

/// Parsed command-line options for the calculator.
struct CliOptions
{
    std::size_t resolution = 256;
    std::string output_dir = ".";
    std::string csv_file = "result.csv";
    std::string c_file = "result0.c";
    std::string symbol = "svm_pwm0_map";
    bool show_help = false;
    bool show_version = false;
};

/// Parse command-line arguments.
/// Throws std::invalid_argument when an argument is malformed or unknown.
CliOptions parse_args(int argc, const char* const* argv);

/// Return true when `symbol` is a valid C identifier.
bool is_valid_c_identifier(const std::string& symbol) noexcept;

void print_usage(std::ostream& out, const char* program_name);

/// Return a string such as "svm-calculator 1.0.0".
std::string version_string();

}  // namespace svm
