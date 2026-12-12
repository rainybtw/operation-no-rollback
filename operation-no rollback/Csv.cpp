#include "Csv.h"

#include <fstream>
#include <sstream>

namespace
{
    CsvRow splitOnCommas(const std::string& line)
    {
        CsvRow cells;
        std::stringstream stream(line);
        std::string cell;
        while (std::getline(stream, cell, ','))
        {
            cells.push_back(cell);
        }

        return cells;
    }
}

bool readCsvRows(const std::filesystem::path& file, std::vector<CsvRow>& rows)
{
    std::ifstream input(file);
    if (!input)
    {
        return false;
    }

    std::string line;
    std::getline(input, line);   // header

    while (std::getline(input, line))
    {
        if (!line.empty() && line.back() == '\r')
        {
            line.pop_back();
        }

        if (!line.empty())
        {
            rows.push_back(splitOnCommas(line));
        }
    }

    return true;
}
