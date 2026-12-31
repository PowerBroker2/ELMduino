#pragma once

#include <cctype>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

using byte = uint8_t;

#define F(text) text

class Stream
{
public:
    virtual ~Stream() = default;
    virtual int available() = 0;
    virtual int read() = 0;
    virtual int peek() = 0;
    virtual size_t write(uint8_t value) = 0;

    void print(char value) { write(value); }
    void print(const char *value)
    {
        while (*value)
            write(*value++);
    }
};

struct HostSerial
{
    template <typename T> void print(T) {}
    void print(const char *value) { std::fputs(value, stdout); }
    template <typename T> void println(T) {}
    template <typename... Args> void printf(Args...) {}
    void println(const char *value) { std::puts(value); }
};

extern HostSerial Serial;

inline unsigned long millis()
{
    static unsigned long ticks = 0;
    return ++ticks;
}

inline void delay(unsigned long) {}

