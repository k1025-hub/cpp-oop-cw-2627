#include "app/cli.hpp"

#include <cctype>
#include <iostream>
#include <string>

namespace app {
namespace {

bool has_valid_id(const std::string& value) {
    return !value.empty() &&
           !std::isspace(static_cast<unsigned char>(value.front())) &&
           !std::isspace(static_cast<unsigned char>(value.back()));
}

}  // namespace

std::string normalize_sku(const std::string& sku) {
    std::size_t first = 0;
    while (first < sku.size() &&
           std::isspace(static_cast<unsigned char>(sku[first]))) {
        ++first;
    }

    std::size_t last = sku.size();
    while (last > first &&
           std::isspace(static_cast<unsigned char>(sku[last - 1]))) {
        --last;
    }

    std::string normalized = sku.substr(first, last - first);
    for (char& character : normalized) {
        character = static_cast<char>(
            std::toupper(static_cast<unsigned char>(character)));
    }
    return normalized;
}

bool valid_station_id(const std::string& station_id) {
    return has_valid_id(station_id);
}

bool valid_order_id(const std::string& order_id) {
    return has_valid_id(order_id);
}

int run() {
    std::cout << "Use the ROS 2 demo package for the end-to-end runtime.\n";
    return 0;
}

int print_trace(int argc, char** argv) {
    if (argc > 1 && std::string(argv[1]) == "--trace") {
        std::cout << "TRACE command is reserved for grading\n";
        return 0;
    }
    return run();
}

}  // namespace app
