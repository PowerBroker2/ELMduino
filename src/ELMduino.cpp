#include "ELMduino.h"
#include <float.h>

namespace
{
// Legacy calculator callbacks have no instance parameter.
byte response_A = 0;
byte response_B = 0;
}

bool ELM327::begin(      Stream&   stream,
                   const bool&     debug,
                   const uint16_t& timeout,
                   const char&     protocol,
                   const uint16_t& payloadLen,
                   const byte&     dataTimeout)
{
    free(payload);
    payload = nullptr;
    elm_port = &stream;
    PAYLOAD_LEN = 0;
    debugMode = debug;
    timeout_ms = timeout;
    connected = false;
    nb_query_state = SEND_COMMAND;
    recBytes = 0;
    clearResponse();

    // On 16-bit targets SIZE_MAX + 1 would wrap.
    if (payloadLen == 0 || payloadLen == SIZE_MAX)
    {
        nb_rx_state = ELM_BUFFER_OVERFLOW;
        return false;
    }
    payload = static_cast<char *>(malloc(static_cast<size_t>(payloadLen) + 1));
    if (!payload)
    {
        nb_rx_state = ELM_BUFFER_OVERFLOW;
        return false;
    }
    PAYLOAD_LEN = payloadLen;
    return initializeELM(protocol, dataTimeout);
}

ELM327::~ELM327() {
    free(payload);
}

bool ELM327::initializeELM(const char& protocol,
                           const byte& dataTimeout)
{
    char command[10] = {'\0'};
    connected = false;
    if (!elm_port || !payload)
        return false;

    sendCommand_Blocking(SET_ALL_TO_DEFAULTS);
    delay(100);

    sendCommand_Blocking(RESET_ALL);
    delay(100);

    sendCommand_Blocking(ECHO_OFF);
    delay(100);

    sendCommand_Blocking(PRINTING_SPACES_OFF);
    delay(100);

    sendCommand_Blocking(ALLOW_LONG_MESSAGES);
    delay(100);

    // Set the adapter timeout in 4 ms increments.
    snprintf(command, sizeof(command), SET_TIMEOUT_TO_H_X_4MS, static_cast<unsigned int>(dataTimeout / 4));
    sendCommand_Blocking(command);
    delay(100);

    // Automatic searching for protocol requires setting the protocol to AUTO and then
    // sending an OBD command to initiate the protocol search. The OBD command "0100"
    // requests a list of supported PIDs 0x00 - 0x20 and is guaranteed to work
    if (protocol == '0')
    {
        // Tell the ELM327 to do an auto protocol search. If a valid protocol is found, it will be saved to memory.
        // Some ELM clones may not have memory enabled and thus will perform the search every time.
        snprintf(command, sizeof(command), SET_PROTOCOL_TO_AUTO_H_SAVE, protocol);
        if (sendCommand_Blocking(command) == ELM_SUCCESS)
        {
            if (strcmp(payload, RESPONSE_OK) == 0)
            {
                // Protocol search can take a comparatively long time. Temporarily set
                // the timeout value to 30 seconds, then restore the previous value.
                uint16_t prevTimeout = timeout_ms;
                timeout_ms = 30000;

                char probe[] = "0100";
                queryPID(probe);
                while (get_response() == ELM_GETTING_MSG) {}
                findResponse();
                timeout_ms = prevTimeout;
                if (nb_rx_state == ELM_SUCCESS && numPayChars >= 8)
                    return true;
            }
        }
    }
    else
    {
        // Set protocol
        snprintf(command, sizeof(command), TRY_PROT_H_AUTO_SEARCH, protocol);

        if (sendCommand_Blocking(command) == ELM_SUCCESS)
        {
            if (strcmp(payload, RESPONSE_OK) == 0)
            {
                connected = true;
                return connected;
            }
        }
    }

    if (debugMode)
    {
        Serial.print(F("Setting protocol via "));
        Serial.print(TRY_PROT_H_AUTO_SEARCH);
        Serial.print(F(" did not work - trying via "));
        Serial.println(SET_PROTOCOL_TO_H_SAVE);
    }

    // Set protocol and save
    snprintf(command, sizeof(command), SET_PROTOCOL_TO_H_SAVE, protocol);

    if (sendCommand_Blocking(command) == ELM_SUCCESS)
    {
        if (strcmp(payload, RESPONSE_OK) == 0)
        {
            connected = true;
            return connected;
        }
    }

    if (debugMode)
    {
        Serial.print(F("Setting protocol via "));
        Serial.print(SET_PROTOCOL_TO_H_SAVE);
        Serial.println(F(" did not work"));
    }

    connected = false;
    if (nb_rx_state == ELM_SUCCESS)
        nb_rx_state = ELM_GARBAGE;
    return false;
}

void ELM327::formatQueryArray(const uint8_t& service, const uint16_t& pid,
                              const uint8_t& num_responses)
{
    longQuery = pid > 0xFF;
    isMode0x22Query = service == 0x22 && !longQuery;
    const unsigned int mode = service;
    const unsigned int parameter = pid;
    if (specifyNumResponses)
    {
        const char *format = longQuery ? "%02X%04X%X" : "%02X%02X%X";
        snprintf(query, sizeof(query), format, mode, parameter,
                 static_cast<unsigned int>(num_responses));
    }
    else
    {
        const char *format = longQuery ? "%02X%04X" : "%02X%02X";
        snprintf(query, sizeof(query), format, mode, parameter);
    }
}

bool ELM327::timeout()
{
    return static_cast<uint32_t>(millis() - previousTime) >= timeout_ms;
}

uint8_t ELM327::ctoi(uint8_t value)
{
    if (value >= 'A')
        return value - 'A' + 10;
    else
        return value - '0';
}

void ELM327::removeChar(char *from, const char *remove)
{
    size_t i = 0, j = 0;
    while (from[i]) {
        if (!strchr(remove, from[i]))
            from[j++] = from[i];
        i++;
    }
    from[j] = '\0';
}
double ELM327::conditionResponse(const uint8_t& numExpectedBytes,
                                 const double&  scaleFactor,
                                 const double&   bias)
{
    if (numExpectedBytes == 0 || numExpectedBytes > 8 || numPayChars > 16 ||
        numPayChars < numExpectedBytes * 2 || (numPayChars & 1))
        return 0;

    return alignedResponse(numExpectedBytes) * scaleFactor + bias;
}

