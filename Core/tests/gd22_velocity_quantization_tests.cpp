#include "Gd22VelocityQuantization.h"

#include <cmath>
#include <iostream>

int main() {
    using falkana::gameplay::Gd22VelocityQuantization;
    const auto near = [](double a, double b) {
        return std::abs(a - b) < 1e-12;
    };

    if (!near(Gd22VelocityQuantization::apply(1.23456), 1.235)) return 1;
    if (!near(Gd22VelocityQuantization::apply(-1.23456), -1.235)) return 2;
    if (!near(Gd22VelocityQuantization::apply(2.0), 2.0)) return 3;
    if (!near(Gd22VelocityQuantization::apply(-2.0), -2.0)) return 4;

    // FRINTA rounds exact halfway cases away from zero.
    if (!near(Gd22VelocityQuantization::apply(0.0005), 0.001)) return 5;
    if (!near(Gd22VelocityQuantization::apply(-0.0005), -0.001)) return 6;
    if (!near(Gd22VelocityQuantization::apply(3.9996), 4.0)) return 7;
    if (!near(Gd22VelocityQuantization::apply(-3.9996), -4.0)) return 8;
    return 0;
}
