#pragma once

#include <string>
#include <vector>

struct DxcProducer;

std::vector<std::string> BuildDxcArguments(const DxcProducer& producer, bool bPreprocess);
