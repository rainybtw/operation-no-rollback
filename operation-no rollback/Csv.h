#pragma once

#include <filesystem>
#include <string>
#include <vector>

using CsvRow = std::vector<std::string>;

// Reads a comma separated file into rows, skipping the header line.
// Returns false if the file cannot be opened.
bool readCsvRows(const std::filesystem::path& file, std::vector<CsvRow>& rows);
