#include "svm/cli.hpp"
#include "svm/svm.hpp"

#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace
{

std::string program_name(int argc, char** argv)
{
    if (argc > 0 && argv[0] != nullptr && *argv[0] != '\0')
    {
        const std::filesystem::path path(argv[0]);
        const std::string name = path.filename().string();
        if (!name.empty())
        {
            return name;
        }
    }
    return "svm-calculator";
}

template <typename Writer>
void write_output_file(const std::filesystem::path& path, Writer&& writer)
{
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out)
    {
        throw std::runtime_error("cannot open output file: " + path.string());
    }
    writer(out);
    out.close();
    if (!out)
    {
        throw std::runtime_error("failed to write output file: " +
                                 path.string());
    }
}

std::filesystem::path join_output_path(const std::filesystem::path& dir,
                                       const std::string& file_name)
{
    if (dir.empty() || dir == ".")
    {
        return std::filesystem::path(file_name);
    }
    return dir / file_name;
}

}  // namespace

int main(int argc, char** argv)
{
    using namespace svm;

    const std::string prog = program_name(argc, argv);

    CliOptions options;
    try
    {
        options = parse_args(argc, argv);
    }
    catch (const std::exception& error)
    {
        std::cerr << "error: " << error.what() << "\n\n";
        print_usage(std::cerr, prog.c_str());
        return 2;
    }

    if (options.show_help)
    {
        print_usage(std::cout, prog.c_str());
        return 0;
    }
    if (options.show_version)
    {
        std::cout << version_string() << '\n';
        return 0;
    }

    try
    {
        const std::filesystem::path output_dir(options.output_dir);
        if (!output_dir.empty() && output_dir != ".")
        {
            std::filesystem::create_directories(output_dir);
        }

        const std::filesystem::path csv_path =
            join_output_path(output_dir, options.csv_file);
        const std::filesystem::path c_path =
            join_output_path(output_dir, options.c_file);
        const std::vector<Sample> table = compute_table(options.resolution);

        write_output_file(csv_path,
                          [&](std::ostream& out) { write_csv(out, table); });
        write_output_file(c_path,
                          [&](std::ostream& out)
                          { write_c_table(out, table, options.symbol); });

        std::cout << "Generated " << table.size()
                  << " samples (maxAmplitude=" << max_amplitude() << ")\n"
                  << "  CSV: " << csv_path.string() << '\n'
                  << "  C:   " << c_path.string() << '\n';
    }
    catch (const std::exception& error)
    {
        std::cerr << "error: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
