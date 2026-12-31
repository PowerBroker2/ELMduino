#include "ScriptedStreamTests.h"

void setup()
{
    Serial.begin(115200);
}

void loop()
{
    // Wait for a serial request so the host can attach after USB enumeration.
    if (Serial.available() && Serial.read() == 't')
    {
        unsigned failures = 0;
        for (const auto &test : tests)
            if (!runTest(test))
                ++failures;
        Serial.println(failures ? "FAIL suite" : "PASS suite");
    }
}