uint64_t ELM327::alignedResponse(uint8_t numExpectedBytes) const
{
    const uint8_t extraChars = numPayChars - numExpectedBytes * 2;
    if (!extraChars)
        return response;

    // Keep the last bytes if the extra bytes are all leading zeros. Otherwise
    // keep the first bytes, as the OBD data precedes any trailing padding.
    const uint64_t mask = (UINT64_C(1) << (numExpectedBytes * 8)) - 1;
    return response > mask ? response >> (4 * extraChars) : response;
}

double ELM327::conditionResponse(double (*func)()) {
    return func ? func() : 0;
}

void ELM327::flushInputBuff()
{
    if (debugMode)
        Serial.println(F("Clearing input serial buffer"));

    while (elm_port && elm_port->available())
        elm_port->read();
}

void ELM327::queryPID(const uint8_t&  service,
                      const uint16_t& pid,
                      const uint8_t&  num_responses)
{
    formatQueryArray(service, pid, num_responses);
    sendCommand(query);
    manualPidQuery = true;
}

void ELM327::queryPID(char queryStr[])
{
    // Ignore spaces and the optional response count when saving the header.
    size_t length = 0;
    if (queryStr)
        for (const char *digit = queryStr; *digit && length < 6; ++digit)
            if (isxdigit(static_cast<unsigned char>(*digit)))
                query[length++] = toupper(static_cast<unsigned char>(*digit));
    longQuery = length == 6 && ((query[0] == '2' && query[1] == '2') || query[0] != '0');
    isMode0x22Query = !longQuery && length >= 4 && query[0] == '2' && query[1] == '2';
    query[length < 4 ? 0 : (longQuery ? 6 : 4)] = '\0';
    sendCommand(queryStr);
    manualPidQuery = true;
}

double ELM327::processPID(const uint8_t&  service,
                          const uint16_t& pid,
                          const uint8_t&  num_responses,
                          const uint8_t&  numExpectedBytes,
                          const double&   scaleFactor,
                          const float&    bias)
{
    if (nb_query_state == SEND_COMMAND)
    {
        queryPID(service, pid, num_responses);
        nb_query_state = WAITING_RESP;
    }
    else if (nb_query_state == WAITING_RESP)
    {
        getResponse(true);
        if (nb_rx_state == ELM_SUCCESS)
        {
            nb_query_state = SEND_COMMAND; // Reset the query state machine for next command
            findResponse();
            if (nb_rx_state != ELM_SUCCESS)
                return 0;
            if (numExpectedBytes == 0 || numExpectedBytes > 8 || numPayChars < numExpectedBytes * 2)
            {
                nb_rx_state = ELM_GARBAGE;
                return 0;
            }

            double (*calculator)() = service == SERVICE_01 ? selectCalculator(pid) : nullptr;
            if (!calculator)
                return conditionResponse(numExpectedBytes, scaleFactor, bias);

            // These PIDs place their first measurement before reserved or unrelated data.
            const bool firstByteOnly = pid == MAX_MAF_RATE || pid == MAX_VALUES_EQUIV_V_I_PRESSURE;
            const uint64_t value = firstByteOnly ? response : alignedResponse(numExpectedBytes);
            const uint8_t shift = firstByteOnly ? 4 * (numPayChars - 2) : 8 * (numExpectedBytes - 1);
            response_A = static_cast<byte>(value >> shift);
            response_B = shift ? static_cast<byte>(value >> (shift - 8)) : 0;
            return conditionResponse(calculator);
        }
        else if (nb_rx_state != ELM_GETTING_MSG)
            nb_query_state = SEND_COMMAND; // Error or timeout, so reset the query state machine for next command
    }
    return 0.0;
}
double (*ELM327::selectCalculator(uint16_t pid))()
{
    switch (pid)
    {
        case ENGINE_RPM:
            return calculator_0C;

        case MAF_FLOW_RATE:
            return calculator_10;

        case OXYGEN_SENSOR_1_A:
        case OXYGEN_SENSOR_2_A:
        case OXYGEN_SENSOR_3_A:
        case OXYGEN_SENSOR_4_A:
        case OXYGEN_SENSOR_5_A:
        case OXYGEN_SENSOR_6_A:
        case OXYGEN_SENSOR_7_A:
        case OXYGEN_SENSOR_8_A:
            return calculator_14;

        case OXYGEN_SENSOR_1_B:
        case OXYGEN_SENSOR_2_B:
        case OXYGEN_SENSOR_3_B:
        case OXYGEN_SENSOR_4_B:
        case OXYGEN_SENSOR_5_B:
        case OXYGEN_SENSOR_6_B:
        case OXYGEN_SENSOR_7_B:
        case OXYGEN_SENSOR_8_B:
        case OXYGEN_SENSOR_1_C:
        case OXYGEN_SENSOR_2_C:
        case OXYGEN_SENSOR_3_C:
        case OXYGEN_SENSOR_4_C:
        case OXYGEN_SENSOR_5_C:
        case OXYGEN_SENSOR_6_C:
        case OXYGEN_SENSOR_7_C:
        case OXYGEN_SENSOR_8_C:
            return calculator_44;

        case RUN_TIME_SINCE_ENGINE_START:
        case DISTANCE_TRAVELED_WITH_MIL_ON:
        case DIST_TRAV_SINCE_CODES_CLEARED:
        case TIME_RUN_WITH_MIL_ON:
        case TIME_SINCE_CODES_CLEARED:
        case ENGINE_REFERENCE_TORQUE:
            return calculator_1F;

        case FUEL_RAIL_PRESSURE:
            return calculator_22;

        case FUEL_RAIL_GUAGE_PRESSURE:
        case FUEL_RAIL_ABS_PRESSURE:
            return calculator_23;

        case EVAP_SYSTEM_VAPOR_PRESSURE:
            return calculator_32;

        case CATALYST_TEMP_BANK_1_SENSOR_1:
        case CATALYST_TEMP_BANK_2_SENSOR_1:
        case CATALYST_TEMP_BANK_1_SENSOR_2:
        case CATALYST_TEMP_BANK_2_SENSOR_2:
            return calculator_3C;

        case CONTROL_MODULE_VOLTAGE:
            return calculator_42;

        case ABS_LOAD_VALUE:
            return calculator_43;

        case FUEL_AIR_COMMANDED_EQUIV_RATIO:
            return calculator_44;

        case MAX_VALUES_EQUIV_V_I_PRESSURE:
            return calculator_4F;

        case MAX_MAF_RATE:
            return calculator_50;

        case ABS_EVAP_SYS_VAPOR_PRESSURE:
            return calculator_53;

        case SHORT_TERM_SEC_OXY_SENS_TRIM_1_3:
        case LONG_TERM_SEC_OXY_SENS_TRIM_1_3:
        case SHORT_TERM_SEC_OXY_SENS_TRIM_2_4:
        case LONG_TERM_SEC_OXY_SENS_TRIM_2_4:
            return calculator_55;

        case EVAP_SYS_VAPOR_PRESSURE:
            return calculator_54;

        case FUEL_INJECTION_TIMING:
            return calculator_5D;

        case ENGINE_FUEL_RATE:
            return calculator_5E;

        default:
            return nullptr;

    }
}

