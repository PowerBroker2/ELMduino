#pragma once

#include <ELMduino.h>

// Return a reply only after receiving a complete command. Each test can also
// check the command, so a wrong command cannot accidentally pass.
class ScriptedStream : public Stream
{
public:
    struct Exchange
    {
        const char *command;
        const char *reply;
    };

    void script(const Exchange *exchanges, size_t count)
    {
        sequence = exchanges;
        remaining = count;
        scriptMatched = true;
    }

    bool scriptComplete() const { return scriptMatched && remaining == 0; }

    void expect(const char *request, const char *reply)
    {
        expected = request;
        nextReply = reply;
        matched = false;
    }

    bool matched = false;
    int available() override { return *incoming != '\0'; }
    int peek() override { return available() ? *incoming : -1; }
    int read() override { return available() ? *incoming++ : -1; }

    size_t write(uint8_t value) override
    {
        if (value == '\r')
        {
            command[length] = '\0';
            if (remaining)
            {
                scriptMatched = scriptMatched && strcmp(command, sequence->command) == 0;
                incoming = sequence++->reply;
                --remaining;
                length = 0;
                return 1;
            }
            if (sequence)
                scriptMatched = false;
            matched = expected && strcmp(command, expected) == 0;
            if (matched)
                incoming = nextReply;
            else if (!expected && strncmp(command, "AT ", 3) == 0)
                incoming = "OK\r>";
            else
                incoming = "?\r>";
            length = 0;
        }
        else if (length < sizeof(command) - 1)
            command[length++] = value;
        return 1;
    }

private:
    const Exchange *sequence = nullptr;
    size_t remaining = 0;
    bool scriptMatched = false;
    char command[16] = {};
    size_t length = 0;
    const char *expected = nullptr;
    const char *nextReply = "";
    const char *incoming = "";
};

bool vin(ELM327 &elm, ScriptedStream &stream)
{
    stream.expect("0902", "014\r0:490201314434\r1:47503030523535\r2:42313233343536\r>");
    char output[19] = {};
    output[18] = 'X';
    const int8_t state = elm.get_vin_blocking(output);
    return stream.matched && state == ELM_SUCCESS &&
           strcmp(output, "1D4GP00R55B123456") == 0 && output[18] == 'X';
}

bool multiline(ELM327 &elm, ScriptedStream &stream)
{
    stream.expect("0902", "004\r0:49020131>");
    const int8_t state = elm.sendCommand_Blocking("0902");
    return stream.matched && state == ELM_SUCCESS && strcmp(elm.payload, "49020131") == 0;
}

bool longLine(ELM327 &elm, ScriptedStream &stream)
{
    char reply[264] = "001\r0:";
    memset(reply + 6, 'A', 256);
    reply[262] = '>';
    reply[263] = '\0';
    stream.expect("0902", reply);
    const int8_t state = elm.sendCommand_Blocking("0902");
    return stream.matched && state == ELM_SUCCESS && strcmp(elm.payload, "AA") == 0;
}

float pollRpm(ELM327 &elm)
{
    float rpm;
    do
    {
        rpm = elm.rpm();
    } while (elm.nb_rx_state == ELM_GETTING_MSG);
    return rpm;
}

bool wrongPid(ELM327 &elm, ScriptedStream &stream)
{
    stream.expect("010C1", "410C1F40\r>");
    if (pollRpm(elm) != 2000 || elm.nb_rx_state != ELM_SUCCESS || !stream.matched)
        return false;
    stream.expect("010C1", "410D32\r>");
    const float rpm = pollRpm(elm);
    return stream.matched && elm.nb_rx_state != ELM_SUCCESS && rpm == 0 && elm.response == 0;
}

bool dtc(ELM327 &elm, ScriptedStream &stream)
{
    stream.expect("03", "43 02 01 33 03 00\r>");
    elm.currentDTCCodes();
    return stream.matched && elm.nb_rx_state == ELM_SUCCESS &&
           elm.DTC_Response.codesFound == 2 &&
           strcmp(elm.DTC_Response.codes[0], "P0133") == 0 &&
           strcmp(elm.DTC_Response.codes[1], "P0300") == 0;
}

