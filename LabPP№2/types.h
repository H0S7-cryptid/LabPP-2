#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

using Clock = std::chrono::steady_clock;

struct Settings {
	std::string inputPath = "input.txt";
	std::string outputPath = "output.txt";
	std::size_t threadCount = 4;
	std::size_t batchSize = 3;
	int scenario = 0;
};

struct Task {
	std::size_t line;
	long long a;
	long long b;
};

struct Result {
	Task task;
	std::uint64_t gcd;
};

struct Statistics {
	std::size_t tasks = 0;
	std::size_t batches = 0;
};

struct RunSummary {
	std::vector<Statistics> statistics;
	long long elapsedMs = 0;
};