uint32_t ELM327::supportedPIDs_1_20()
{
    processPID(SERVICE_01, SUPPORTED_PIDS_1_20, 1, 4);
    return nb_rx_state == ELM_SUCCESS ? static_cast<uint32_t>(alignedResponse(4)) : 0;
}

uint32_t ELM327::monitorStatus()
{
    processPID(SERVICE_01, MONITOR_STATUS_SINCE_DTC_CLEARED, 1, 4);
    return nb_rx_state == ELM_SUCCESS ? static_cast<uint32_t>(alignedResponse(4)) : 0;
}

uint16_t ELM327::freezeDTC()
{
    return (uint16_t)processPID(SERVICE_01, FREEZE_DTC, 1, 2);
}

uint16_t ELM327::fuelSystemStatus()
{
    return (uint16_t)processPID(SERVICE_01, FUEL_SYSTEM_STATUS, 1, 2);
}

float ELM327::engineLoad()
{
    return static_cast<float>(processPID(SERVICE_01, ENGINE_LOAD, 1, 1, 100.0 / 255.0));
}

float ELM327::engineCoolantTemp()
{
    return static_cast<float>(processPID(SERVICE_01, ENGINE_COOLANT_TEMP, 1, 1, 1, -40.0));
}

float ELM327::shortTermFuelTrimBank_1()
{
    return static_cast<float>(processPID(SERVICE_01, SHORT_TERM_FUEL_TRIM_BANK_1, 1, 1, 100.0 / 128.0, -100.0));
}

float ELM327::longTermFuelTrimBank_1()
{
    return static_cast<float>(processPID(SERVICE_01, LONG_TERM_FUEL_TRIM_BANK_1, 1, 1, 100.0 / 128.0, -100.0));
}

float ELM327::shortTermFuelTrimBank_2()
{
    return static_cast<float>(processPID(SERVICE_01, SHORT_TERM_FUEL_TRIM_BANK_2, 1, 1, 100.0 / 128.0, -100.0));
}

float ELM327::longTermFuelTrimBank_2()
{
    return static_cast<float>(processPID(SERVICE_01, LONG_TERM_FUEL_TRIM_BANK_2, 1, 1, 100.0 / 128.0, -100.0));
}

float ELM327::fuelPressure()
{
    return static_cast<float>(processPID(SERVICE_01, FUEL_PRESSURE, 1, 1, 3.0));
}

uint8_t ELM327::manifoldPressure()
{
    return (uint8_t)processPID(SERVICE_01, INTAKE_MANIFOLD_ABS_PRESSURE, 1, 1);
}

float ELM327::rpm()
{
    return static_cast<float>(processPID(SERVICE_01, ENGINE_RPM, 1, 2, 1.0 / 4.0));
}

int32_t ELM327::kph()
{
    return (int32_t)processPID(SERVICE_01, VEHICLE_SPEED, 1, 1);
}

float ELM327::mph()
{
    return kph() * KPH_MPH_CONVERT;
}

float ELM327::timingAdvance()
{
    return static_cast<float>(processPID(SERVICE_01, TIMING_ADVANCE, 1, 1, 1.0 / 2.0, -64.0));
}

float ELM327::intakeAirTemp()
{
    return static_cast<float>(processPID(SERVICE_01, INTAKE_AIR_TEMP, 1, 1, 1, -40.0));
}

float ELM327::mafRate()
{
    return static_cast<float>(processPID(SERVICE_01, MAF_FLOW_RATE, 1, 2, 1.0 / 100.0));
}

float ELM327::throttle()
{
    return static_cast<float>(processPID(SERVICE_01, THROTTLE_POSITION, 1, 1, 100.0 / 255.0));
}

uint8_t ELM327::commandedSecAirStatus()
{
    return (uint8_t)processPID(SERVICE_01, COMMANDED_SECONDARY_AIR_STATUS, 1, 1);
}

uint8_t ELM327::oxygenSensorsPresent_2banks()
{
    return (uint8_t)processPID(SERVICE_01, OXYGEN_SENSORS_PRESENT_2_BANKS, 1, 1);
}

uint8_t ELM327::obdStandards()
{
    return (uint8_t)processPID(SERVICE_01, OBD_STANDARDS, 1, 1);
}

uint8_t ELM327::oxygenSensorsPresent_4banks()
{
    return (uint8_t)processPID(SERVICE_01, OXYGEN_SENSORS_PRESENT_4_BANKS, 1, 1);
}

bool ELM327::auxInputStatus()
{
    return (static_cast<uint8_t>(processPID(SERVICE_01, AUX_INPUT_STATUS, 1, 1)) & 1) != 0;
}

uint16_t ELM327::runTime()
{
    return (uint16_t)processPID(SERVICE_01, RUN_TIME_SINCE_ENGINE_START, 1, 2);
}

uint32_t ELM327::supportedPIDs_21_40()
{
    processPID(SERVICE_01, SUPPORTED_PIDS_21_40, 1, 4);
    return nb_rx_state == ELM_SUCCESS ? static_cast<uint32_t>(alignedResponse(4)) : 0;
}

