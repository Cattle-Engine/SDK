#include <nlohmann/json.hpp>

#include <filesystem>
#include <iostream>
#include <format>
#include <fstream>
#include <cstdint>

#include "ce_common/tdf.hpp"

using json = nlohmann::json;
using tdf = CE::TDF;
namespace fs = std::filesystem;

void PrintHelp() {
    using std::cout;

    cout << "CE JSON To TDF\n\n";
    cout << "Usage:\n";
    cout << "   ce_json_to_tdf <source.json> <output.tdf>";
}

tdf JsonToTdf(const json& value) {
    if (value.is_null()) {
        return nullptr;
    }

    if (value.is_boolean()) {
        return value.get<bool>();
    }

    if (value.is_number_unsigned()) {
        const uint64_t n = value.get<uint64_t>();

        if (n <= UINT32_MAX) {
            return static_cast<uint32_t>(n);
        }

        return n;
    }

    if (value.is_number_integer()) {
        const int64_t n = value.get<int64_t>();

        if (n >= INT32_MIN && n <= INT32_MAX) {
            return static_cast<int32_t>(n);
        }

        return n;
    }

    if (value.is_number_float()) {
        return value.get<double>();
    }

    if (value.is_string()) {
        return value.get<std::string>();
    }

    if (value.is_object()) {
        tdf result = tdf::MakeObject();

        for (auto it = value.begin(); it != value.end(); ++it) {
            result[it.key()] = JsonToTdf(it.value());
        }

        return result;
    }

    if (value.is_array()) {
        tdf result = tdf::MakeArray();

        for (const auto& element : value) {
            result.PushBack(JsonToTdf(element));
        }

        return result;
    }

    throw tdf::Error("Unsupported JSON value.");
}

int main(const int argc, const char** argv) {
    if (argc > 3) {
        PrintHelp();
        std::cerr << "Too many arguments.\n";
        return 1;
    }

    if (argc < 3) {
        PrintHelp();
        std::cerr << "Not enough arguments.\n";
        return 1;
    }
    
    if (!fs::exists(argv[1])) {
        std::cerr << std::format("Path '{}' does not exist.\n", argv[1]);
        return 2;
    }

    const fs::path output_path = argv[2];
    const fs::path parent = output_path.parent_path();

    if (!parent.empty() && !fs::exists(parent)) {
        std::cerr << std::format(
            "Output directory '{}' does not exist.\n",
            parent.string()
        );
        return 2;
    }

    if (!parent.empty() && !fs::is_directory(parent)) {
        std::cerr << std::format(
            "Output parent '{}' is not a directory.\n",
            parent.string()
        );
        return 2;
    }

    try {
        std::ifstream input(argv[1]);

        if (!input) {
            std::cerr << std::format(
                "Failed to open input file '{}'.\n", argv[1]
            );
            return 2;
        }

        json source;

        try {
            input >> source;
        } catch (const json::exception& e) {
            std::cerr << std::format(
                "JSON parsing failed: {}\n", e.what()
            );
            return 3;
        }

        tdf result = JsonToTdf(source);
        result.Save(output_path);

        std::cout << std::format(
            "Successfully converted '{}' to '{}'.\n",
            argv[1], argv[2]
        );
    }
    catch (const std::exception& e) {
        std::cerr << std::format("Conversion failed: {}\n", e.what());
        return 4;
    }

    return 0;
}