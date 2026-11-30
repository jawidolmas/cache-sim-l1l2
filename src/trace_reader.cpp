#include <string>
#include <cstdint>

#include "trace_reader.hpp"

TraceReader::TraceReader(const std::string& path) {
    file_.open(path);
}

bool TraceReader::is_open() const {
    return file_.is_open();
}

bool TraceReader::next(TraceEntry& entry) {
    std::string line;

    while (true) {
        // If getline fails, we reached EOF or an error occurred.
        if (!std::getline(file_, line)) {
            return false;
        }

        // Filter out lines we do not simulate.
        if (line.size() < 5) {
            continue;
        }

        if (line[0] != ' ') {
            continue;
        }

        if (line[1] != 'L' && line[1] != 'S' && line[1] != 'M') {
            continue;
        }

        // Find the comma.
        size_t comma = line.find(',');

        if (comma == std::string::npos) {
            continue;
        }
        if(comma <= 3) continue;
        std::string address_text;
        std::string size_text;
      
        // Address text: from index 3 up to the comma.
         address_text = line.substr(3, comma - 3);

        // Size text: from just after the comma to the end.
         size_text = line.substr(comma + 1);
      uint64_t address;
      uint32_t size;
      try{

        // Convert text to numbers.
         address = std::stoull(address_text, nullptr, 16);
         size = std::stoul(size_text, nullptr, 10);
      }
      catch (const std::exception& e) {
         continue;
      }
        // Fill the entry and return.
        entry.type = line[1];
        entry.address = address;  
        entry.size = size;

        return true;
    }
}