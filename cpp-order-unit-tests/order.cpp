#include "order.h"

namespace {

// Округлення відсоткової суми до найближчої копійки (половини вгору).
long long calculate_percent_amount(long long cents, int percent) {
    return (cents * percent + 50) / 100;
}

}  // namespace

Money apply_discount(const Money& original, int discountPercent) {
    if (discountPercent < 0 || discountPercent > 100) {
        throw std::invalid_argument("discountPercent must be between 0 and 100");
    }

    const long long discount = calculate_percent_amount(original.cents, discountPercent);
    return Money{original.cents - discount};
}

Money apply_vat(const Money& original, int vatPercent) {
    if (vatPercent < 0 || vatPercent > 100) {
        throw std::invalid_argument("vatPercent must be between 0 and 100");
    }

    const long long vat = calculate_percent_amount(original.cents, vatPercent);
    return Money{original.cents + vat};
}

void Order::add_item(const OrderItem& item) {
    if (item.quantity <= 0) {
        throw std::invalid_argument("quantity must be > 0");
    }

    items_.push_back(item);
}

std::size_t Order::items_count() const {
    return items_.size();
}

Money Order::subtotal() const {
    Money sum{0};

    for (const auto& item : items_) {
        sum += item.total();
    }

    return sum;
}

Money Order::total_with_discount(int discountPercent) const {
    return apply_discount(subtotal(), discountPercent);
}

Money Order::total_with_discount_and_vat(int discountPercent, int vatPercent) const {
    const Money discounted = total_with_discount(discountPercent);
    return apply_vat(discounted, vatPercent);
}

bool Order::is_valid() const {
    if (items_.empty()) {
        return false;
    }

    for (const auto& item : items_) {
        if (item.sku.empty() || item.quantity <= 0 || item.unitPrice.cents <= 0) {
            return false;
        }
    }

    return true;
}
