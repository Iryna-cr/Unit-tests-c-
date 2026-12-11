#include "order.h"

#include <functional>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

struct TestCase {
    std::string name;
    std::function<void()> run;
};

int passed = 0;
int failed = 0;

void expect_true(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

void expect_equal(long long actual, long long expected, const std::string& message) {
    if (actual != expected) {
        throw std::runtime_error(
            message + " (очікувалось: " + std::to_string(expected) +
            ", отримано: " + std::to_string(actual) + ")"
        );
    }
}

template <typename Exception, typename Function>
void expect_throws(Function function, const std::string& message) {
    try {
        function();
    } catch (const Exception&) {
        return;
    } catch (...) {
        throw std::runtime_error(message + ": виник неправильний тип винятку");
    }

    throw std::runtime_error(message + ": виняток не виник");
}

OrderItem make_item(const std::string& sku, long long unitPriceCents, int quantity) {
    return OrderItem{sku, Money{unitPriceCents}, quantity};
}

void test_money_creation_positive() {
    const Money money{1250};
    expect_equal(money.cents, 1250, "Money має зберігати суму в копійках");
}

void test_money_creation_negative_throws() {
    expect_throws<std::invalid_argument>(
        [] { Money money{-1}; },
        "Від'ємна сума Money повинна викликати invalid_argument"
    );
}

void test_money_addition_operator() {
    const Money result = Money{250} + Money{375};
    expect_equal(result.cents, 625, "Оператор + повинен додавати копійки");
}

void test_money_plus_equals_operator() {
    Money amount{250};
    Money& returned = (amount += Money{375});

    expect_equal(amount.cents, 625, "Оператор += повинен змінювати поточну суму");
    expect_true(&returned == &amount, "Оператор += має повертати посилання на поточний об'єкт");
}

void test_money_equality() {
    expect_true(Money{500} == Money{500}, "Однакові суми мають бути рівними");
    expect_true(!(Money{500} == Money{501}), "Різні суми не мають бути рівними");
}

void test_discount_zero_percent() {
    expect_equal(apply_discount(Money{999}, 0).cents, 999, "Знижка 0% не повинна змінювати суму");
}

void test_discount_hundred_percent() {
    expect_equal(apply_discount(Money{999}, 100).cents, 0, "Знижка 100% повинна давати 0");
}

void test_discount_invalid_percent_throws() {
    expect_throws<std::invalid_argument>(
        [] { apply_discount(Money{1000}, -1); },
        "Знижка менше 0% має бути відхилена"
    );
    expect_throws<std::invalid_argument>(
        [] { apply_discount(Money{1000}, 101); },
        "Знижка більше 100% має бути відхилена"
    );
}

void test_discount_rounding_non_multiple_of_100() {
    // 10% від 999 коп. = 99,9 коп.; округлюємо знижку до 100 коп.
    expect_equal(
        apply_discount(Money{999}, 10).cents,
        899,
        "Знижка має округлюватися до найближчої копійки"
    );
}

void test_vat_zero_percent() {
    expect_equal(apply_vat(Money{999}, 0).cents, 999, "ПДВ 0% не повинен змінювати суму");
}

void test_vat_twenty_percent() {
    expect_equal(apply_vat(Money{10000}, 20).cents, 12000, "ПДВ 20% має додавати 20%");
}

void test_vat_invalid_percent_throws() {
    expect_throws<std::invalid_argument>(
        [] { apply_vat(Money{1000}, -1); },
        "ПДВ менше 0% має бути відхилений"
    );
    expect_throws<std::invalid_argument>(
        [] { apply_vat(Money{1000}, 101); },
        "ПДВ більше 100% має бути відхилений"
    );
}

void test_vat_rounding_non_multiple_of_100() {
    // 20% від 999 коп. = 199,8 коп.; округлюємо ПДВ до 200 коп.
    expect_equal(
        apply_vat(Money{999}, 20).cents,
        1199,
        "ПДВ має округлюватися до найближчої копійки"
    );
}

void test_order_add_valid_item() {
    Order order;
    order.add_item(make_item("SKU-1", 1000, 2));

    expect_equal(static_cast<long long>(order.items_count()), 1, "Кількість позицій має зрости");
    expect_equal(order.subtotal().cents, 2000, "Вартість доданого товару має враховувати кількість");
}

void test_order_add_zero_quantity_throws() {
    Order order;

    expect_throws<std::invalid_argument>(
        [&order] { order.add_item(make_item("SKU-1", 1000, 0)); },
        "Кількість 0 повинна викликати invalid_argument"
    );
    expect_equal(static_cast<long long>(order.items_count()), 0, "Некоректний товар не має додаватися");
}

void test_order_subtotal_multiple_items() {
    Order order;
    order.add_item(make_item("SKU-1", 1000, 2));
    order.add_item(make_item("SKU-2", 250, 4));
    order.add_item(make_item("SKU-3", 500, 1));

    // 2*1000 + 4*250 + 1*500 = 3500 коп.
    expect_equal(order.subtotal().cents, 3500, "Subtotal має підсумувати всі позиції");
}

void test_order_discount_different_percentages() {
    Order order;
    order.add_item(make_item("SKU-1", 10000, 1));

    expect_equal(order.total_with_discount(0).cents, 10000, "Знижка 0%");
    expect_equal(order.total_with_discount(10).cents, 9000, "Знижка 10%");
    expect_equal(order.total_with_discount(50).cents, 5000, "Знижка 50%");
    expect_equal(order.total_with_discount(100).cents, 0, "Знижка 100%");
}

void test_order_discount_and_vat_composition() {
    Order order;
    order.add_item(make_item("SKU-1", 10000, 1));

    // Спочатку 10% знижки: 9000 коп.; потім 20% ПДВ: 10800 коп.
    expect_equal(
        order.total_with_discount_and_vat(10, 20).cents,
        10800,
        "Знижка має застосовуватися перед ПДВ"
    );
}

void test_order_empty_is_invalid() {
    const Order order;
    expect_true(!order.is_valid(), "Порожнє замовлення має бути невалідним");
}

void test_order_item_without_sku_is_invalid() {
    Order order;
    order.add_item(make_item("", 1000, 1));

    expect_true(!order.is_valid(), "Позиція без SKU має робити замовлення невалідним");
}

void test_order_item_with_zero_price_is_invalid() {
    Order order;
    order.add_item(make_item("SKU-1", 0, 1));

    expect_true(!order.is_valid(), "Позиція з нульовою ціною має робити замовлення невалідним");
}

void test_order_valid_items_are_valid() {
    Order order;
    order.add_item(make_item("SKU-1", 1000, 2));
    order.add_item(make_item("SKU-2", 500, 1));

    expect_true(order.is_valid(), "Замовлення з коректними позиціями має бути валідним");
}

}  // namespace