uint16_t ELM327::distTravelWithMIL()
{
    return (uint16_t)processPID(SERVICE_01, DISTANCE_TRAVELED_WITH_MIL_ON, 1, 2);
}

float ELM327::fuelRailPressure()
{
    return static_cast<float>(processPID(SERVICE_01, FUEL_RAIL_PRESSURE, 1, 2, 0.079));
}

float ELM327::fuelRailGuagePressure()
{
    return static_cast<float>(processPID(SERVICE_01, FUEL_RAIL_GUAGE_PRESSURE, 1, 2, 10.0));
}

float ELM327::commandedEGR()
{
    return static_cast<float>(processPID(SERVICE_01, COMMANDED_EGR, 1, 1, 100.0 / 255.0));
}

float ELM327::egrError()
{
    return static_cast<float>(processPID(SERVICE_01, EGR_ERROR, 1, 1, 100.0 / 128.0, -100));
}

float ELM327::commandedEvapPurge()
{
    return static_cast<float>(processPID(SERVICE_01, COMMANDED_EVAPORATIVE_PURGE, 1, 1, 100.0 / 255.0));
}

float ELM327::fuelLevel()
{
    return static_cast<float>(processPID(SERVICE_01, FUEL_TANK_LEVEL_INPUT, 1, 1, 100.0 / 255.0));
}

uint8_t ELM327::warmUpsSinceCodesCleared()
{
    return (uint8_t)processPID(SERVICE_01, WARM_UPS_SINCE_CODES_CLEARED, 1, 1);
}

uint16_t ELM327::distSinceCodesCleared()
{
    return (uint16_t)processPID(SERVICE_01, DIST_TRAV_SINCE_CODES_CLEARED, 1, 2);
}

float ELM327::evapSysVapPressure()
{
    return static_cast<float>(processPID(SERVICE_01, EVAP_SYSTEM_VAPOR_PRESSURE, 1, 2, 1.0 / 4.0));
}

uint8_t ELM327::absBaroPressure()
{
    return (uint8_t)processPID(SERVICE_01, ABS_BAROMETRIC_PRESSURE, 1, 1);
}

float ELM327::catTempB1S1()
{
    return static_cast<float>(processPID(SERVICE_01, CATALYST_TEMP_BANK_1_SENSOR_1, 1, 2, 1.0 / 10.0, -40.0));
}

float ELM327::catTempB2S1()
{
    return static_cast<float>(processPID(SERVICE_01, CATALYST_TEMP_BANK_2_SENSOR_1, 1, 2, 1.0 / 10.0, -40.0));
}

float ELM327::catTempB1S2()
{
    return static_cast<float>(processPID(SERVICE_01, CATALYST_TEMP_BANK_1_SENSOR_2, 1, 2, 1.0 / 10.0, -40.0));
}

float ELM327::catTempB2S2()
{
    return static_cast<float>(processPID(SERVICE_01, CATALYST_TEMP_BANK_2_SENSOR_2, 1, 2, 1.0 / 10.0, -40.0));
}

uint32_t ELM327::supportedPIDs_41_60()
{
    processPID(SERVICE_01, SUPPORTED_PIDS_41_60, 1, 4);
    return nb_rx_state == ELM_SUCCESS ? static_cast<uint32_t>(alignedResponse(4)) : 0;
}

uint32_t ELM327::monitorDriveCycleStatus()
{
    processPID(SERVICE_01, MONITOR_STATUS_THIS_DRIVE_CYCLE, 1, 4);
    return nb_rx_state == ELM_SUCCESS ? static_cast<uint32_t>(alignedResponse(4)) : 0;
}

float ELM327::ctrlModVoltage()
{
    return static_cast<float>(processPID(SERVICE_01, CONTROL_MODULE_VOLTAGE, 1, 2, 1.0 / 1000.0));
}

float ELM327::absLoad()
{
    return static_cast<float>(processPID(SERVICE_01, ABS_LOAD_VALUE, 1, 2, 100.0 / 255.0));
}

float ELM327::commandedAirFuelRatio()
{
    return static_cast<float>(processPID(SERVICE_01, FUEL_AIR_COMMANDED_EQUIV_RATIO, 1, 2, 2.0 / 65536.0));
}

float ELM327::relativeThrottle()
{
    return static_cast<float>(processPID(SERVICE_01, RELATIVE_THROTTLE_POSITION, 1, 1, 100.0 / 255.0));
}

float ELM327::ambientAirTemp()
{
    return static_cast<float>(processPID(SERVICE_01, AMBIENT_AIR_TEMP, 1, 1, 1, -40));
}

float ELM327::absThrottlePosB()
{
    return static_cast<float>(processPID(SERVICE_01, ABS_THROTTLE_POSITION_B, 1, 1, 100.0 / 255.0));
}

float ELM327::absThrottlePosC()
{
    return static_cast<float>(processPID(SERVICE_01, ABS_THROTTLE_POSITION_C, 1, 1, 100.0 / 255.0));
}

float ELM327::absThrottlePosD()
{
    return static_cast<float>(processPID(SERVICE_01, ABS_THROTTLE_POSITION_D, 1, 1, 100.0 / 255.0));
}

float ELM327::absThrottlePosE()
{
    return static_cast<float>(processPID(SERVICE_01, ABS_THROTTLE_POSITION_E, 1, 1, 100.0 / 255.0));
}

float ELM327::absThrottlePosF()
{
    return static_cast<float>(processPID(SERVICE_01, ABS_THROTTLE_POSITION_F, 1, 1, 100.0 / 255.0));
}

float ELM327::commandedThrottleActuator()
{
    return static_cast<float>(processPID(SERVICE_01, COMMANDED_THROTTLE_ACTUATOR, 1, 1, 100.0 / 255.0));
}

uint16_t ELM327::timeRunWithMIL()
{
    return (uint16_t)processPID(SERVICE_01, TIME_RUN_WITH_MIL_ON, 1, 2);
}

uint16_t ELM327::timeSinceCodesCleared()
{
    return (uint16_t)processPID(SERVICE_01, TIME_SINCE_CODES_CLEARED, 1, 2);
}

