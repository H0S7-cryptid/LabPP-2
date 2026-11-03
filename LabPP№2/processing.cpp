#include "processing.h"
#include "console.h"
#include "file_io.h"
#include "gcd.h"

#include <atomic>
#include <exception>
#include <future>
#include <mutex>
#include <thread>

namespace {
	struct SharedState {
		Files& files;
		const Settings& settings;
		Clock::time_point started = Clock::now();
		std::mutex inputMutex{};
		std::mutex outputMutex{};
		std::mutex errorMutex{};
		std::atomic<bool> stopped{ false };
		std::exception_ptr workerError{};
	};

	bool takeTask(SharedState& state, std::size_t worker, Task& task) {
		printEvent(state.started, worker, "Ожидание доступа к входному файлу.");
		std::lock_guard<std::mutex> lock(state.inputMutex);
		if (state.stopped.load() || !readTask(state.files, task)) {
			return false;
		}
		printEvent(state.started, worker, "Чтение задачи из строки " + std::to_string(task.line) + '.');
		if (state.settings.scenario == 1) {
			// Медленное чтение занимает общий входной файл.
			std::this_thread::sleep_for(std::chrono::milliseconds(80));
		}
		return true;
	}

	void flushBuffer(SharedState& state, std::size_t worker, std::vector<Result>& buffer, Statistics& statistics) {
		if (buffer.empty() || state.stopped.load()) {
			return;
		}
		printEvent(state.started, worker, "Ожидание записи порции из "
			+ std::to_string(buffer.size()) + " результатов.");
		
		{
			std::lock_guard<std::mutex> lock(state.outputMutex);
			printEvent(state.started, worker, "Запись порции в общий файл.");
			if (state.settings.scenario == 3) {
				// Медленная запись занимает общий выходной файл.
				std::this_thread::sleep_for(std::chrono::milliseconds(80));
			}
			writeResults(state.files, buffer, worker);
			printEvent(state.started, worker, "Порция записана: " + std::to_string(buffer.size()) + '.');
		}
		
		++statistics.batches;
		buffer.clear();
	}

	void runWorker(SharedState& state, std::size_t index, Statistics& statistics) {
		const auto worker = index + 1;
		try {
			std::vector<Result> buffer;
			buffer.reserve(state.settings.batchSize);
			Task task{};
			while (!state.stopped.load() && takeTask(state, worker, task)) {
				printEvent(state.started, worker, "Вычисление НОД для строки " + std::to_string(task.line) + '.');
				if (state.settings.scenario == 2 && index == 0) {
					// Задержка первого исполнителя не блокирует чтение и запись остальных.
					std::this_thread::sleep_for(std::chrono::milliseconds(200));
				}
				const auto value = gcd(task.a, task.b);
				buffer.push_back({ task, value });
				++statistics.tasks;
				printEvent(state.started, worker, "Строка " + std::to_string(task.line)
					+ ": НОД(" + std::to_string(task.a) + ", " + std::to_string(task.b)
					+ ") = " + std::to_string(value));
				if (buffer.size() == state.settings.batchSize) {
					flushBuffer(state, worker, buffer, statistics);
				}
			}
			// После конца файла записывается и неполная последняя порция.
			flushBuffer(state, worker, buffer, statistics);
			printEvent(state.started, worker, "Работа завершена.");
		}
		catch (...) {
			state.stopped.store(true);
			std::lock_guard<std::mutex> lock(state.errorMutex);
			if (!state.workerError) {
				state.workerError = std::current_exception();
			}
		}
	}

	void runWorkers(SharedState& state, std::vector<Statistics>& statistics) {
		std::vector<std::jthread> workers;
		std::promise<void> startSignal;
		const auto ready = startSignal.get_future().share();
		try {
			for (std::size_t index = 0; index < statistics.size(); ++index) {
				workers.emplace_back([&, index, ready] {
					ready.wait();
					runWorker(state, index, statistics[index]);
				});
			}
		}
		catch (...) {
			state.stopped.store(true);
			startSignal.set_value();
			// Деструкторы jthread дождутся уже созданных потоков.
			throw;
		}
		startSignal.set_value();
		for (auto& worker : workers) {
			worker.join();
		}
		if (state.workerError) {
			std::rethrow_exception(state.workerError);
		}
	}
}

RunSummary calculate(const Settings& settings) {
	auto files = openFiles(settings);
	SharedState state{ files, settings };
	RunSummary summary;
	summary.statistics.resize(settings.threadCount);
	// Главный поток только запускает исполнителей и ожидает их завершения.
	runWorkers(state, summary.statistics);
	closeOutput(files);
	summary.elapsedMs = std::chrono::duration_cast<std::chrono::milliseconds>(
		Clock::now() - state.started).count();
	return summary;
}
