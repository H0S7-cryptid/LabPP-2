#include "console.h"
#include "processing.h"

#include <exception>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <sstream>

#ifdef _WIN32
#include <windows.h>
#endif

namespace {
	bool readText(const std::string& prompt, std::string& value) {
		std::cout << prompt << " [" << value << "]: ";
		std::string line;
		if (!std::getline(std::cin, line)) {
			return false;
		}
		if (!line.empty()) {
			value = line;
		}
		return true;
	}

	bool readNumber(const std::string& prompt, std::size_t minimum,
		std::size_t maximum, std::size_t& value) {
		while (true) {
			std::cout << prompt << " [" << value << "]: ";
			std::string line;
			if (!std::getline(std::cin, line)) {
				return false;
			}
			if (line.empty()) {
				return true;
			}
			std::size_t number = 0;
			std::istringstream input(line);
			if (line.find_first_not_of("0123456789") == std::string::npos
				&& (input >> number) && number >= minimum && number <= maximum) {
				value = number;
				return true;
			}
			std::cout << "Введите целое число от " << minimum << " до " << maximum << ".\n";
		}
	}

	bool readSettings(Settings& settings) {
		std::cout << "\nПараметры расчёта\n"
			<< "Enter сохраняет значение в скобках. Пути с пробелами вводите без кавычек.\n"
			<< "Входной файл: два целых числа в каждой строке.\n"
			<< "Внимание: выбранный выходной файл будет перезаписан.\n";
		if (!readText("Входной файл", settings.inputPath)
			|| !readText("Выходной файл", settings.outputPath)
			|| !readNumber("Количество потоков (1–64)", 1, 64, settings.threadCount)
			|| !readNumber("Размер порции (1–10000)", 1, 10000, settings.batchSize)) {
			return false;
		}
		std::cout << "\nРежим моделирования:\n"
			<< "  0 — без задержек;\n"
			<< "  1 — медленное чтение: 80 мс на задачу;\n"
			<< "  2 — медленный первый поток: 200 мс на вычисление;\n"
			<< "  3 — медленная запись: 150 мс на порцию.\n";
		auto scenario = static_cast<std::size_t>(settings.scenario);
		if (!readNumber("Режим (0–3)", 0, 3, scenario)) {
			return false;
		}
		settings.scenario = static_cast<int>(scenario);
		return true;
	}

	void printSummary(const Settings& settings, const RunSummary& summary) {
		std::cout << "\n================ Итоги расчёта ================\n"
			<< "  Поток |      Задач |     Порций\n"
			<< "--------+------------+-----------\n";
		std::size_t total = 0;
		for (std::size_t index = 0; index < summary.statistics.size(); ++index) {
			const auto& statistics = summary.statistics[index];
			total += statistics.tasks;
			std::cout << std::setw(7) << index + 1 << " | " << std::setw(10) << statistics.tasks
				<< " | " << std::setw(10) << statistics.batches << '\n';
		}
		std::cout << "Всего решено задач: " << total << '\n'
			<< "Время выполнения: " << summary.elapsedMs << " мс\n"
			<< "Результаты сохранены: " << settings.outputPath << '\n'
			<< "Столбцы файла: строка входа, a, b, НОД, номер потока.\n"
			<< "Порядок результатов зависит от скорости работы потоков.\n";
	}
}

void initializeConsole() {
#ifdef _WIN32
	SetConsoleCP(CP_UTF8);
	SetConsoleOutputCP(CP_UTF8);
#endif
}

void printEvent(Clock::time_point started, std::size_t worker, const std::string& message) {
	static std::mutex logMutex;
	std::lock_guard<std::mutex> lock(logMutex);
	const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
		Clock::now() - started).count();
	std::cout << '[' << std::setw(6) << elapsed << " мс] Поток " << std::setw(2)
		<< worker << " | " << message << '\n';
}

void runMenu() {
	Settings settings;
	std::cout << "Вычисление НОД — модель равноправных потоков\n";
	while (true) {
		std::cout << "\n<- Главное меню ->\n"
			<< "  1 — выбрать файлы и выполнить расчёт\n"
			<< "  0 — выход\n"
			<< "Ваш выбор: ";
		std::string choice;
		if (!std::getline(std::cin, choice) || choice == "0") {
			std::cout << "Работа программы завершена.\n";
			return;
		}
		if (choice != "1") {
			std::cout << "Выберите пункт 0 или 1.\n";
			continue;
		}
		if (!readSettings(settings)) {
			std::cout << "Ввод завершён. Работа программы завершена.\n";
			return;
		}
		try {
			std::cout << "\n<- Ход вычислений ->\n"
				<< "Входной файл: " << settings.inputPath << '\n'
				<< "Выходной файл: " << settings.outputPath << '\n'
				<< "Потоков: " << settings.threadCount << "; размер порции: " << settings.batchSize
				<< "; режим: " << settings.scenario << "\n\n";
			const auto summary = calculate(settings);
			printSummary(settings, summary);
		}
		catch (const std::exception& error) {
			std::cout << "\nОшибка: " << error.what()
				<< "\nРасчёт не завершён. Если выходной файл уже создан, результаты могут быть неполными.\n";
		}
	}
}