float ELM327::maxMafRate()
{
    return static_cast<float>(processPID(SERVICE_01, MAX_MAF_RATE, 1, 1, 10.0));
}

uint8_t ELM327::fuelType()
{
    return (uint8_t)processPID(SERVICE_01, FUEL_TYPE, 1, 1);
}

float ELM327::ethanolPercent()
{
    return static_cast<float>(processPID(SERVICE_01, ETHANOL_FUEL_PERCENT, 1, 1, 100.0 / 255.0));
}

float ELM327::absEvapSysVapPressure()
{
    return static_cast<float>(processPID(SERVICE_01, ABS_EVAP_SYS_VAPOR_PRESSURE, 1, 2, 1.0 / 200.0));
}

float ELM327::evapSysVapPressure2()
{
    return static_cast<float>(processPID(SERVICE_01, EVAP_SYS_VAPOR_PRESSURE, 1, 2));
}

float ELM327::absFuelRailPressure()
{
    return static_cast<float>(processPID(SERVICE_01, FUEL_RAIL_ABS_PRESSURE, 1, 2, 10.0));
}

float ELM327::relativePedalPos()
{
    return static_cast<float>(processPID(SERVICE_01, RELATIVE_ACCELERATOR_PEDAL_POS, 1, 1, 100.0 / 255.0));
}

float ELM327::hybridBatLife()
{
    return static_cast<float>(processPID(SERVICE_01, HYBRID_BATTERY_REMAINING_LIFE, 1, 1, 100.0 / 255.0));
}

float ELM327::oilTemp()
{
    return static_cast<float>(processPID(SERVICE_01, ENGINE_OIL_TEMP, 1, 1, 1, -40.0));
}

float ELM327::fuelInjectTiming()
{
    return static_cast<float>(processPID(SERVICE_01, FUEL_INJECTION_TIMING, 1, 2, 1.0 / 128.0, -210.0));
}

float ELM327::fuelRate()
{
    return static_cast<float>(processPID(SERVICE_01, ENGINE_FUEL_RATE, 1, 2, 1.0 / 20.0));
}

uint8_t ELM327::emissionRqmts()
{
    return (uint8_t)processPID(SERVICE_01, EMISSION_REQUIREMENTS, 1, 1);
}

uint32_t ELM327::supportedPIDs_61_80()
{
    processPID(SERVICE_01, SUPPORTED_PIDS_61_80, 1, 4);
    return nb_rx_state == ELM_SUCCESS ? static_cast<uint32_t>(alignedResponse(4)) : 0;
}

float ELM327::demandedTorque()
{
    return static_cast<float>(processPID(SERVICE_01, DEMANDED_ENGINE_PERCENT_TORQUE, 1, 1, 1, -125.0));
}

float ELM327::torque()
{
    return static_cast<float>(processPID(SERVICE_01, ACTUAL_ENGINE_TORQUE, 1, 1, 1, -125.0));
}

uint16_t ELM327::referenceTorque()
{
    return static_cast<uint16_t>(processPID(SERVICE_01, ENGINE_REFERENCE_TORQUE, 1, 2));
}

uint16_t ELM327::auxSupported()
{
    return (uint16_t)processPID(SERVICE_01, AUX_INPUT_OUTPUT_SUPPORTED, 1, 2);
}

void ELM327::sendCommand(const char *cmd)
{
    nb_query_state = SEND_COMMAND;
    manualPidQuery = false;
    recBytes = 0;
    clearResponse();
    if (payload)
        payload[0] = '\0';
    if (!elm_port || !payload || !cmd || !*cmd)
    {
        nb_rx_state = ELM_NO_RESPONSE;
        return;
    }

    flushInputBuff();
    connected = false;

    // Reset the receive state ready to start receiving a response message
    nb_rx_state = ELM_GETTING_MSG;

    if (debugMode)
    {
        Serial.print(F("Sending the following command/query: "));
        Serial.println(cmd);
    }

    elm_port->print(cmd);
    elm_port->print('\r');

    // prime the timeout timer
    previousTime = millis();
}

int8_t ELM327::sendCommand_Blocking(const char *cmd)
{
    sendCommand(cmd);
    while (get_response() == ELM_GETTING_MSG) {}
    return nb_rx_state;
}

int8_t ELM327::get_response(void)
{
    return getResponse(false);
}