bool legacyVin(ELM327 &elm, ScriptedStream &stream)
{
    stream.expect("0902", "0902\r49020100000031\r49020244344750\r49020330305235\r49020435423132\r49020533343536>");
    char output[18];
    if (elm.get_vin_blocking(output) != ELM_SUCCESS ||
        !stream.matched || strcmp(output, "1D4GP00R55B123456") != 0)
        return false;
    stream.expect("0902", "49020100000031\r49020330305235>");
    return elm.get_vin_blocking(output) == ELM_GARBAGE &&
           stream.matched && output[0] == '\0';
}

bool invalidVin(ELM327 &elm, ScriptedStream &stream)
{
    char output[19] = {};
    output[18] = 'X';

    stream.expect("0902", "490201314434\r>");
    if (elm.get_vin_blocking(output) != ELM_GARBAGE || !stream.matched ||
        output[0] != '\0' || output[18] != 'X')
        return false;

    stream.expect("0902", "4902013144344750303052353542313233343500\r>");
    return elm.get_vin_blocking(output) == ELM_GARBAGE && stream.matched &&
           output[0] == '\0' && output[18] == 'X';
}

bool multilineLength(ELM327 &elm, ScriptedStream &stream)
{
    stream.expect("0902", "004\r0:490201>");
    if (elm.sendCommand_Blocking("0902") != ELM_GARBAGE || !stream.matched)
        return false;

    // 0x82 bytes expand to 260 hex characters, beyond an 8-bit count.
    char reply[268] = "082\r0:";
    memset(reply + 6, 'A', 260);
    reply[266] = '>';
    reply[267] = '\0';
    stream.expect("0902", reply);
    return elm.sendCommand_Blocking("0902") == ELM_SUCCESS &&
           stream.matched && elm.recBytes == 260 && strspn(elm.payload, "A") == 260;
}

bool pidRecovery(ELM327 &elm, ScriptedStream &stream)
{
    stream.expect("010C1", "410C1F\r>");
    if (pollRpm(elm) != 0 || elm.nb_rx_state != ELM_GARBAGE || !stream.matched)
        return false;

    // The first ECU's data happens to equal the service/PID prefix.
    stream.expect("010C1", "410C410C\r410C1F40\r>");
    return pollRpm(elm) == 4163 && elm.nb_rx_state == ELM_SUCCESS && stream.matched;
}

bool dtcVariants(ELM327 &elm, ScriptedStream &stream)
{
    stream.expect("03", "43 01 33 00 00 00 00\r43 D0 16 00 00 00 00\r>");
    do
    {
        elm.currentDTCCodes(false);
    } while (elm.nb_rx_state == ELM_GETTING_MSG);
    if (!stream.matched || elm.nb_rx_state != ELM_SUCCESS ||
        elm.DTC_Response.codesFound != 2 ||
        strcmp(elm.DTC_Response.codes[0], "P0133") != 0 ||
        strcmp(elm.DTC_Response.codes[1], "U1016") != 0)
        return false;

    stream.expect("03", "43 02 01 33\r>");
    elm.currentDTCCodes();
    if (!stream.matched || elm.nb_rx_state != ELM_GARBAGE || elm.DTC_Response.codesFound != 0)
        return false;

    stream.expect("03", "43 00\r>");
    elm.currentDTCCodes();
    return stream.matched && elm.nb_rx_state == ELM_SUCCESS && elm.DTC_Response.codesFound == 0;
}

template <typename T>
bool sameReading(T value, T expected)
{
    return value == expected;
}

inline bool sameReading(float value, float expected)
{
    const float difference = value - expected;
    return difference >= -0.00005f && difference <= 0.00005f;
}

template <typename T, T (ELM327::*Read)()>
bool checkPid(ELM327 &elm, ScriptedStream &stream, const char *command,
              const char *reply, T expected)
{
    stream.expect(command, reply);
    if ((elm.*Read)() != 0 || elm.nb_rx_state != ELM_GETTING_MSG)
        return false;
    for (unsigned poll = 0; poll < 128; ++poll)
    {
        const T value = (elm.*Read)();
        if (elm.nb_rx_state != ELM_GETTING_MSG)
            return stream.matched && elm.nb_rx_state == ELM_SUCCESS &&
                   sameReading(value, expected);
    }
    return false;
}

#define PID_CASE(type, name, pid, bytes, expected) \
    {#name, [](ELM327 &elm, ScriptedStream &stream) { \
        return checkPid<type, &ELM327::name>(elm, stream, "01" pid "1", "41" pid bytes "\r>", static_cast<type>(expected)); \
    }, 128}

