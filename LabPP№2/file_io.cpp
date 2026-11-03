#include "file_io.h"

#include <filesystem>
#include <sstream>
#include <stdexcept>

Files openFiles(const Settings& settings) {
	// Пути из меню вводятся в UTF-8, в том числе с русскими буквами.
	const std::filesystem::path inputPath(std::u8string(settings.inputPath.begin(), settings.inputPath.end()));
	const std::filesystem::path outputPath(std::u8string(settings.outputPath.begin(), settings.outputPath.end()));
	std::error_code pathError;
	if (std::filesystem::equivalent(inputPath, outputPath, pathError)
		|| std::filesystem::weakly_canonical(inputPath)
		== std::filesystem::weakly_canonical(outputPath)) {
		throw std::runtime_error("Входной и выходной файлы должны отличаться.");
	}

	Files files;
	files.input.open(inputPath);
	if (!files.input) {
		throw std::runtime_error("Не удалось открыть входной файл: " + settings.inputPath);
	}
	files.output.open(outputPath, std::ios::trunc);
	if (!files.output) {
		throw std::runtime_error("Не удалось открыть выходной файл: " + settings.outputPath);
	}
	files.output.exceptions(std::ios::badbit | std::ios::failbit);
	try {
		files.output << "input_line a b gcd worker\n";
	}
	catch (const std::ios_base::failure&) {
		throw std::runtime_error("Не удалось записать заголовок выходного файла.");
	}
	return files;
}

bool readTask(Files& files, Task& task) {
	std::string line;
	while (std::getline(files.input, line)) {
		++files.lineNumber;
		if (line.find_first_not_of(" \t\r") == std::string::npos) {
			continue;
		}
		std::istringstream values(line);
		std::string extra;
		if (!(values >> task.a >> task.b) || (values >> extra)) {
			throw std::runtime_error("В строке " + std::to_string(files.lineNumber)
				+ " входного файла ожидаются два целых числа в диапазоне long long.");
		}
		task.line = files.lineNumber;
		return true;
	}
	if (files.input.bad() || (files.input.fail() && !files.input.eof())) {
		throw std::runtime_error("Ошибка чтения входного файла.");
	}
	return false;
}

void writeResults(Files& files, const std::vector<Result>& buffer, std::size_t worker) {
	std::ostringstream batch;
	for (const auto& result : buffer) {
		batch << result.task.line << ' ' << result.task.a << ' ' << result.task.b
			<< ' ' << result.gcd << ' ' << worker << '\n';
	}
	const auto text = batch.str();
	try {
		// Вся порция передаётся файлу одним вызовом записи.
		files.output.write(text.data(), static_cast<std::streamsize>(text.size()));
		files.output.flush();
	}
	catch (const std::ios_base::failure&) {
		throw std::runtime_error("Ошибка записи результатов в выходной файл.");
	}
}

void closeOutput(Files& files) {
	try {
		files.output.close();
	}
	catch (const std::ios_base::failure&) {
		throw std::runtime_error("Ошибка закрытия выходного файла.");
	}
}
