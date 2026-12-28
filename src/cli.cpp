#include "svm/cli.hpp"

#include <cctype>
#include <ostream>
#include <stdexcept>
#include <string_view>

namespace svm
{

namespace
{

constexpr std::size_t kMaxResolution = 10'000'000;

bool is_identifier_start(char ch) noexcept
{
    const unsigned char c = static_cast<unsigned char>(ch);
    return std::isalpha(c) != 0 || ch == '_';
}

bool is_identifier_continue(char ch) noexcept
{
    const unsigned char c = static_cast<unsigned char>(ch);
    return std::isalnum(c) != 0 || ch == '_';
}

std::size_t parse_resolution(std::string_view text)
{
    const std::string allowed =
        "resolution must be between 1 and " + std::to_string(kMaxResolution);
    if (text.empty())
    {
        throw std::invalid_argument(allowed);
    }

    std::size_t value = 0;
    for (const char ch : text)
    {
        if (ch < '0' || ch > '9')
        {
            throw std::invalid_argument("invalid resolution: '" +
                                        std::string(text) + "'");
        }
        const std::size_t digit = static_cast<std::size_t>(ch - '0');
        if (value > (kMaxResolution - digit) / 10)
        {
            throw std::invalid_argument(allowed);
        }
        value = value * 10 + digit;
    }
    if (value == 0)
    {
        throw std::invalid_argument(allowed);
    }
    return value;
}

}  // namespace

bool is_valid_c_identifier(const std::string& symbol) noexcept
{
    if (symbol.empty() || !is_identifier_start(symbol.front()))
    {
        return false;
    }
    for (std::size_t i = 1; i < symbol.size(); ++i)
    {
        if (!is_identifier_continue(symbol[i]))
        {
            return false;
        }
    }
    return true;
}

CliOptions parse_args(int argc, const char* const* argv)
{
    CliOptions options;

    for (int i = 1; i < argc; ++i)
    {
        const std::string_view arg =
            (argv[i] != nullptr) ? std::string_view(argv[i]) : std::string_view();
        if (arg.empty())
        {
            throw std::invalid_argument("empty argument");
        }

        std::string_view name = arg;
        std::string_view inline_value;
        bool has_inline_value = false;
        if (arg.size() > 2 && arg[0] == '-' && arg[1] == '-')
        {
            const std::size_t equals = arg.find('=');
            if (equals != std::string_view::npos)
            {
                name = arg.substr(0, equals);
                inline_value = arg.substr(equals + 1);
                has_inline_value = true;
            }
        }

        const auto take_value = [&](const char* option_name) -> std::string
        {
            if (has_inline_value)
            {
                return std::string(inline_value);
            }
            if (i + 1 >= argc || argv[i + 1] == nullptr)
            {
                throw std::invalid_argument(
                    std::string("missing value for ") + option_name);
            }
            return std::string(argv[++i]);
        };

        const auto reject_value = [&](const char* option_name)
        {
            if (has_inline_value)
            {
                throw std::invalid_argument(
                    std::string(option_name) + " does not take a value");
            }
        };

        if (name == "-h" || name == "--help")
        {
            reject_value("--help");
            options.show_help = true;
        }
        else if (name == "-V" || name == "--version")
        {
            reject_value("--version");
            options.show_version = true;
        }
        else if (name == "-n" || name == "--resolution")
        {
            options.resolution = parse_resolution(take_value("--resolution"));
        }
        else if (name == "-o" || name == "--output-dir")
        {
            options.output_dir = take_value("--output-dir");
        }
        else if (name == "--csv-file")
        {
            options.csv_file = take_value("--csv-file");
        }
        else if (name == "--c-file")
        {
            options.c_file = take_value("--c-file");
        }
        else if (name == "--symbol")
        {
            options.symbol = take_value("--symbol");
        }
        else
        {
            throw std::invalid_argument("unknown argument: '" +
                                        std::string(arg) + "'");
        }
    }

    if (!options.show_help && !options.show_version)
    {
        if (options.csv_file.empty())
        {
            throw std::invalid_argument("--csv-file must not be empty");
        }
        if (options.c_file.empty())
        {
            throw std::invalid_argument("--c-file must not be empty");
        }
        if (options.csv_file == options.c_file)
        {
            throw std::invalid_argument(
                "--csv-file and --c-file must be different");
        }
        if (!is_valid_c_identifier(options.symbol))
        {
            throw std::invalid_argument(
                "--symbol must be a valid C identifier: '" +
                options.symbol + "'");
        }
    }
    return options;
}

void print_usage(std::ostream& out, const char* program_name)
{
    const char* name = (program_name != nullptr && *program_name != '\0')
                           ? program_name
                           : "svm-calculator";
    out << "Usage: " << name << " [options]\n"
        << "\n"
        << "Generate space-vector-modulation (min-max injection) PWM lookup data.\n"
        << "\n"
        << "Options:\n"
        << "  -n, --resolution N     Number of samples over [0, 2*pi) (default: 256)\n"
        << "  -o, --output-dir DIR   Output directory (default: current directory)\n"
        << "      --csv-file NAME    CSV output file name (default: result.csv)\n"
        << "      --c-file NAME      C table output file name (default: result0.c)\n"
        << "      --symbol NAME      C identifier of the table (default: svm_pwm0_map)\n"
        << "  -V, --version          Print version and exit\n"
        << "  -h, --help             Show this help and exit\n";
}

std::string version_string()
{
    return std::string("svm-calculator ") + kVersion;
}

}  // namespace svm