bool manualQuery(ELM327 &elm, ScriptedStream &stream)
{
    stream.expect("22ABCD10", "62ABCD0123456789ABCDEF>");
    elm.queryPID(0x22, 0xABCD, 16);
    while (elm.get_response() == ELM_GETTING_MSG) {}
    if (!stream.matched || elm.findResponse() != UINT64_C(0x0123456789ABCDEF) ||
        elm.numPayChars != 16 || elm.responseByte_0 != 0xEF ||
        elm.responseByte_1 != 0xCD || elm.responseByte_2 != 0xAB ||
        elm.responseByte_3 != 0x89 || elm.responseByte_4 != 0x67 ||
        elm.responseByte_5 != 0x45 || elm.responseByte_6 != 0x23 ||
        elm.responseByte_7 != 0x01)
        return false;

    char query[] = "010C1";
    stream.expect(query, "410C410C>");
    elm.queryPID(query);
    while (elm.get_response() == ELM_GETTING_MSG) {}
    return stream.matched && elm.findResponse() == 0x410C &&
           elm.conditionResponse(2, 0.5, -1) == 8325;
}

bool rawCommands(ELM327 &elm, ScriptedStream &stream)
{
    stream.expect("AT RV", "12.6V>discard");
    elm.sendCommand("AT RV");
    while (elm.get_response() == ELM_GETTING_MSG) {}
    if (!stream.matched || !elm.connected || strcmp(elm.payload, "12.6V") != 0 ||
        elm.recBytes != 5 || !stream.available())
        return false;
    elm.flushInputBuff();
    if (stream.available() || elm.get_response() != ELM_SUCCESS)
        return false;

    const char *replies[] = {"NO DATA>", "STOPPED>", "CAN ERROR>", "UNABLE TO CONNECT>", "?>", ">"};
    const int8_t states[] = {ELM_NO_DATA, ELM_STOPPED, ELM_GENERAL_ERROR,
                             ELM_UNABLE_TO_CONNECT, ELM_GENERAL_ERROR, ELM_NO_RESPONSE};
    for (size_t i = 0; i < sizeof(states) / sizeof(states[0]); ++i)
    {
        stream.expect("01", replies[i]);
        if (elm.sendCommand_Blocking("01") != states[i] || !stream.matched)
            return false;
        elm.printError();
    }

    stream.expect("01", "");
    elm.timeout_ms = 5;
    elm.sendCommand("01");
    if (elm.timeout())
        return false;
    while (elm.get_response() == ELM_GETTING_MSG) {}
    return elm.timeout() && elm.nb_rx_state == ELM_TIMEOUT;
}

bool voltage(ELM327 &elm, ScriptedStream &stream)
{
    stream.expect("AT RV", "AT RV\r12.75V>");
    float value;
    do
        value = elm.batteryVoltage();
    while (elm.nb_rx_state == ELM_GETTING_MSG);
    if (!stream.matched || elm.nb_rx_state != ELM_SUCCESS || value != 12.75f)
        return false;
    stream.expect("AT RV", "12.75junk>");
    do
        value = elm.batteryVoltage();
    while (elm.nb_rx_state == ELM_GETTING_MSG);
    return elm.nb_rx_state == ELM_GARBAGE && value == 0;
}

bool pidSupport(ELM327 &elm, ScriptedStream &stream)
{
    struct Query { uint8_t pid; const char *command; const char *reply; bool supported; };
    const Query queries[] = {
        {1, "01001", "410080000000>", true},
        {0x20, "01001", "410000000001>", true},
        {0x21, "01201", "412080000000>", true},
        {0x41, "01401", "414000000001>", false},
        {0x80, "01601", "416000000001>", true},
    };
    for (const auto &query : queries)
    {
        stream.expect(query.command, query.reply);
        bool supported;
        do
            supported = elm.isPidSupported(query.pid);
        while (elm.nb_rx_state == ELM_GETTING_MSG);
        if (!stream.matched || elm.nb_rx_state != ELM_SUCCESS || supported != query.supported)
            return false;
    }
    return !elm.isPidSupported(0x81) && elm.nb_rx_state != ELM_GETTING_MSG;
}