int8_t ELM327::getResponse(bool preserveLines)
{
    // buffer the response of the ELM327 until either the
    // end marker is read or a timeout has occurred
    // last valid idx is PAYLOAD_LEN but want to keep one free for terminating '\0'
    // so limit counter to < PAYLOAD_LEN
    if (nb_rx_state != ELM_GETTING_MSG)
        return nb_rx_state;

    if (!elm_port || !payload)
        return nb_rx_state = ELM_NO_RESPONSE;

    if (timeout())
    {
        if (debugMode)
            Serial.println(F("Command timed out"));
        return nb_rx_state = ELM_TIMEOUT;
    }

    if (!elm_port->available())
    {
        return nb_rx_state;
    }
    else
    {
        char recChar = elm_port->read();

        if (debugMode)
        {
            Serial.print(F("\tReceived char: "));
            // display each received character, make non-printables printable
            if (recChar == '\f')
                Serial.println(F("\\f"));
            else if (recChar == '\n')
                Serial.println(F("\\n"));
            else if (recChar == '\r')
                Serial.println(F("\\r"));
            else if (recChar == '\t')
                Serial.println(F("\\t"));
            else if (recChar == '\v')
                Serial.println(F("\\v"));
            // convert spaces to underscore, easier to see in debug output
            else if (recChar == ' ')
                Serial.println(F("_"));
            // display regular printable
            else
                Serial.println(recChar);
        }

        // this is the end of the OBD response
        if (recChar == '>')
        {
            if (debugMode)
                Serial.println(F("Delimiter found."));

            nb_rx_state = ELM_MSG_RXD;
        }
        else if (recChar == ' ' || (recChar != '\r' && !isprint(static_cast<unsigned char>(recChar))))
            nb_rx_state = ELM_GETTING_MSG;
        else
        {
            if (recBytes < PAYLOAD_LEN)
            {
                payload[recBytes++] = recChar;
                payload[recBytes] = '\0';
                nb_rx_state = ELM_GETTING_MSG;
            }
            else
                nb_rx_state = ELM_BUFFER_OVERFLOW;
        }
    }

    // Message is still being received (or is timing out), so exit early without doing all the other checks
    if (nb_rx_state == ELM_GETTING_MSG)
        return nb_rx_state;

    // End of response delimiter was found
    if (debugMode && nb_rx_state == ELM_MSG_RXD)
    {
        Serial.print(F("All chars received: "));
        Serial.println(payload);
    }

    if (nb_rx_state == ELM_BUFFER_OVERFLOW)
    {
        if (debugMode)
        {
            Serial.print(F("OBD receive buffer overflow (> "));
            Serial.print(PAYLOAD_LEN);
            Serial.println(F(" bytes)"));
        }
        return nb_rx_state;
    }

    // Now we have successfully received OBD response, check if the payload indicates any OBD errors
    if (strstr(payload, RESPONSE_UNABLE_TO_CONNECT) != nullptr)
    {
        if (debugMode)
            Serial.println(F("ELM responded with error \"UNABLE TO CONNECT\""));

        nb_rx_state = ELM_UNABLE_TO_CONNECT;
        return nb_rx_state;
    }

    connected = true;

    if (strstr(payload, RESPONSE_NO_DATA) != nullptr)
    {
        if (debugMode)
            Serial.println(F("ELM responded with error \"NO DATA\""));

        nb_rx_state = ELM_NO_DATA;
        return nb_rx_state;
    }

    if (strstr(payload, RESPONSE_STOPPED) != nullptr)
    {
        if (debugMode)
            Serial.println(F("ELM responded with error \"STOPPED\""));

        nb_rx_state = ELM_STOPPED;
        return nb_rx_state;
    }

    if (strstr(payload, RESPONSE_ERROR) || strchr(payload, '?'))
    {
        if (debugMode)
            Serial.println(F("ELM responded with \"ERROR\""));

        nb_rx_state = ELM_GENERAL_ERROR;
        return nb_rx_state;
    }

    // Adapter status messages can precede the ECU data.
    const char *data = payload;
    while (*data)
    {
        if (*data == '\r')
            ++data;
        else if (strncmp(data, "SEARCHING...", 12) == 0)
            data += 12;
        else if (strncmp(data, "BUSINIT:OK", 10) == 0)
            data += 10;
        else
            break;
    }
    if (data != payload)
        memmove(payload, data, strlen(data) + 1);

    nb_rx_state = ELM_SUCCESS;
    if (manualPidQuery)
        for (char *digit = payload; *digit; ++digit)
            *digit = static_cast<char>(toupper(static_cast<unsigned char>(*digit)));
    if (recBytes >= 6 && isxdigit(payload[0]) && isxdigit(payload[1]) &&
        isxdigit(payload[2]) && payload[3] == '\r' && strchr(payload + 4, ':'))
        parseMultiLineResponse();
    else if (!preserveLines && !manualPidQuery)
        removeChar(payload, "\r");
    recBytes = static_cast<uint16_t>(strlen(payload));
    if (!recBytes && nb_rx_state == ELM_SUCCESS)
        nb_rx_state = ELM_NO_RESPONSE;
    return nb_rx_state;
}

void ELM327::parseMultiLineResponse()
{
    size_t expectedChars = 0;
    size_t copiedChars = 0;
    uint8_t frame = 0;
    if (!payload)
    {
        nb_rx_state = ELM_NO_RESPONSE;
        return;
    }

    for (const char *line = payload; *line; )
    {
        const char *cr = strchr(line, '\r');
        const char *end = cr ? cr : line + strlen(line);

        if (!expectedChars && end - line == 3 &&
            isxdigit(line[0]) && isxdigit(line[1]) && isxdigit(line[2]))
        {
            // ELM327 format uses a three-digit hex byte count before the frames.
            expectedChars = strtoul(line, nullptr, 16) * 2;
            if (expectedChars > PAYLOAD_LEN)
            {
                nb_rx_state = ELM_BUFFER_OVERFLOW;
                return;
            }
        }
        else if (expectedChars && line != end)
        {
            const char *colon = static_cast<const char *>(memchr(line, ':', end - line));
            if (!colon || colon != line + 1 || !isxdigit(line[0]) ||
                ctoi(toupper(static_cast<unsigned char>(line[0]))) != frame)
                break;

            frame = (frame + 1) & 0xF;
            const char *data = colon + 1;
            size_t count = end - data;
            if (count > expectedChars - copiedChars)
                count = expectedChars - copiedChars;

            size_t valid = 0;
            while (valid < count && isxdigit(data[valid]))
                ++valid;
            if (valid != count)
                break;

            // The output stays behind the input because frame labels and CRs are omitted.
            memmove(payload + copiedChars, data, count);
            copiedChars += count;
            if (copiedChars == expectedChars)
            {
                payload[copiedChars] = '\0';
                recBytes = static_cast<uint16_t>(copiedChars);
                nb_rx_state = ELM_SUCCESS;
                return;
            }
        }

        if (!cr)
            break;
        line = cr + 1;
    }

    payload[0] = '\0';
    recBytes = 0;
    nb_rx_state = ELM_GARBAGE;
}

void ELM327::clearResponse()
{
    response = 0;
    numPayChars = 0;
    responseByte_0 = responseByte_1 = responseByte_2 = responseByte_3 = 0;
    responseByte_4 = responseByte_5 = responseByte_6 = responseByte_7 = 0;
}