int main() {
    const std::vector<TestCase> tests = {
        {"Money: створення з додатним значенням", test_money_creation_positive},
        {"Money: від'ємне значення викликає виняток", test_money_creation_negative_throws},
        {"Money: оператор +", test_money_addition_operator},
        {"Money: оператор +=", test_money_plus_equals_operator},
        {"Money: рівність", test_money_equality},
        {"Знижка: 0%", test_discount_zero_percent},
        {"Знижка: 100%", test_discount_hundred_percent},
        {"Знижка: невалідні відсотки", test_discount_invalid_percent_throws},
        {"Знижка: округлення 999 коп. з 10%", test_discount_rounding_non_multiple_of_100},
        {"ПДВ: 0%", test_vat_zero_percent},
        {"ПДВ: 20%", test_vat_twenty_percent},
        {"ПДВ: невалідні відсотки", test_vat_invalid_percent_throws},
        {"ПДВ: округлення 999 коп. з 20%", test_vat_rounding_non_multiple_of_100},
        {"Order: додавання валідного товару", test_order_add_valid_item},
        {"Order: кількість 0 викликає виняток", test_order_add_zero_quantity_throws},
        {"Order: subtotal кількох позицій", test_order_subtotal_multiple_items},
        {"Order: різні відсотки знижки", test_order_discount_different_percentages},
        {"Order: знижка та ПДВ разом", test_order_discount_and_vat_composition},
        {"Order: порожнє замовлення невалідне", test_order_empty_is_invalid},
        {"Order: позиція без SKU невалідна", test_order_item_without_sku_is_invalid},
        {"Order: нульова ціна невалідна", test_order_item_with_zero_price_is_invalid},
        {"Order: коректні позиції валідні", test_order_valid_items_are_valid},
    };

    for (const auto& test : tests) {
        try {
            test.run();
            ++passed;
            std::cout << "[PASS] " << test.name << '\n';
        } catch (const std::exception& error) {
            ++failed;
            std::cerr << "[FAIL] " << test.name << ": " << error.what() << '\n';
        }
    }

    std::cout << "\nРезультат: " << passed << " успішно, "
              << failed << " з помилками, всього " << tests.size() << ".\n";

    return failed == 0 ? 0 : 1;
}
