#pragma once
#include<cstdint>
#include<fstream>
#include<string>

struct TraceEntry
{
    char type; // L, S, or M
    uint64_t address; // memory address
    uint32_t size;    // number of bytes accessed
};  


class TraceReader{
    private:
      std::ifstream file_;
    public:
      TraceReader(const std::string& path);
      bool is_open() const;
      bool next(TraceEntry& entry);
};