uint64_t ELM327::findResponse()
{
    clearResponse();
    if (!payload || nb_rx_state != ELM_SUCCESS)
        return 0;
    if (!manualPidQuery || !query[0])
    {
        nb_rx_state = ELM_GARBAGE;
        return 0;
    }

    char header[7] = {};
    constexpr char hex[] = "0123456789ABCDEF";
    header[0] = hex[(ctoi(query[0]) + 4) & 0xF];
    header[1] = query[1];
    if (longQuery)
        memcpy(header + 2, query + 2, 4);
    else if (isMode0x22Query)
    {
        header[2] = '0';
        header[3] = '0';
        memcpy(header + 4, query + 2, 2);
    }
    else
        memcpy(header + 2, query + 2, 2);

    if (debugMode)
    {
        Serial.print(F("Expected response header: "));
        Serial.println(header);
    }

    const size_t headerLength = strlen(header);
    const char *match = strstr(payload, header);
    while (match && match != payload && match[-1] != '\r')
        match = strstr(match + 1, header);
    if (!match)
    {
        nb_rx_state = ELM_GARBAGE;
        return 0;
    }

    const char *data = match + headerLength;
    const char *end = strchr(data, '\r');
    const size_t length = end ? static_cast<size_t>(end - data) : strlen(data);
    if (length == 0 || length > sizeof(response) * 2 || length % 2 != 0)
    {
        nb_rx_state = ELM_GARBAGE;
        return 0;
    }

    uint64_t decoded = 0;
    for (size_t i = 0; i < length; ++i)
    {
        const unsigned char digit = data[i];
        if (!isxdigit(digit))
        {
            nb_rx_state = ELM_GARBAGE;
            return 0;
        }
        decoded = (decoded << 4) | ctoi(toupper(digit));
    }

    response = decoded;
    numPayChars = static_cast<uint8_t>(length);
    responseByte_0 = response & 0xFF;
    responseByte_1 = (response >> 8) & 0xFF;
    responseByte_2 = (response >> 16) & 0xFF;
    responseByte_3 = (response >> 24) & 0xFF;
    responseByte_4 = (response >> 32) & 0xFF;
    responseByte_5 = (response >> 40) & 0xFF;
    responseByte_6 = (response >> 48) & 0xFF;
    responseByte_7 = (response >> 56) & 0xFF;
    return response;
}

void ELM327::printError()
{
    Serial.print(F("Received: "));
    Serial.println(payload ? payload : "");

    if (nb_rx_state == ELM_SUCCESS)
        Serial.println(F("ELM_SUCCESS"));
    else if (nb_rx_state == ELM_NO_RESPONSE)
        Serial.println(F("ERROR: ELM_NO_RESPONSE"));
    else if (nb_rx_state == ELM_BUFFER_OVERFLOW)
        Serial.println(F("ERROR: ELM_BUFFER_OVERFLOW"));
    else if (nb_rx_state == ELM_UNABLE_TO_CONNECT)
        Serial.println(F("ERROR: ELM_UNABLE_TO_CONNECT"));
    else if (nb_rx_state == ELM_NO_DATA)
        Serial.println(F("ERROR: ELM_NO_DATA"));
    else if (nb_rx_state == ELM_STOPPED)
        Serial.println(F("ERROR: ELM_STOPPED"));
    else if (nb_rx_state == ELM_TIMEOUT)
        Serial.println(F("ERROR: ELM_TIMEOUT"));
    else if (nb_rx_state == ELM_GARBAGE)
        Serial.println(F("ERROR: ELM_GARBAGE"));
    else if (nb_rx_state == ELM_GENERAL_ERROR)
        Serial.println(F("ERROR: ELM_GENERAL_ERROR"));
    else
        Serial.println(F("No error detected"));

    delay(100);
}

float ELM327::batteryVoltage()
{
    if (nb_query_state == SEND_COMMAND)
    {
        sendCommand(READ_VOLTAGE);
        nb_query_state = WAITING_RESP;
    }
    else if (nb_query_state == WAITING_RESP)
    {
        get_response();
        if (nb_rx_state == ELM_SUCCESS)
        {
            nb_query_state = SEND_COMMAND;         // Reset the query state machine for next command
            const char *reading = strncmp(payload, "ATRV", 4) == 0 ? payload + 4 : payload;
            char *end;
            const double voltage = strtod(reading, &end);
            if (end != reading && end[0] == 'V' && end[1] == '\0' && voltage >= 0 && voltage <= FLT_MAX)
                return static_cast<float>(voltage);

            nb_rx_state = ELM_GARBAGE;
        }
        else if (nb_rx_state != ELM_GETTING_MSG)
            nb_query_state = SEND_COMMAND; // Error or timeout, so reset the query state machine for next command
    }
    return 0.0;
}

int8_t ELM327::get_vin_blocking(char vin[])
{
    constexpr size_t vinLength = 17;
    if (!vin)
        return nb_rx_state = ELM_GARBAGE;
    vin[0] = '\0';

    sendCommand("0902");
    while (getResponse(true) == ELM_GETTING_MSG) {}
    if (nb_rx_state != ELM_SUCCESS)
        return nb_rx_state;

    const char *line = payload;
    if (strncmp(line, "0902\r", 5) == 0)
        line += 5;

    size_t written = 0;
    for (char frame = '1'; frame <= '5' && written < vinLength; ++frame)
    {
        const char *end = strchr(line, '\r');
        if (!end)
            end = line + strlen(line);
        const size_t length = end - line;
        if (length < 6 || memcmp(line, "49020", 5) != 0 || line[5] != frame)
            break;

        const char *data = line + 6;
        size_t count = vinLength;
        if (length == 14)
        {
            // Legacy protocols use five indexed lines. The first has three padding bytes.
            count = frame == '1' ? 1 : 4;
            if (frame == '1')
            {
                if (memcmp(data, "000000", 6) != 0)
                    break;
                data += 6;
            }
        }
        else if (frame != '1' || length != 6 + vinLength * 2)
            break;

        for (size_t i = 0; i < count; ++i, data += 2)
        {
            const unsigned char high = data[0];
            const unsigned char low = data[1];
            if (!isxdigit(high) || !isxdigit(low))
                break;
            const uint8_t character = (ctoi(toupper(high)) << 4) | ctoi(toupper(low));
            if (!((character >= '0' && character <= '9') ||
                  (character >= 'A' && character <= 'Z' &&
                   character != 'I' && character != 'O' && character != 'Q')))
                break;
            vin[written++] = character;
        }

        if (data != end || !*end)
            break;
        line = end + 1;
    }

    if (written != vinLength)
    {
        vin[0] = '\0';
        return nb_rx_state = ELM_GARBAGE;
    }

    vin[vinLength] = '\0';
    return nb_rx_state;
}


