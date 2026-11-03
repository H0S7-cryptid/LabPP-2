#include "gcd.h"

namespace {
	std::uint64_t magnitude(long long value) {
		// Беззнаковое вычитание позволяет обработать даже минимальное long long.
		return value < 0 ? std::uint64_t(0) - static_cast<std::uint64_t>(value)
			: static_cast<std::uint64_t>(value);
	}
}

std::uint64_t gcd(long long a, long long b) {
	auto x = magnitude(a);
	auto y = magnitude(b);
	while (y != 0) {
		const auto remainder = x % y;
		x = y;
		y = remainder;
	}
	return x; // Для пары (0, 0) принимаем НОД равным 0.
}
