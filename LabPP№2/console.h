#pragma once

#include "types.h"

void initializeConsole();
void runMenu();
void printEvent(Clock::time_point started, std::size_t worker, const std::string& message);