bool ELM327::resetDTC()
{
    sendCommand("04");
    while (getResponse(true) == ELM_GETTING_MSG) {}
    if (nb_rx_state != ELM_SUCCESS)
        return false;

    for (const char *line = payload; *line; )
    {
        const char *end = strchr(line, '\r');
        const size_t length = end ? static_cast<size_t>(end - line) : strlen(line);
        if (length == 2 && memcmp(line, "44", 2) == 0)
            return true;
        if (!end)
            break;
        line = end + 1;
    }
    nb_rx_state = ELM_GARBAGE;
    return false;
}


void ELM327::currentDTCCodes(const bool& isBlocking)
{
    if (isBlocking || nb_query_state == SEND_COMMAND)
    {
        DTC_Response.codesFound = 0;
        memset(DTC_Response.codes, 0, sizeof(DTC_Response.codes));
        sendCommand("03");
        nb_query_state = WAITING_RESP;
        if (!isBlocking)
            return;
    }

    do
    {
        getResponse(true);
    } while (isBlocking && nb_rx_state == ELM_GETTING_MSG);

    if (nb_rx_state == ELM_GETTING_MSG)
        return;

    nb_query_state = SEND_COMMAND;
    if (nb_rx_state != ELM_SUCCESS)
        return;

    bool foundResponse = false;
    bool valid = true;
    for (const char *line = payload; *line; )
    {
        const char *cr = strchr(line, '\r');
        const char *end = cr ? cr : line + strlen(line);
        const size_t length = end - line;

        if (length >= 2 && memcmp(line, "43", 2) == 0)
        {
            foundResponse = true;
            for (const char *digit = line + 2; digit != end; ++digit)
            {
                if (!isxdigit(*digit))
                {
                    valid = false;
                    break;
                }
            }
            if (!valid || length % 2 != 0)
            {
                valid = false;
                break;
            }

            const char *code = line + 2;
            size_t count = (end - code) / 4;
            if ((end - code) % 4 == 2)
            {
                // CAN responses insert a one-byte code count before the pairs.
                const size_t declared = (ctoi(toupper(code[0])) << 4) | ctoi(toupper(code[1]));
                if (declared > count)
                {
                    valid = false;
                    break;
                }
                code += 2;
                for (const char *padding = code + declared * 4; padding != end; ++padding)
                {
                    if (*padding != '0')
                        valid = false;
                }
                count = declared;
            }

            for (size_t i = 0; i < count && DTC_Response.codesFound < DTC_MAX_CODES; ++i, code += 4)
            {
                if (memcmp(code, "0000", 4) == 0)
                    continue;
                const uint8_t first = ctoi(toupper(code[0]));
                char *decoded = DTC_Response.codes[DTC_Response.codesFound++];
                decoded[0] = "PCBU"[first >> 2];
                decoded[1] = '0' + (first & 3);
                for (size_t digit = 1; digit < 4; ++digit)
                    decoded[digit + 1] = toupper(code[digit]);
            }
        }
        else if (length != 0 && !(length == 2 && memcmp(line, "03", 2) == 0))
        {
            valid = false;
            break;
        }

        if (!cr)
            break;
        line = cr + 1;
    }

    removeChar(payload, "\r");
    recBytes = static_cast<uint16_t>(strlen(payload));
    if (!foundResponse || !valid)
    {
        nb_rx_state = ELM_GARBAGE;
        DTC_Response.codesFound = 0;
        memset(DTC_Response.codes, 0, sizeof(DTC_Response.codes));
    }
}

bool ELM327::isPidSupported(uint8_t pid)
{
    if (pid == 0 || pid > 0x80)
    {
        nb_query_state = SEND_COMMAND;
        nb_rx_state = ELM_GARBAGE;
        return false;
    }

    const uint8_t base = ((pid - 1) / PID_INTERVAL_OFFSET) * PID_INTERVAL_OFFSET;
    processPID(SERVICE_01, base, 1, 4);
    return nb_rx_state == ELM_SUCCESS && ((alignedResponse(4) >> (32 - (pid - base))) & 1);
}

double ELM327::calculator_0C() {
    return (double)((static_cast<uint16_t>(response_A) << 8) | response_B)/4;
}

double ELM327::calculator_10() {
    return (double)((static_cast<uint16_t>(response_A) << 8) | response_B)/100;
}

double ELM327::calculator_14(){
    return response_A / 200.0;
}

double ELM327::calculator_1F() {
    return (double)((static_cast<uint16_t>(response_A) << 8) | response_B);
}

double ELM327::calculator_22() {
    return (double) ((static_cast<uint16_t>(response_A) << 8) | response_B) * 0.079;
}

double ELM327::calculator_23() {
    return ((static_cast<uint16_t>(response_A) << 8) | response_B) * 10.0;
}

double ELM327::calculator_32()
{
    return calculator_54() / 4.0;
}

double ELM327::calculator_3C() {
    return ((static_cast<uint16_t>(response_A) << 8) | response_B) / 10.0 - 40;
}

double ELM327::calculator_42() {
    return (double) ((static_cast<uint16_t>(response_A) << 8) | response_B) / 1000;
}

double ELM327::calculator_43() {
    return (double) ((static_cast<uint16_t>(response_A) << 8) | response_B) * (100.0 / 255.0);
}

double ELM327::calculator_44() {
    return ((double) ((static_cast<uint16_t>(response_A) << 8) | response_B) * 2.0) / 65536.0;
}

double ELM327::calculator_4F() {
    return (double) (response_A);
}

double ELM327::calculator_50() {
    return (double) (response_A * 10.0);
}

double ELM327::calculator_53() {
    return (double) ((static_cast<uint16_t>(response_A) << 8) | response_B) / 200;
}

double ELM327::calculator_54() {
    const uint16_t raw = (static_cast<uint16_t>(response_A) << 8) | response_B;
    return raw >= 0x8000u ? static_cast<int32_t>(raw) - 0x10000L : raw;
}

double ELM327::calculator_55() {
    return ((double) response_A * (100.0 / 128.0)) - 100.0;
}

double ELM327::calculator_5D() {
    return ((static_cast<uint16_t>(response_A) << 8) | response_B) / 128.0 - 210;
}

double ELM327::calculator_5E() {
    return (double) ((static_cast<uint16_t>(response_A) << 8) | response_B) / 20;
}
