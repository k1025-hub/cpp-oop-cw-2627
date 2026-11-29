#include "warehouse/domain.hpp"

#include <cctype>
#include <stdexcept>

namespace warehouse {
namespace {

bool has_valid_id(const std::string& value) {
    if (value.empty()) {
        return false;
    }
    return !std::isspace(static_cast<unsigned char>(value.front())) &&
           !std::isspace(static_cast<unsigned char>(value.back()));
}

bool has_valid_order(const Order& order) {
    return has_valid_id(order.id) && has_valid_id(order.sku) &&
           order.quantity > 0;
}

}  // namespace

void Inventory::add_station(const std::string& station_id, int stock) {
    if (!has_valid_id(station_id) || stock < 0) {
        throw std::invalid_argument("station id and stock must be valid");
    }
    if (stations_.find(station_id) != stations_.end()) {
        throw std::invalid_argument("duplicate station id");
    }
    stations_.emplace(station_id,
                      PickStation{station_id, stock, RobotState::idle, ""});
}

std::optional<PickStation> Inventory::station(
    const std::string& station_id) const {
    const auto found = stations_.find(station_id);
    if (found == stations_.end()) {
        return std::nullopt;
    }
    return found->second;
}

std::vector<PickStation> Inventory::stations() const {
    std::vector<PickStation> result;
    result.reserve(stations_.size());
    for (const auto& item : stations_) {
        result.push_back(item.second);
    }
    return result;
}

std::vector<PickStation> Inventory::available_for(const Order& order) const {
    std::vector<PickStation> candidates;
    if (!has_valid_order(order)) {
        return candidates;
    }
    for (const auto& item : stations_) {
        const PickStation& station = item.second;
        if (station.robot_state == RobotState::idle &&
            station.stock >= order.quantity) {
            candidates.push_back(station);
        }
    }
    return candidates;
}

bool Inventory::reserve(const Order& order, const std::string& station_id) {
    if (!has_valid_order(order) || !has_valid_id(station_id)) {
        return false;
    }
    const auto found = stations_.find(station_id);
    if (found == stations_.end()) {
        return false;
    }

    PickStation& station = found->second;
    if (station.robot_state != RobotState::idle ||
        station.stock < order.quantity) {
        return false;
    }

    station.stock -= order.quantity;
    station.robot_state = RobotState::busy;
    station.current_order_id = order.id;
    return true;
}

bool Inventory::finish(const std::string& station_id,
                       const std::string& order_id) {
    if (!has_valid_id(station_id) || !has_valid_id(order_id)) {
        return false;
    }
    const auto found = stations_.find(station_id);
    if (found == stations_.end()) {
        return false;
    }

    PickStation& station = found->second;
    if (station.robot_state != RobotState::busy ||
        station.current_order_id != order_id) {
        return false;
    }

    station.robot_state = RobotState::idle;
    station.current_order_id.clear();
    return true;
}

}  // namespace warehouse
