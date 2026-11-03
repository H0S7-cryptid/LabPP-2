#pragma once

#include "types.h"
#include <fstream>

struct Files {
	std::ifstream input;
	std::ofstream output;
	std::size_t lineNumber = 0;
};

Files openFiles(const Settings& settings);

// При работе из нескольких потоков вызывающая сторона защищает чтение и запись.
bool readTask(Files& files, Task& task);
void writeResults(Files& files, const std::vector<Result>& buffer, std::size_t worker);
void closeOutput(Files& files);
