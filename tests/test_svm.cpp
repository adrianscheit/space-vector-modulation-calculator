#include "svm/cli.hpp"
#include "svm/svm.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <initializer_list>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace
{

int g_failures = 0;

struct TestCase
{
    const char* name;
    void (*function)();
};

std::vector<TestCase>& registry()
{
    static std::vector<TestCase> tests;
    return tests;
}

struct TestRegistrar
{
    TestRegistrar(const char* name, void (*function)())
    {
        registry().push_back(TestCase{name, function});
    }
};

void report_failure(const char* file, int line, const std::string& message)
{
    ++g_failures;
    std::cerr << file << ':' << line << ": FAILED: " << message << '\n';
}

#define CHECK(condition)                                                       \
    do                                                                         \
    {                                                                          \
        if (!(condition))                                                      \
        {                                                                      \
            report_failure(__FILE__, __LINE__, #condition);                    \
        }                                                                      \
    } while (false)

#define CHECK_NEAR(actual, expected, tolerance)                                \
    do                                                                         \
    {                                                                          \
        const long double actual_value_ = (actual);                            \
        const long double expected_value_ = (expected);                        \
        if (std::abs(actual_value_ - expected_value_) > (tolerance))           \
        {                                                                      \
            std::ostringstream message_;                                       \
            message_ << #actual << " = " << actual_value_                      \
                     << ", expected " << expected_value_                       \
                     << " (tolerance " << (tolerance) << ")";                  \
            report_failure(__FILE__, __LINE__, message_.str());                \
        }                                                                      \
    } while (false)

#define CHECK_EQ(actual, expected)                                             \
    do                                                                         \
    {                                                                          \
        const auto actual_value_ = (actual);                                   \
        const auto expected_value_ = (expected);                               \
        if (!(actual_value_ == expected_value_))                               \
        {                                                                      \
            std::ostringstream message_;                                       \
            message_ << #actual << " = " << actual_value_                      \
                     << ", expected " << expected_value_;                      \
            report_failure(__FILE__, __LINE__, message_.str());                \
        }                                                                      \
    } while (false)

#define TEST(name)                                                             \
    void test_##name();                                                        \
    const TestRegistrar registrar_##name(#name, &test_##name);                 \
    void test_##name()

using svm::CliOptions;
using svm::Sample;

constexpr long double kTolerance = 1e-12L;

std::vector<std::string> split_lines(const std::string& text)
{
    std::vector<std::string> lines;
    std::istringstream input(text);
    std::string line;
    while (std::getline(input, line))
    {
        lines.push_back(line);
    }
    return lines;
}

std::size_t count_fields(const std::string& line)
{
    return static_cast<std::size_t>(
               std::count(line.begin(), line.end(), ',')) +
           1;
}

std::vector<long double> parse_csv_row(const std::string& line)
{
    std::vector<long double> values;
    std::size_t start = 0;
    while (start <= line.size())
    {
        const std::size_t comma = line.find(',', start);
        const std::size_t end =
            (comma == std::string::npos) ? line.size() : comma;
        values.push_back(std::stold(line.substr(start, end - start)));
        if (comma == std::string::npos)
        {
            break;
        }
        start = comma + 1;
    }
    return values;
}

std::vector<int> parse_c_table_values(const std::string& text)
{
    const std::size_t open = text.find('{');
    const std::size_t close = text.find('}', open);
    if (open == std::string::npos || close == std::string::npos)
    {
        return {};
    }

    std::vector<int> values;
    std::istringstream body(text.substr(open + 1, close - open - 1));
    std::string token;
    while (std::getline(body, token, ','))
    {
        const std::size_t begin = token.find_first_not_of(" \t\r\n");
        if (begin == std::string::npos)
        {
            continue;
        }
        values.push_back(std::stoi(token.substr(begin)));
    }
    return values;
}

TEST(max_amplitude_is_sqrt_of_three)
{
    CHECK_NEAR(svm::max_amplitude(), std::sqrt(3.0L), 1e-15L);
}

TEST(sample_at_zero_radians)
{
    const Sample sample = svm::compute_sample(0.0L);
    const long double sqrt3 = std::sqrt(3.0L);
    CHECK_NEAR(sample.phase_a, 0.0L, kTolerance);
    CHECK_NEAR(sample.phase_b, -sqrt3 / 2.0L, kTolerance);
    CHECK_NEAR(sample.phase_c, sqrt3 / 2.0L, kTolerance);
    CHECK_NEAR(sample.v_min, -sqrt3 / 2.0L, kTolerance);
    CHECK_NEAR(sample.v_max, sqrt3 / 2.0L, kTolerance);
    CHECK_NEAR(sample.v_center, 0.0L, kTolerance);
    CHECK_NEAR(sample.pwm_min_shift, 0.5L, kTolerance);
    CHECK_NEAR(sample.pwm_max_shift, 0.5L, kTolerance);
    CHECK_NEAR(sample.pwm_centered, 0.5L, kTolerance);
}

TEST(sample_at_quarter_period)
{
    const Sample sample = svm::compute_sample(svm::kPi / 2.0L);
    const long double sqrt3 = std::sqrt(3.0L);
    CHECK_NEAR(sample.phase_a, 1.0L, kTolerance);
    CHECK_NEAR(sample.phase_b, -0.5L, kTolerance);
    CHECK_NEAR(sample.phase_c, -0.5L, kTolerance);
    CHECK_NEAR(sample.v_min, -0.5L, kTolerance);
    CHECK_NEAR(sample.v_max, 1.0L, kTolerance);
    CHECK_NEAR(sample.v_center, 0.25L, kTolerance);
    CHECK_NEAR(sample.pwm_min_shift, sqrt3 / 2.0L, kTolerance);
    CHECK_NEAR(sample.pwm_max_shift, 0.0L, kTolerance);
    CHECK_NEAR(sample.pwm_centered, 0.5L + 0.75L / sqrt3, kTolerance);
}

TEST(sample_at_half_period)
{
    const Sample sample = svm::compute_sample(svm::kPi);
    const long double sqrt3 = std::sqrt(3.0L);
    CHECK_NEAR(sample.phase_a, 0.0L, kTolerance);
    CHECK_NEAR(sample.phase_b, sqrt3 / 2.0L, kTolerance);
    CHECK_NEAR(sample.phase_c, -sqrt3 / 2.0L, kTolerance);
    CHECK_NEAR(sample.v_min, -sqrt3 / 2.0L, kTolerance);
    CHECK_NEAR(sample.v_max, sqrt3 / 2.0L, kTolerance);
    CHECK_NEAR(sample.v_center, 0.0L, kTolerance);
    CHECK_NEAR(sample.pwm_min_shift, 0.5L, kTolerance);
    CHECK_NEAR(sample.pwm_max_shift, 0.5L, kTolerance);
    CHECK_NEAR(sample.pwm_centered, 0.5L, kTolerance);
}

TEST(duties_stay_in_unit_range_and_are_consistent)
{
    const long double sqrt3 = std::sqrt(3.0L);
    for (const std::size_t resolution :
         {std::size_t{3}, std::size_t{360}, std::size_t{1024}})
    {
        const std::vector<Sample> table = svm::compute_table(resolution);
        CHECK_EQ(table.size(), resolution);
        for (const Sample& sample : table)
        {
            CHECK(sample.pwm_min_shift >= -kTolerance &&
                  sample.pwm_min_shift <= 1.0L + kTolerance);
            CHECK(sample.pwm_max_shift >= -kTolerance &&
                  sample.pwm_max_shift <= 1.0L + kTolerance);
            CHECK(sample.pwm_centered >= -kTolerance &&
                  sample.pwm_centered <= 1.0L + kTolerance);
            const long double range_duty =
                (sample.v_max - sample.v_min) / svm::max_amplitude();
            CHECK_NEAR(sample.pwm_min_shift + sample.pwm_max_shift,
                       range_duty, kTolerance);
            CHECK(range_duty >= sqrt3 / 2.0L - kTolerance &&
                  range_duty <= 1.0L + kTolerance);
            CHECK_NEAR(sample.v_center, (sample.v_min + sample.v_max) / 2.0L,
                       kTolerance);
            const long double expected_centered_shift =
                0.5L - (sample.v_max - sample.v_min) / (2.0L * sqrt3);
            CHECK_NEAR(sample.pwm_centered - sample.pwm_min_shift,
                       expected_centered_shift, kTolerance);
        }
    }
}

TEST(table_uses_evenly_spaced_angles)
{
    constexpr std::size_t resolution = 8;
    const std::vector<Sample> table = svm::compute_table(resolution);
    CHECK_EQ(table.size(), resolution);
    const long double step = svm::kTwoPi / static_cast<long double>(resolution);
    for (std::size_t i = 0; i < table.size(); ++i)
    {
        CHECK_NEAR(table[i].angle_rad,
                   static_cast<long double>(i) * step, 1e-15L);
    }
    CHECK_NEAR(table[0].phase_a, 0.0L, kTolerance);
    CHECK_NEAR(table[2].phase_a, 1.0L, kTolerance);
    CHECK_NEAR(table[4].phase_a, 0.0L, kTolerance);
    CHECK_NEAR(table[6].phase_a, -1.0L, kTolerance);
    for (std::size_t i = 1; i < resolution / 2; ++i)
    {
        CHECK_NEAR(table[i].phase_a, -table[resolution - i].phase_a,
                   kTolerance);
    }
}

TEST(table_rejects_zero_resolution)
{
    bool threw = false;
    try
    {
        (void)svm::compute_table(0);
    }
    catch (const std::invalid_argument&)
    {
        threw = true;
    }
    CHECK(threw);
}

TEST(duty_to_u8_rounds_and_clamps)
{
    CHECK_EQ(svm::duty_to_u8(0.0L), static_cast<std::uint8_t>(0));
    CHECK_EQ(svm::duty_to_u8(1.0L), static_cast<std::uint8_t>(255));
    CHECK_EQ(svm::duty_to_u8(0.5L), static_cast<std::uint8_t>(128));
    CHECK_EQ(svm::duty_to_u8(0.25L), static_cast<std::uint8_t>(64));
    CHECK_EQ(svm::duty_to_u8(0.75L), static_cast<std::uint8_t>(191));
    CHECK_EQ(svm::duty_to_u8(-0.5L), static_cast<std::uint8_t>(0));
    CHECK_EQ(svm::duty_to_u8(1.5L), static_cast<std::uint8_t>(255));
    CHECK_EQ(svm::duty_to_u8(0.0001L), static_cast<std::uint8_t>(0));
    CHECK_EQ(svm::duty_to_u8(0.9999L), static_cast<std::uint8_t>(255));
}

TEST(csv_output_has_header_and_one_row_per_sample)
{
    const std::vector<Sample> table = svm::compute_table(4);
    std::ostringstream out;
    svm::write_csv(out, table);
    const std::vector<std::string> lines = split_lines(out.str());
    CHECK_EQ(lines.size(), table.size() + 1);
    CHECK_EQ(lines[0], std::string("angle,phase_a,phase_b,phase_c,v_min,v_max,"
                                   "center,pwm_min_shift,pwm_max_shift,"
                                   "pwm_centered"));
    for (const std::string& line : lines)
    {
        CHECK_EQ(count_fields(line), std::size_t{10});
    }
    CHECK(lines[1].rfind("0,", 0) == 0);
}

TEST(csv_values_match_samples)
{
    const std::vector<Sample> table = svm::compute_table(16);
    std::ostringstream out;
    svm::write_csv(out, table);
    const std::vector<std::string> lines = split_lines(out.str());
    const std::vector<long double> values = parse_csv_row(lines[3]);
    CHECK_EQ(values.size(), std::size_t{10});
    const Sample& sample = table[2];
    CHECK_NEAR(values[0], sample.angle_rad, 1e-9L);
    CHECK_NEAR(values[1], sample.phase_a, 1e-9L);
    CHECK_NEAR(values[2], sample.phase_b, 1e-9L);
    CHECK_NEAR(values[3], sample.phase_c, 1e-9L);
    CHECK_NEAR(values[4], sample.v_min, 1e-9L);
    CHECK_NEAR(values[5], sample.v_max, 1e-9L);
    CHECK_NEAR(values[6], sample.v_center, 1e-9L);
    CHECK_NEAR(values[7], sample.pwm_min_shift, 1e-9L);
    CHECK_NEAR(values[8], sample.pwm_max_shift, 1e-9L);
    CHECK_NEAR(values[9], sample.pwm_centered, 1e-9L);
}

TEST(csv_output_restores_stream_precision)
{
    std::ostringstream out;
    out.precision(3);
    svm::write_csv(out, svm::compute_table(2));
    CHECK_EQ(out.precision(), std::streamsize{3});
}

TEST(c_table_matches_duties)
{
    const std::vector<Sample> table = svm::compute_table(10);
    std::ostringstream out;
    svm::write_c_table(out, table, "my_table");
    const std::string text = out.str();
    CHECK(text.find("#include <stdint.h>") != std::string::npos);
    CHECK(text.find("const uint8_t my_table[10] = {") != std::string::npos);
    CHECK(text.find("};\n") != std::string::npos);
    CHECK(text.find(",\n};") == std::string::npos);
    const std::vector<int> values = parse_c_table_values(text);
    CHECK_EQ(values.size(), table.size());
    for (std::size_t i = 0; i < table.size(); ++i)
    {
        CHECK_EQ(values[i],
                 static_cast<int>(svm::duty_to_u8(table[i].pwm_min_shift)));
    }
}

TEST(c_table_handles_empty_table)
{
    std::ostringstream out;
    svm::write_c_table(out, std::vector<Sample>{}, "empty_map");
    CHECK(out.str().find("const uint8_t empty_map[1] = {0};") !=
          std::string::npos);
}

void expect_cli_error(std::initializer_list<const char*> args,
                      const char* description)
{
    std::vector<const char*> argv(args);
    bool threw = false;
    try
    {
        (void)svm::parse_args(static_cast<int>(argv.size()), argv.data());
    }
    catch (const std::invalid_argument&)
    {
        threw = true;
    }
    if (!threw)
    {
        report_failure(__FILE__, __LINE__,
                       std::string("expected invalid_argument for ") +
                           description);
    }
}

TEST(cli_defaults)
{
    const char* argv[] = {"svm-calculator"};
    const CliOptions options = svm::parse_args(1, argv);
    CHECK_EQ(options.resolution, std::size_t{256});
    CHECK_EQ(options.output_dir, std::string("."));
    CHECK_EQ(options.csv_file, std::string("result.csv"));
    CHECK_EQ(options.c_file, std::string("result0.c"));
    CHECK_EQ(options.symbol, std::string("svm_pwm0_map"));
    CHECK(!options.show_help);
    CHECK(!options.show_version);
}

TEST(cli_parses_long_and_short_options)
{
    const char* argv[] = {
        "svm-calculator",
        "--resolution=64",
        "-o", "out",
        "--csv-file", "samples.csv",
        "--c-file=table.c",
        "--symbol", "pwm_map",
    };
    constexpr int argc = static_cast<int>(sizeof(argv) / sizeof(argv[0]));
    const CliOptions options = svm::parse_args(argc, argv);
    CHECK_EQ(options.resolution, std::size_t{64});
    CHECK_EQ(options.output_dir, std::string("out"));
    CHECK_EQ(options.csv_file, std::string("samples.csv"));
    CHECK_EQ(options.c_file, std::string("table.c"));
    CHECK_EQ(options.symbol, std::string("pwm_map"));
}

TEST(cli_parses_short_resolution_option)
{
    const char* argv[] = {"svm-calculator", "-n", "128"};
    const CliOptions options = svm::parse_args(3, argv);
    CHECK_EQ(options.resolution, std::size_t{128});
}

TEST(cli_help_and_version_flags)
{
    const char* help_argv[] = {"svm-calculator", "--help"};
    CHECK(svm::parse_args(2, help_argv).show_help);
    const char* short_help_argv[] = {"svm-calculator", "-h"};
    CHECK(svm::parse_args(2, short_help_argv).show_help);
    const char* version_argv[] = {"svm-calculator", "--version"};
    CHECK(svm::parse_args(2, version_argv).show_version);
    const char* short_version_argv[] = {"svm-calculator", "-V"};
    CHECK(svm::parse_args(2, short_version_argv).show_version);
}

TEST(cli_rejects_invalid_arguments)
{
    expect_cli_error({"svm-calculator", "--bogus"}, "unknown option");
    expect_cli_error({"svm-calculator", "--resolution"},
                     "missing resolution value");
    expect_cli_error({"svm-calculator", "--resolution", "0"},
                     "zero resolution");
    expect_cli_error({"svm-calculator", "--resolution", "abc"},
                     "non-numeric resolution");
    expect_cli_error({"svm-calculator", "--resolution", "-4"},
                     "negative resolution");
    expect_cli_error({"svm-calculator", "--resolution", "99999999999999999999"},
                     "huge resolution");
    expect_cli_error({"svm-calculator", "--symbol", "1bad"},
                     "invalid C identifier");
    expect_cli_error({"svm-calculator", "--symbol", "bad-name"},
                     "invalid C identifier with dash");
    expect_cli_error({"svm-calculator", "--symbol", ""}, "empty symbol");
    expect_cli_error({"svm-calculator", "--csv-file", "same",
                      "--c-file", "same"},
                     "identical output files");
    expect_cli_error({"svm-calculator", "--csv-file", ""},
                     "empty csv file");
    expect_cli_error({"svm-calculator", "--help=1"}, "value for flag");
    expect_cli_error({"svm-calculator", "positional"},
                     "positional argument");
}

TEST(c_identifier_validation)
{
    CHECK(svm::is_valid_c_identifier("map"));
    CHECK(svm::is_valid_c_identifier("_map_1"));
    CHECK(!svm::is_valid_c_identifier(""));
    CHECK(!svm::is_valid_c_identifier("1map"));
    CHECK(!svm::is_valid_c_identifier("map-1"));
    CHECK(!svm::is_valid_c_identifier("map 1"));
}

TEST(help_and_version_text)
{
    CHECK_EQ(svm::version_string(), std::string("svm-calculator 1.0.0"));
    std::ostringstream out;
    svm::print_usage(out, "myprog");
    const std::string text = out.str();
    CHECK(text.find("Usage: myprog") != std::string::npos);
    CHECK(text.find("--resolution") != std::string::npos);
    CHECK(text.find("--symbol") != std::string::npos);
}

}  // namespace

int main()
{
    int failed_tests = 0;
    for (const TestCase& test : registry())
    {
        const int before = g_failures;
        try
        {
            test.function();
        }
        catch (const std::exception& error)
        {
            report_failure(__FILE__, __LINE__,
                           std::string(test.name) +
                               ": unexpected exception: " + error.what());
        }
        catch (...)
        {
            report_failure(__FILE__, __LINE__,
                           std::string(test.name) +
                               ": unexpected unknown exception");
        }
        const bool passed = (g_failures == before);
        if (!passed)
        {
            ++failed_tests;
        }
        std::cout << (passed ? "[  OK  ] " : "[ FAIL ] ") << test.name << '\n';
    }

    const int total = static_cast<int>(registry().size());
    if (failed_tests != 0)
    {
        std::cerr << failed_tests << " of " << total << " tests failed\n";
        return EXIT_FAILURE;
    }
    std::cout << "All " << total << " tests passed\n";
    return EXIT_SUCCESS;
}