bool resetCodes(ELM327 &elm, ScriptedStream &stream)
{
    stream.expect("04", "04\r44\r44>");
    if (!elm.resetDTC() || !stream.matched)
        return false;
    stream.expect("04", "7F0444>");
    return !elm.resetDTC() && stream.matched;
}

bool directMultiline(ELM327 &elm, ScriptedStream &)
{
    memcpy(elm.payload, "004\r0:49\r1:020131", sizeof("004\r0:49\r1:020131"));
    elm.parseMultiLineResponse();
    if (elm.nb_rx_state != ELM_SUCCESS || elm.recBytes != 8 ||
        strcmp(elm.payload, "49020131") != 0)
        return false;

    memcpy(elm.payload, "004\r0:49\r2:020131", sizeof("004\r0:49\r2:020131"));
    elm.parseMultiLineResponse();
    return elm.nb_rx_state == ELM_GARBAGE && elm.recBytes == 0;
}

bool converter(ELM327 &elm, ScriptedStream &stream)
{
    elm.specifyNumResponses = false;
    stream.expect("010C", "410C1F4000>");
    if (pollRpm(elm) != 2000 || !stream.matched)
        return false;
    const auto rpm = elm.selectCalculator(0x0C);
    if (!rpm || elm.conditionResponse(rpm) != 2000 ||
        elm.selectCalculator(0xFFFF) != nullptr || elm.conditionResponse(nullptr) != 0)
        return false;

    stream.expect("220C", "62000C000A>");
    double value;
    do
        value = elm.processPID(0x22, 0x0C, 1, 2, 2.0, -1);
    while (elm.nb_rx_state == ELM_GETTING_MSG);
    if (!stream.matched || elm.nb_rx_state != ELM_SUCCESS || value != 19 ||
        elm.conditionResponse(9) != 0 || elm.conditionResponse(static_cast<uint8_t>(0)) != 0 ||
        elm.conditionResponse([]() -> double { return 42; }) != 42)
        return false;

    stream.expect("0128", "412880000500>");
    do
        value = elm.processPID(1, 0x28, 1, 4);
    while (elm.nb_rx_state == ELM_GETTING_MSG);
    return stream.matched && elm.nb_rx_state == ELM_SUCCESS &&
           value == 1.0;
}

bool initialize(ELM327 &elm, ScriptedStream &stream)
{
    const ScriptedStream::Exchange automatic[] = {
        {"AT D", "OK>"}, {"AT Z", "ELM327 v1.5>"}, {"AT E0", "OK>"},
        {"AT S0", "OK>"}, {"AT AL", "OK>"}, {"AT ST 0A", "OK>"},
        {"AT SP A0", "OK>"}, {"0100", "SEARCHING...\r410080000001>"}
    };
    stream.script(automatic, sizeof(automatic) / sizeof(automatic[0]));
    if (!elm.begin(stream, false, 900, '0', 64, 40) || !stream.scriptComplete() ||
        elm.elm_port != &stream || !elm.connected || elm.debugMode ||
        elm.PAYLOAD_LEN != 64 || elm.timeout_ms != 900)
        return false;

    const ScriptedStream::Exchange fallback[] = {
        {"AT D", "OK>"}, {"AT Z", "ELM327 v1.5>"}, {"AT E0", "OK>"},
        {"AT S0", "OK>"}, {"AT AL", "OK>"}, {"AT ST 00", "OK>"},
        {"AT TP A6", "?>"}, {"AT SP 6", "OK>"}
    };
    stream.script(fallback, sizeof(fallback) / sizeof(fallback[0]));
    if (!elm.initializeELM('6') || !stream.scriptComplete() || !elm.connected)
        return false;

    const ScriptedStream::Exchange rejected[] = {
        {"AT D", "OK>"}, {"AT Z", "ELM327 v1.5>"}, {"AT E0", "OK>"},
        {"AT S0", "OK>"}, {"AT AL", "OK>"}, {"AT ST 00", "OK>"},
        {"AT TP A6", "?>"}, {"AT SP 6", "NOTOK>"}
    };
    stream.script(rejected, sizeof(rejected) / sizeof(rejected[0]));
    if (elm.initializeELM('6') || !stream.scriptComplete() || elm.connected ||
        elm.nb_rx_state != ELM_GARBAGE)
        return false;

    ELM327 unused;
    unused.flushInputBuff();
    if (unused.initializeELM() || unused.get_response() != ELM_NO_RESPONSE)
        return false;
    return !elm.begin(stream, false, 500, '6', 0) &&
           !elm.connected && elm.payload == nullptr && elm.PAYLOAD_LEN == 0;
}

