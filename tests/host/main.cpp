#include "../ScriptedStream/ScriptedStreamTests.h"

HostSerial Serial;

int main(int argc, char **argv)
{
    if (argc == 1)
    {
        bool passed = true;
        for (const auto &test : tests)
            if (!runTest(test))
                passed = false;
        return passed ? 0 : 1;
    }
    if (argc != 2)
        return 2;
    for (const auto &test : tests)
    {
        if (strcmp(test.name, argv[1]) == 0)
            return runTest(test) ? 0 : 1;
    }
    return 2;
}
