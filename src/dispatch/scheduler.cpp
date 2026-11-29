#include "dispatch/scheduler.hpp"

#include <cctype>
#include <stdexcept>

namespace dispatch {
namespace {

bool has_valid_id(const std::string& value) {
    return !value.empty() &&
           !std::isspace(static_cast<unsigned char>(value.front())) &&
           !std::isspace(static_cast<unsigned char>(value.back()));
}

bool has_valid_order(const warehouse::Order& order) {
    return has_valid_id(order.id) && has_valid_id(order.sku) &&
           order.quantity > 0;
}

DispatchDecision rejected(const warehouse::Order& order,
                          const std::string& reason) {
    return {false, order.id, "", reason};
}

}  // namespace

Scheduler::Scheduler(warehouse::Inventory& inventory,
                     std::unique_ptr<DispatchPolicy> policy,
                     audit::Trace& trace)
    : inventory_(inventory), policy_(std::move(policy)), trace_(trace) {
    if (!policy_) {
        throw std::invalid_argument("dispatch policy cannot be null");
    }
}

DispatchDecision Scheduler::submit(const warehouse::Order& order) {
    if (!has_valid_order(order)) {
        return rejected(order, "invalid order");
    }

    const auto candidates = inventory_.available_for(order);
    if (candidates.empty()) {
        return rejected(order, "no available station");
    }

    const auto station_id = policy_->select(order, candidates);
    if (!station_id.has_value()) {
        return rejected(order, "policy selected no station");
    }
    if (!inventory_.reserve(order, *station_id)) {
        return rejected(order, "reservation failed");
    }

    trace_.append("DISPATCH " + order.id + " " + *station_id);
    return {true, order.id, *station_id, "accepted"};
}

std::vector<DispatchDecision> Scheduler::submit_all(
    const std::vector<warehouse::Order>& orders) {
    std::vector<DispatchDecision> decisions;
    decisions.reserve(orders.size());
    for (const auto& order : orders) {
        decisions.push_back(submit(order));
    }
    return decisions;
}

bool Scheduler::complete(const std::string& station_id,
                         const std::string& order_id,
                         std::string& failure_reason) {
    if (!has_valid_id(station_id) || !has_valid_id(order_id)) {
        failure_reason = "invalid station or order id";
        return false;
    }
    if (!inventory_.finish(station_id, order_id)) {
        failure_reason = "station is not handling this order";
        return false;
    }

    failure_reason.clear();
    trace_.append("COMPLETE " + order_id + " " + station_id);
    return true;
}

const warehouse::Inventory& Scheduler::inventory() const { return inventory_; }

const audit::Trace& Scheduler::trace() const { return trace_; }

}  // namespace dispatch