bool overflow(ELM327 &elm, ScriptedStream &stream)
{
    char reply[131];
    memset(reply, 'F', sizeof(reply));
    reply[128] = '>';
    reply[129] = '\0';
    stream.expect("01", reply);
    if (elm.sendCommand_Blocking("01") != ELM_SUCCESS || elm.recBytes != 128 ||
        elm.payload[128] != '\0')
        return false;

    reply[128] = 'F';
    reply[129] = '>';
    reply[130] = '\0';
    stream.expect("01", reply);
    if (elm.sendCommand_Blocking("01") != ELM_BUFFER_OVERFLOW ||
        elm.get_response() != ELM_BUFFER_OVERFLOW || elm.payload[128] != '\0')
        return false;

    stream.expect("010C1", "BUS INIT: OK\r410c1f40>");
    return pollRpm(elm) == 2000 && elm.nb_rx_state == ELM_SUCCESS && stream.matched;
}

struct Test
{
    const char *name;
    bool (*run)(ELM327 &, ScriptedStream &);
    uint16_t bufferSize;
};

const Test tests[] = {
    PID_CASE(uint32_t, supportedPIDs_1_20, "00", "81234567", 0x81234567u),
    PID_CASE(uint32_t, monitorStatus, "01", "89ABCDEF", 0x89ABCDEFu),
    PID_CASE(uint16_t, freezeDTC, "02", "0133", 307),
    PID_CASE(uint16_t, fuelSystemStatus, "03", "0102", 258),
    PID_CASE(float, engineLoad, "04", "80", 12800.0/255),
    PID_CASE(float, engineCoolantTemp, "05", "14", -20),
    PID_CASE(float, shortTermFuelTrimBank_1, "06", "40", -50),
    PID_CASE(float, longTermFuelTrimBank_1, "07", "C0", 50),
    PID_CASE(float, shortTermFuelTrimBank_2, "08", "20", -75),
    PID_CASE(float, longTermFuelTrimBank_2, "09", "A0", 25),
    PID_CASE(float, fuelPressure, "0A", "20", 96),
    PID_CASE(uint8_t, manifoldPressure, "0B", "20", 32),
    PID_CASE(float, rpm, "0C", "1F41", 2000.25),
    PID_CASE(int32_t, kph, "0D", "64", 100),
    PID_CASE(float, mph, "0D", "64", 62.1371),
    PID_CASE(float, timingAdvance, "0E", "7F", -0.5),
    PID_CASE(float, intakeAirTemp, "0F", "60", 56),
    PID_CASE(float, mafRate, "10", "007B", 1.23),
    PID_CASE(float, throttle, "11", "33", 20),
    PID_CASE(uint8_t, commandedSecAirStatus, "12", "04", 4),
    PID_CASE(uint8_t, oxygenSensorsPresent_2banks, "13", "A5", 165),
    PID_CASE(uint8_t, obdStandards, "1C", "06", 6),
    PID_CASE(uint8_t, oxygenSensorsPresent_4banks, "1D", "A6", 166),
    PID_CASE(bool, auxInputStatus, "1E", "01", true),
    {"auxInputStatus-reserved", [](ELM327 &elm, ScriptedStream &stream) {
        return checkPid<bool, &ELM327::auxInputStatus>(elm, stream, "011E1", "411E80>", false);
    }, 128},
    PID_CASE(uint16_t, runTime, "1F", "0102", 258),
    PID_CASE(uint32_t, supportedPIDs_21_40, "20", "81234567", 0x81234567u),
    PID_CASE(uint16_t, distTravelWithMIL, "21", "0102", 258),
    PID_CASE(float, fuelRailPressure, "22", "0102", 20.382),
    PID_CASE(float, fuelRailGuagePressure, "23", "0102", 2580),
    PID_CASE(float, commandedEGR, "2C", "33", 20),
    PID_CASE(float, egrError, "2D", "40", -50),
    PID_CASE(float, commandedEvapPurge, "2E", "33", 20),
    PID_CASE(float, fuelLevel, "2F", "33", 20),
    PID_CASE(uint8_t, warmUpsSinceCodesCleared, "30", "20", 32),
    PID_CASE(uint16_t, distSinceCodesCleared, "31", "0102", 258),
    PID_CASE(float, evapSysVapPressure, "32", "FFFF", -0.25),
    PID_CASE(uint8_t, absBaroPressure, "33", "64", 100),
    PID_CASE(float, catTempB1S1, "3C", "0191", 0.1),
    PID_CASE(float, catTempB2S1, "3D", "0192", 0.2),
    PID_CASE(float, catTempB1S2, "3E", "0193", 0.3),
    PID_CASE(float, catTempB2S2, "3F", "0194", 0.4),
    PID_CASE(uint32_t, supportedPIDs_41_60, "40", "81234567", 0x81234567u),
    PID_CASE(uint32_t, monitorDriveCycleStatus, "41", "89ABCDEF", 0x89ABCDEFu),
    PID_CASE(float, ctrlModVoltage, "42", "3039", 12.345),
    PID_CASE(float, absLoad, "43", "01FE", 200),
    PID_CASE(float, commandedAirFuelRatio, "44", "4000", 0.5),
    PID_CASE(float, relativeThrottle, "45", "33", 20),
    PID_CASE(float, ambientAirTemp, "46", "14", -20),
    PID_CASE(float, absThrottlePosB, "47", "33", 20),
    PID_CASE(float, absThrottlePosC, "48", "66", 40),
    PID_CASE(float, absThrottlePosD, "49", "99", 60),
    PID_CASE(float, absThrottlePosE, "4A", "CC", 80),
    PID_CASE(float, absThrottlePosF, "4B", "FF", 100),
    PID_CASE(float, commandedThrottleActuator, "4C", "33", 20),
    PID_CASE(uint16_t, timeRunWithMIL, "4D", "0102", 258),
    PID_CASE(uint16_t, timeSinceCodesCleared, "4E", "0102", 258),
    PID_CASE(float, maxMafRate, "50", "12000000", 180),
    PID_CASE(uint8_t, fuelType, "51", "08", 8),
    PID_CASE(float, ethanolPercent, "52", "33", 20),
    PID_CASE(float, absEvapSysVapPressure, "53", "012C", 1.5),
    PID_CASE(float, evapSysVapPressure2, "54", "FFFF", -1),
    PID_CASE(float, absFuelRailPressure, "59", "0102", 2580),
    PID_CASE(float, relativePedalPos, "5A", "33", 20),
    PID_CASE(float, hybridBatLife, "5B", "66", 40),
    PID_CASE(float, oilTemp, "5C", "14", -20),
    PID_CASE(float, fuelInjectTiming, "5D", "6901", 1.0/128),
    PID_CASE(float, fuelRate, "5E", "0102", 12.9),
    PID_CASE(uint8_t, emissionRqmts, "5F", "01", 1),
    PID_CASE(uint32_t, supportedPIDs_61_80, "60", "81234567", 0x81234567u),
    PID_CASE(float, demandedTorque, "61", "7C", -1),
    PID_CASE(float, torque, "62", "7E", 1),
    PID_CASE(uint16_t, referenceTorque, "63", "0102", 258),
    PID_CASE(uint16_t, auxSupported, "65", "0102", 258),
    {"manualQuery", manualQuery, 128},
    {"rawCommands", rawCommands, 128},
    {"voltage", voltage, 128},
    {"pidSupport", pidSupport, 128},
    {"resetCodes", resetCodes, 128},
    {"directMultiline", directMultiline, 128},
    {"converter", converter, 128},
    {"initialize", initialize, 128},
    {"overflow", overflow, 128},
    {"vin", vin, 128},
    {"legacy-vin", legacyVin, 128},
    {"multiline", multiline, 128},
    {"long-line", longLine, 320},
    {"wrong-pid", wrongPid, 128},
    {"dtc", dtc, 128},
    {"invalid-vin", invalidVin, 128},
    {"multiline-length", multilineLength, 320},
    {"pid-recovery", pidRecovery, 128},
    {"dtc-variants", dtcVariants, 128},
};

#undef PID_CASE

bool runTest(const Test &test)
{
    ScriptedStream stream;
    ELM327 elm;
    const bool passed = elm.begin(stream, false, 1000, '6', test.bufferSize) && test.run(elm, stream);
    Serial.print(passed ? "PASS " : "FAIL ");
    Serial.println(test.name);
    return passed;
}
