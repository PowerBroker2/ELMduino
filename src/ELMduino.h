#pragma once
#include "Arduino.h"

//-------------------------------------------------------------------------------------//
// Protocol IDs
//-------------------------------------------------------------------------------------//
const char AUTOMATIC                  = '0';
const char SAE_J1850_PWM_41_KBAUD     = '1';
const char SAE_J1850_PWM_10_KBAUD     = '2';
const char ISO_9141_5_BAUD_INIT       = '3';
const char ISO_14230_5_BAUD_INIT      = '4';
const char ISO_14230_FAST_INIT        = '5';
const char ISO_15765_11_BIT_500_KBAUD = '6';
const char ISO_15765_29_BIT_500_KBAUD = '7';
const char ISO_15765_11_BIT_250_KBAUD = '8';
const char ISO_15765_29_BIT_250_KBAUD = '9';
const char SAE_J1939_29_BIT_250_KBAUD = 'A';
const char USER_1_CAN                 = 'B';
const char USER_2_CAN                 = 'C';

//-------------------------------------------------------------------------------------//
// PIDs (https://en.wikipedia.org/wiki/OBD-II_PIDs)
//-------------------------------------------------------------------------------------//
constexpr uint8_t SERVICE_01                       = 1;
constexpr uint8_t SERVICE_02                       = 2;
constexpr uint8_t SERVICE_03                       = 3;
constexpr uint8_t PID_INTERVAL_OFFSET              = 0x20;


constexpr uint8_t SUPPORTED_PIDS_1_20              = 0;   // 0x00 - bit encoded
constexpr uint8_t MONITOR_STATUS_SINCE_DTC_CLEARED = 1;   // 0x01 - bit encoded
constexpr uint8_t FREEZE_DTC                       = 2;   // 0x02 -
constexpr uint8_t FUEL_SYSTEM_STATUS               = 3;   // 0x03 - bit encoded
constexpr uint8_t ENGINE_LOAD                      = 4;   // 0x04 - %
constexpr uint8_t ENGINE_COOLANT_TEMP              = 5;   // 0x05 - Ãƒâ€šdegrees Celsius
constexpr uint8_t SHORT_TERM_FUEL_TRIM_BANK_1      = 6;   // 0x06 - %
constexpr uint8_t LONG_TERM_FUEL_TRIM_BANK_1       = 7;   // 0x07 - %
constexpr uint8_t SHORT_TERM_FUEL_TRIM_BANK_2      = 8;   // 0x08 - %
constexpr uint8_t LONG_TERM_FUEL_TRIM_BANK_2       = 9;   // 0x09 - %
constexpr uint8_t FUEL_PRESSURE                    = 10;  // 0x0A - kPa
constexpr uint8_t INTAKE_MANIFOLD_ABS_PRESSURE     = 11;  // 0x0B - kPa
constexpr uint8_t ENGINE_RPM                       = 12;  // 0x0C - rpm
constexpr uint8_t VEHICLE_SPEED                    = 13;  // 0x0D - km/h
constexpr uint8_t TIMING_ADVANCE                   = 14;  // 0x0E - Ãƒâ€šdegrees before TDC
constexpr uint8_t INTAKE_AIR_TEMP                  = 15;  // 0x0F - Ãƒâ€šdegrees Celsius
constexpr uint8_t MAF_FLOW_RATE                    = 16;  // 0x10 - g/s
constexpr uint8_t THROTTLE_POSITION                = 17;  // 0x11 - %
constexpr uint8_t COMMANDED_SECONDARY_AIR_STATUS   = 18;  // 0x12 - bit encoded
constexpr uint8_t OXYGEN_SENSORS_PRESENT_2_BANKS   = 19;  // 0x13 - bit encoded
constexpr uint8_t OXYGEN_SENSOR_1_A                = 20;  // 0x14 - V %
constexpr uint8_t OXYGEN_SENSOR_2_A                = 21;  // 0x15 - V %
constexpr uint8_t OXYGEN_SENSOR_3_A                = 22;  // 0x16 - V %
constexpr uint8_t OXYGEN_SENSOR_4_A                = 23;  // 0x17 - V %
constexpr uint8_t OXYGEN_SENSOR_5_A                = 24;  // 0x18 - V %
constexpr uint8_t OXYGEN_SENSOR_6_A                = 25;  // 0x19 - V %
constexpr uint8_t OXYGEN_SENSOR_7_A                = 26;  // 0x1A - V %
constexpr uint8_t OXYGEN_SENSOR_8_A                = 27;  // 0x1B - V %
constexpr uint8_t OBD_STANDARDS                    = 28;  // 0x1C - bit encoded
constexpr uint8_t OXYGEN_SENSORS_PRESENT_4_BANKS   = 29;  // 0x1D - bit encoded
constexpr uint8_t AUX_INPUT_STATUS                 = 30;  // 0x1E - bit encoded
constexpr uint8_t RUN_TIME_SINCE_ENGINE_START      = 31;  // 0x1F - sec

constexpr uint8_t SUPPORTED_PIDS_21_40             = 32;  // 0x20 - bit encoded
constexpr uint8_t DISTANCE_TRAVELED_WITH_MIL_ON    = 33;  // 0x21 - km
constexpr uint8_t FUEL_RAIL_PRESSURE               = 34;  // 0x22 - kPa
constexpr uint8_t FUEL_RAIL_GUAGE_PRESSURE         = 35;  // 0x23 - kPa
constexpr uint8_t OXYGEN_SENSOR_1_B                = 36;  // 0x24 - ratio V
constexpr uint8_t OXYGEN_SENSOR_2_B                = 37;  // 0x25 - ratio V
constexpr uint8_t OXYGEN_SENSOR_3_B                = 38;  // 0x26 - ratio V
constexpr uint8_t OXYGEN_SENSOR_4_B                = 39;  // 0x27 - ratio V
constexpr uint8_t OXYGEN_SENSOR_5_B                = 40;  // 0x28 - ratio V
constexpr uint8_t OXYGEN_SENSOR_6_B                = 41;  // 0x29 - ratio V
constexpr uint8_t OXYGEN_SENSOR_7_B                = 42;  // 0x2A - ratio V
constexpr uint8_t OXYGEN_SENSOR_8_B                = 43;  // 0x2B - ratio V
constexpr uint8_t COMMANDED_EGR                    = 44;  // 0x2C - %
constexpr uint8_t EGR_ERROR                        = 45;  // 0x2D - %
constexpr uint8_t COMMANDED_EVAPORATIVE_PURGE      = 46;  // 0x2E - %
constexpr uint8_t FUEL_TANK_LEVEL_INPUT            = 47;  // 0x2F - %
constexpr uint8_t WARM_UPS_SINCE_CODES_CLEARED     = 48;  // 0x30 - count
constexpr uint8_t DIST_TRAV_SINCE_CODES_CLEARED    = 49;  // 0x31 - km
constexpr uint8_t EVAP_SYSTEM_VAPOR_PRESSURE       = 50;  // 0x32 - Pa
constexpr uint8_t ABS_BAROMETRIC_PRESSURE          = 51;  // 0x33 - kPa
constexpr uint8_t OXYGEN_SENSOR_1_C                = 52;  // 0x34 - ratio mA
constexpr uint8_t OXYGEN_SENSOR_2_C                = 53;  // 0x35 - ratio mA
constexpr uint8_t OXYGEN_SENSOR_3_C                = 54;  // 0x36 - ratio mA
constexpr uint8_t OXYGEN_SENSOR_4_C                = 55;  // 0x37 - ratio mA
constexpr uint8_t OXYGEN_SENSOR_5_C                = 56;  // 0x38 - ratio mA
constexpr uint8_t OXYGEN_SENSOR_6_C                = 57;  // 0x39 - ratio mA
constexpr uint8_t OXYGEN_SENSOR_7_C                = 58;  // 0x3A - ratio mA
constexpr uint8_t OXYGEN_SENSOR_8_C                = 59;  // 0x3B - ratio mA
constexpr uint8_t CATALYST_TEMP_BANK_1_SENSOR_1    = 60;  // 0x3C - Ãƒâ€šdegrees Celsius
constexpr uint8_t CATALYST_TEMP_BANK_2_SENSOR_1    = 61;  // 0x3D - Ãƒâ€šdegrees Celsius
constexpr uint8_t CATALYST_TEMP_BANK_1_SENSOR_2    = 62;  // 0x3E - Ãƒâ€šdegrees Celsius
constexpr uint8_t CATALYST_TEMP_BANK_2_SENSOR_2    = 63;  // 0x3F - Ãƒâ€šdegrees Celsius

constexpr uint8_t SUPPORTED_PIDS_41_60             = 64;  // 0x40 - bit encoded
constexpr uint8_t MONITOR_STATUS_THIS_DRIVE_CYCLE  = 65;  // 0x41 - bit encoded
constexpr uint8_t CONTROL_MODULE_VOLTAGE           = 66;  // 0x42 - V
constexpr uint8_t ABS_LOAD_VALUE                   = 67;  // 0x43 - %
constexpr uint8_t FUEL_AIR_COMMANDED_EQUIV_RATIO   = 68;  // 0x44 - ratio
constexpr uint8_t RELATIVE_THROTTLE_POSITION       = 69;  // 0x45 - %
constexpr uint8_t AMBIENT_AIR_TEMP                 = 70;  // 0x46 - Ãƒâ€šdegrees Celsius
constexpr uint8_t ABS_THROTTLE_POSITION_B          = 71;  // 0x47 - %
constexpr uint8_t ABS_THROTTLE_POSITION_C          = 72;  // 0x48 - %
constexpr uint8_t ABS_THROTTLE_POSITION_D          = 73;  // 0x49 - %
constexpr uint8_t ABS_THROTTLE_POSITION_E          = 74;  // 0x4A - %
constexpr uint8_t ABS_THROTTLE_POSITION_F          = 75;  // 0x4B - %
constexpr uint8_t COMMANDED_THROTTLE_ACTUATOR      = 76;  // 0x4C - %
constexpr uint8_t TIME_RUN_WITH_MIL_ON             = 77;  // 0x4D - min
constexpr uint8_t TIME_SINCE_CODES_CLEARED         = 78;  // 0x4E - min
constexpr uint8_t MAX_VALUES_EQUIV_V_I_PRESSURE    = 79;  // 0x4F - ratio V mA kPa
constexpr uint8_t MAX_MAF_RATE                     = 80;  // 0x50 - g/s
constexpr uint8_t FUEL_TYPE                        = 81;  // 0x51 - ref table
constexpr uint8_t ETHANOL_FUEL_PERCENT             = 82;  // 0x52 - %
constexpr uint8_t ABS_EVAP_SYS_VAPOR_PRESSURE      = 83;  // 0x53 - kPa
constexpr uint8_t EVAP_SYS_VAPOR_PRESSURE          = 84;  // 0x54 - Pa
constexpr uint8_t SHORT_TERM_SEC_OXY_SENS_TRIM_1_3 = 85;  // 0x55 - %
constexpr uint8_t LONG_TERM_SEC_OXY_SENS_TRIM_1_3  = 86;  // 0x56 - %
constexpr uint8_t SHORT_TERM_SEC_OXY_SENS_TRIM_2_4 = 87;  // 0x57 - %
constexpr uint8_t LONG_TERM_SEC_OXY_SENS_TRIM_2_4  = 88;  // 0x58 - %
constexpr uint8_t FUEL_RAIL_ABS_PRESSURE           = 89;  // 0x59 - kPa
constexpr uint8_t RELATIVE_ACCELERATOR_PEDAL_POS   = 90;  // 0x5A - %
constexpr uint8_t HYBRID_BATTERY_REMAINING_LIFE    = 91;  // 0x5B - %
constexpr uint8_t ENGINE_OIL_TEMP                  = 92;  // 0x5C - Ãƒâ€šdegrees Celsius
constexpr uint8_t FUEL_INJECTION_TIMING            = 93;  // 0x5D - Ãƒâ€šdegrees
constexpr uint8_t ENGINE_FUEL_RATE                 = 94;  // 0x5E - L/h
constexpr uint8_t EMISSION_REQUIREMENTS            = 95;  // 0x5F - bit encoded

constexpr uint8_t SUPPORTED_PIDS_61_80             = 96;  // 0x60 - bit encoded
constexpr uint8_t DEMANDED_ENGINE_PERCENT_TORQUE   = 97;  // 0x61 - %
constexpr uint8_t ACTUAL_ENGINE_TORQUE             = 98;  // 0x62 - %
constexpr uint8_t ENGINE_REFERENCE_TORQUE          = 99;  // 0x63 - Nm
constexpr uint8_t ENGINE_PERCENT_TORQUE_DATA       = 100; // 0x64 - %
constexpr uint8_t AUX_INPUT_OUTPUT_SUPPORTED       = 101; // 0x65 - bit encoded

//-------------------------------------------------------------------------------------//
// AT commands (https://www.sparkfun.com/datasheets/Widgets/ELM327_AT_Commands.pdf)
//-------------------------------------------------------------------------------------//
const char * const DISP_DEVICE_DESCRIPT       = "AT @1";       // General
const char * const DISP_DEVICE_ID             = "AT @2";       // General
const char * const STORE_DEVICE_ID            = "AT @3 %s";    // General
const char * const REPEAT_LAST_COMMAND        = "AT \r";       // General
const char * const ALLOW_LONG_MESSAGES        = "AT AL";       // General
const char * const AUTOMATIC_RECEIVE          = "AT AR";       // OBD
const char * const ADAPTIVE_TIMING_OFF        = "AT AT0";      // OBD
const char * const ADAPTIVE_TIMING_AUTO_1     = "AT AT1";      // OBD
const char * const ADAPTIVE_TIMING_AUTO_2     = "AT AT2";      // OBD
const char * const DUMP_BUFFER                = "AT BD";       // OBD
const char * const BYPASS_INIT_SEQUENCE       = "AT BI";       // OBD
const char * const TRY_BAUD_DIVISOR           = "AT BRD %02d"; // General
const char * const SET_HANDSHAKE_TIMEOUT      = "AT BRT %02d"; // General
const char * const CAN_AUTO_FORMAT_OFF        = "AT CAF0";     // CAN
const char * const CAN_AUTO_FORMAT_ON         = "AT CAF1";     // CAN
const char * const CAN_EXTENDED_ADDRESS_OFF   = "AT CEA";      // CAN
const char * const USE_CAN_EXTENDED_ADDRESS   = "AT CEA %02d"; // CAN
const char * const SET_ID_FILTER              = "AT CF %s";    // CAN
const char * const CAN_FLOW_CONTROL_OFF       = "AT CFC0";     // CAN
const char * const CAN_FLOW_CONTROL_ON        = "AT CFC1";     // CAN
const char * const SET_ID_MASK                = "AT CM %s";    // CAN
const char * const SET_CAN_PRIORITY           = "AT CP %02d";  // CAN
const char * const SHOW_CAN_STATUS            = "AT CS";       // CAN
const char * const CAN_SILENT_MODE_OFF        = "AT CSM0";     // CAN
const char * const CAN_SILENT_MODE_ON         = "AT CSM1";     // CAN
const char * const CALIBRATE_VOLTAGE_CUSTOM   = "AT CV %04d";  // Volts
const char * const RESTORE_CV_TO_FACTORY      = "AT CV 0000";  // Volts
const char * const SET_ALL_TO_DEFAULTS        = "AT D";        // General
const char * const DISP_DLC_OFF               = "AT D0";       // CAN
const char * const DISP_DLC_ON                = "AT D1";       // CAN
const char * const MONITOR_FOR_DM1_MESSAGES   = "AT DM1";      // J1939
const char * const DISP_CURRENT_PROTOCOL      = "AT DP";       // OBD
const char * const DISP_CURRENT_PROTOCOL_NUM  = "AT DPN";      // OBD
const char * const ECHO_OFF                   = "AT E0";       // General
const char * const ECHO_ON                    = "AT E1";       // General
const char * const FLOW_CONTROL_SET_DATA_TO   = "AT FC SD %s"; // CAN
const char * const FLOW_CONTROL_SET_HEAD_TO   = "AT FC SH %s"; // CAN
const char * const FLOW_CONTROL_SET_MODE_TO   = "AT FC SM %c"; // CAN
const char * const FORGE_EVENTS               = "AT FE";       // General
const char * const PERFORM_FAST_INIT          = "AT FI";       // ISO
const char * const HEADERS_OFF                = "AT H0";       // OBD
const char * const HEADERS_ON                 = "AT H1";       // OBD
const char * const DISP_ID                    = "AT I";        // General
const char * const SET_ISO_BAUD_10400         = "AT IB 10";    // ISO
const char * const SET_ISO_BAUD_4800          = "AT IB 48";    // ISO
const char * const SET_ISO_BAUD_9600          = "AT IB 96";    // ISO
const char * const IFR_VAL_FROM_HEADER        = "AT IFR H";    // J1850
const char * const IFR_VAL_FROM_SOURCE        = "AT IFR S";    // J1850
const char * const IFRS_OFF                   = "AT IFR0";     // J1850
const char * const IFRS_AUTO                  = "AT IFR1";     // J1850
const char * const IFRS_ON                    = "AT IFR2";     // J1850
const char * const IREAD_IGNMON_INPUT_LEVEL   = "AT IGN";      // Other
const char * const SET_ISO_SLOW_INIT_ADDRESS  = "AT IIA %02d"; // ISO
const char * const USE_J1939_ELM_DATA_FORMAT  = "AT JE";       // J1850
const char * const J1939_HEAD_FORMAT_OFF      = "AT JHF0";     // J1850
const char * const J1939_HEAD_FORMAT_ON       = "AT JHF1";     // J1850
const char * const USE_J1939_SAE_DATA_FORMAT  = "AT JS";       // J1850
const char * const SET_J1939_TIMER_X_TO_1X    = "AT JTM1";     // J1850
const char * const SET_J1939_TIMER_X_TO_5X    = "AT JTM5";     // J1850
const char * const DISP_KEY_WORDS             = "AT KW";       // ISO
const char * const KEY_WORD_CHECKING_OFF      = "AT KW0";      // ISO
const char * const KEY_WORD_CHECKING_ON       = "AT KW1";      // ISO
const char * const LINEFEEDS_OFF              = "AT L0";       // General
const char * const LINEFEEDS_ON               = "AT L1";       // General
const char * const LOW_POWER_MODE             = "AT LP";       // General
const char * const MEMORY_OFF                 = "AT M0";       // General
const char * const MEMORY_ON                  = "AT M1";       // General
const char * const MONITOR_ALL                = "AT MA";       // OBD
const char * const MONITOR_FOR_PGN            = "AT MP %s";    // J1939
const char * const MONITOR_FOR_RECEIVER       = "AT MR %02d";  // OBD
const char * const MONITOR_FOR_TRANSMITTER    = "AT MT %02d";  // OBD
const char * const NORMAL_LENGTH_MESSAGES     = "AT NL";       // OBD
const char * const SET_PROTO_OPTIONS_AND_BAUD = "AT PB %s";    // OBD
const char * const PROTOCOL_CLOSE             = "AT PC";       // OBD
const char * const ALL_PROG_PARAMS_OFF        = "AT PP FF OFF";// PPs
const char * const ALL_PROG_PARAMS_ON         = "AT PP FF ON"; // PPs
const char * const SET_PROG_PARAM_OFF         = "AT PP %s OFF";// PPs
const char * const SET_PROG_PARAM_ON          = "AT PP %s ON"; // PPs
const char * const SET_PROG_PARAM_VAL         = "AT PP %s SV %s"; // PPs
const char * const DISP_PP_SUMMARY            = "AT PPS";      // PPs
const char * const RESPONSES_OFF              = "AT R0";       // OBD
const char * const RESPONSES_ON               = "AT R1";       // OBD
const char * const SET_RECEIVE_ADDRESS_TO     = "AT RA %02d";  // OBD
const char * const READ_STORED_DATA           = "AT RD";       // General
const char * const SEND_RTR_MESSAGE           = "AT RTR";      // CAN
const char * const READ_VOLTAGE               = "AT RV";       // Volts
const char * const PRINTING_SPACES_OFF        = "AT S0";       // OBD
const char * const PRINTING_SPACES_ON         = "AT S1";       // OBD
const char * const STORE_DATA_BYTE            = "AT SD ";      // General
const char * const SET_HEADER                 = "AT SH %s";    // OBD
const char * const PERFORM_SLOW_INIT          = "AT SI";       // ISO
const char * const SET_PROTOCOL_TO_AUTO_H_SAVE = "AT SP A%c";  // OBD
const char * const SET_PROTOCOL_TO_H_SAVE     = "AT SP %c";    // OBD
const char * const SET_PROTOCOL_TO_AUTO_SAVE  = "AT SP 00";    // OBD
const char * const SET_REC_ADDRESS            = "AT SR %02d";  // OBD
const char * const SET_STANDARD_SEARCH_ORDER  = "AT SS";       // OBD
const char * const SET_TIMEOUT_TO_H_X_4MS     = "AT ST %02X";  // OBD
const char * const SET_WAKEUP_TO_H_X_20MS     = "AT SW %02d";  // ISO
const char * const SET_TESTER_ADDRESS_TO      = "AT TA %02d";  // OBD
const char * const TRY_PROT_H_AUTO_SEARCH     = "AT TP A%c";   // OBD
const char * const TRY_PROT_H                 = "AT TP %c";    // OBD
const char * const VARIABLE_DLC_OFF           = "AT V0";       // CAN
const char * const VARIABLE_DLC_ON            = "AT V1";       // CAN
const char * const SET_WAKEUP_MESSAGE         = "AT WM";       // ISO
const char * const WARM_START                 = "AT WS";       // General
const char * const RESET_ALL                  = "AT Z";        // General

//-------------------------------------------------------------------------------------//
// Class constants
//-------------------------------------------------------------------------------------//
constexpr float  KPH_MPH_CONVERT       = 0.6213711922f;
constexpr int8_t QUERY_LEN             = 9;
constexpr int8_t ELM_SUCCESS           = 0;
constexpr int8_t ELM_NO_RESPONSE       = 1;
constexpr int8_t ELM_BUFFER_OVERFLOW   = 2;
constexpr int8_t ELM_GARBAGE           = 3;
constexpr int8_t ELM_UNABLE_TO_CONNECT = 4;
constexpr int8_t ELM_NO_DATA           = 5;
constexpr int8_t ELM_STOPPED           = 6;
constexpr int8_t ELM_TIMEOUT           = 7;
constexpr int8_t ELM_GETTING_MSG       = 8;
constexpr int8_t ELM_MSG_RXD           = 9;
constexpr int8_t ELM_GENERAL_ERROR     = -1;
constexpr uint8_t DTC_CODE_LEN         = 6;
constexpr uint8_t DTC_MAX_CODES        = 16;

const char * const RESPONSE_OK                = "OK";
const char * const RESPONSE_UNABLE_TO_CONNECT = "UNABLETOCONNECT";
const char * const RESPONSE_NO_DATA           = "NODATA";
const char * const RESPONSE_STOPPED           = "STOPPED";
const char * const RESPONSE_ERROR             = "ERROR";

// Non-blocking (NB) command states
typedef enum { SEND_COMMAND,
               WAITING_RESP,
               RESPONSE_RECEIVED,
               DECODED_OK,
               ERROR } obd_cmd_states;

/**
 * @brief ELM327 adapter driver with blocking commands and polled OBD telemetry.
 *
 * The caller owns the Stream and must keep it alive while in use. Each driver
 * owns its receive buffer. Use one operation at a time per instance.
 * Poll a telemetry getter with the same arguments until nb_rx_state changes
 * from ELM_GETTING_MSG. A zero reading is meaningful only with ELM_SUCCESS.
 */
class ELM327
{
public:
    /// Construct an inactive driver. Call begin() to attach a stream.
    ELM327() = default;
    ELM327(const ELM327 &) = delete;
    ELM327 &operator=(const ELM327 &) = delete;

    Stream* elm_port = nullptr; ///< Active stream owned by the caller.

    bool connected = false; ///< Whether the latest command received a prompt without an unable-to-connect error.
    bool specifyNumResponses = true; ///< Append the requested count to formatted diagnostic commands.
    bool debugMode = false; ///< Enable diagnostic output on Serial.
    char* payload = nullptr; ///< Library-owned, NUL-terminated receive buffer. Its contents change on the next command.
    uint16_t PAYLOAD_LEN = 0; ///< Capacity of payload excluding its terminator.
    int8_t nb_rx_state = ELM_GETTING_MSG; ///< Receive status for the current operation.
    uint64_t response = 0; ///< Latest decoded PID data, accumulated most significant byte first.
    uint16_t recBytes = 0; ///< Number of retained characters in payload.
    uint8_t numPayChars = 0; ///< Number of hexadecimal data digits decoded into response.
    uint16_t timeout_ms = 0; ///< Host-side command deadline in milliseconds.
    byte responseByte_0 = 0; ///< Raw response byte at index 0, counted from the least significant byte.
    byte responseByte_1 = 0; ///< Raw response byte at index 1, counted from the least significant byte.
    byte responseByte_2 = 0; ///< Raw response byte at index 2, counted from the least significant byte.
    byte responseByte_3 = 0; ///< Raw response byte at index 3, counted from the least significant byte.
    byte responseByte_4 = 0; ///< Raw response byte at index 4, counted from the least significant byte.
    byte responseByte_5 = 0; ///< Raw response byte at index 5, counted from the least significant byte.
    byte responseByte_6 = 0; ///< Raw response byte at index 6, counted from the least significant byte.
    byte responseByte_7 = 0; ///< Raw response byte at index 7, counted from the least significant byte.


    /// Result of a stored diagnostic trouble code request.
    struct dtcResponse {
        uint8_t codesFound = 0; ///< Number of stored entries, up to DTC_MAX_CODES.
        char    codes[DTC_MAX_CODES][DTC_CODE_LEN] = {}; ///< NUL-terminated five-character trouble codes.
    } DTC_Response; ///< Result from the latest currentDTCCodes() request.

    /**
     * @brief Allocate the receive buffer and initialize the adapter.
     * @param stream Stream already opened by the caller.
     * @param debug Enable diagnostic output on Serial.
     * @param timeout Command deadline in milliseconds.
     * @param protocol ELM327 protocol digit or letter. Use '0' for automatic selection.
     * @param payloadLen Receive capacity in characters, excluding the NUL terminator.
     * @param dataTimeout Adapter timeout in milliseconds, encoded in 4 ms units.
     * Zero selects the adapter's default.
     * @return Whether adapter initialization succeeded.
     */
    bool begin(Stream& stream, const bool& debug = false, const uint16_t& timeout = 1000, const char& protocol = '0', const uint16_t& payloadLen = 128, const byte& dataTimeout = 0);
    /// Release the library-owned receive buffer.
    ~ELM327();
    /**
     * @brief Reset and configure the adapter using the stream and buffer from begin().
     * @param protocol ELM327 protocol selector. Use '0' for automatic selection.
     * @param dataTimeout Adapter timeout in milliseconds, rounded down to 4 ms units.
     * Zero selects the adapter's default.
     * @return Whether the adapter accepted the selected configuration.
     */
    bool initializeELM(const char& protocol = '0', const byte& dataTimeout = 0);
    /// Drain bytes that are currently available on the stream.
    void flushInputBuff();
    /// Decode the first matching line for the last queryPID() into response and responseByte_0 through responseByte_7.
    uint64_t findResponse();
    /**
     * @brief Send a diagnostic request and save the expected response header.
     * @param service Diagnostic service byte.
     * @param pid One- or two-byte parameter identifier.
     * @param num_responses Requested adapter response count, appended if enabled.
     */
    void queryPID(const uint8_t& service, const uint16_t& pid, const uint8_t& num_responses = 1);
    /// Send a raw PID command and save its header. Use the numeric overload for ambiguous PID lengths.
    void queryPID(char queryStr[]);
    /**
     * @brief Start or poll a diagnostic request.
     * @param service Diagnostic service byte.
     * @param pid One- or two-byte parameter identifier.
     * @param num_responses Requested adapter response count.
     * @param numExpectedBytes Number of data bytes for conversion (1 through 8).
     * @param scaleFactor Linear multiplier when no built-in calculator applies.
     * @param bias Linear offset when no built-in calculator applies.
     * @return Converted reading on ELM_SUCCESS, or zero while waiting or on failure.
     */
    double processPID(const uint8_t& service, const uint16_t& pid, const uint8_t& num_responses, const uint8_t& numExpectedBytes, const double& scaleFactor = 1, const float& bias = 0);
    /// Send a command followed by carriage return and start the receive deadline.
    void sendCommand(const char *cmd);
    /// Send a command, wait for the prompt or an error, and return its ELM status.
    int8_t sendCommand_Blocking(const char *cmd);
    /// Poll one input character and return the current ELM receive status. Terminal status persists until the next command.
    int8_t get_response();
    /// Return whether the current command deadline has elapsed.
    bool timeout();
    /// Convert the raw data to the requested width and apply scale and bias. Return zero for an invalid width.
    double conditionResponse(const uint8_t& numExpectedBytes, const double& scaleFactor = 1, const double& bias = 0);
    /// Call a response converter. Return zero when the function pointer is null.
    double conditionResponse(double (*func)());
    /// Return the built-in Mode 01 calculator or null. Oxygen sensor calculators
    /// return voltage for PIDs 0x14 through 0x1B and equivalence ratio for wideband PIDs.
    /// Callbacks use data from the latest converted PID and share storage across instances.
    double (*selectCalculator(uint16_t pid))();
    /// Poll the DC voltage measured at the adapter, in volts.
    float  batteryVoltage(void);
    /**
     * @brief Read and decode the vehicle identification number synchronously.
     * @param[out] vin Writable array of at least 18 bytes for the 17 characters and NUL.
     * @return ELM receive status. A writable output is empty on error.
     */
    int8_t get_vin_blocking(char vin[]);
    /// Clear diagnostic trouble codes synchronously. Obtain user confirmation before calling this method.
    bool   resetDTC();
    /// Read stored trouble codes into DTC_Response. With isBlocking false, poll until nb_rx_state is terminal.
    void   currentDTCCodes(const bool& isBlocking = true);
    /// Poll support for a Mode 01 PID from 0x01 through 0x80. Check nb_rx_state to distinguish false from pending or failed.
    bool   isPidSupported(uint8_t pid);
    /// Assemble numbered CAN frames in payload in place and update recBytes and nb_rx_state.
    void parseMultiLineResponse();

    /// Poll the bitmap for Mode 01 PIDs 0x01 through 0x20. The first PID is the most significant bit.
    uint32_t supportedPIDs_1_20();

    /// Poll the MIL, trouble-code count, and monitor readiness bit fields since codes were cleared.
    uint32_t monitorStatus();
    /// Poll the raw trouble code that triggered the freeze frame.
    uint16_t freezeDTC();
    /// Poll the two fuel-system status bytes as a packed value.
    uint16_t fuelSystemStatus();
    /// Poll the current engine load in percent.
    float    engineLoad();
    /// Poll the current engine coolant temp in degrees Celsius.
    float    engineCoolantTemp();
    /// Poll short-term fuel trim for bank 1, in percent.
    float    shortTermFuelTrimBank_1();
    /// Poll long-term fuel trim for bank 1, in percent.
    float    longTermFuelTrimBank_1();
    /// Poll short-term fuel trim for bank 2, in percent.
    float    shortTermFuelTrimBank_2();
    /// Poll long-term fuel trim for bank 2, in percent.
    float    longTermFuelTrimBank_2();
    /// Poll fuel pressure in kPa.
    float    fuelPressure();
    /// Poll intake manifold absolute pressure in kPa.
    uint8_t  manifoldPressure();
    /// Poll engine speed in revolutions per minute.
    float    rpm();
    /// Poll vehicle speed in km/h.
    int32_t  kph();
    /// Poll vehicle speed in mph.
    float    mph();
    /// Poll timing advance in degrees before Top Dead Center (TDC).
    float    timingAdvance();
    /// Poll intake air temperature in degrees Celsius.
    float    intakeAirTemp();
    /// Poll mass air flow in g/s.
    float    mafRate();
    /// Poll throttle position in percent.
    float    throttle();
    /// Poll commanded secondary air status.
    uint8_t  commandedSecAirStatus();
    /// Poll oxygen sensor presence for two banks with four sensors per bank.
    uint8_t  oxygenSensorsPresent_2banks();
    /// Poll the OBD compliance code.
    uint8_t  obdStandards();
    /// Poll oxygen sensor presence for four banks with two sensors per bank.
    uint8_t  oxygenSensorsPresent_4banks();
    /// Poll Power Take Off (PTO) status.
    bool     auxInputStatus();
    /// Poll run time since engine start in s.
    uint16_t runTime();


    /// Poll the bitmap for Mode 01 PIDs 0x21 through 0x40. The first PID is the most significant bit.
    uint32_t supportedPIDs_21_40();

    /// Poll distance traveled with malfunction indicator lamp (MIL) on in km.
    uint16_t distTravelWithMIL();
    /// Poll fuel Rail Pressure (relative to manifold vacuum) in kPa.
    float    fuelRailPressure();
    /// Poll fuel Rail Gauge Pressure (diesel, or gasoline direct injection) in kPa.
    float    fuelRailGuagePressure();
    /// Poll commanded Exhaust Gas Recirculation (EGR) in percent.
    float    commandedEGR();
    /// Poll Exhaust Gas Recirculation (EGR) error in percent.
    float    egrError();
    /// Poll commanded evaporative purge in percent.
    float    commandedEvapPurge();
    /// Poll fuel tank level input in percent.
    float    fuelLevel();
    /// Poll num warm-ups since codes cleared.
    uint8_t  warmUpsSinceCodesCleared();
    /// Poll distance traveled since codes cleared in km.
    uint16_t distSinceCodesCleared();
    /// Poll evap. system vapor pressure in Pa.
    float    evapSysVapPressure();
    /// Poll absolute barometric pressure in kPa.
    uint8_t  absBaroPressure();
    /// Poll catalyst temperature at bank 1, sensor 1, in degrees Celsius.
    float    catTempB1S1();
    /// Poll catalyst temperature at bank 2, sensor 1, in degrees Celsius.
    float    catTempB2S1();
    /// Poll catalyst temperature at bank 1, sensor 2, in degrees Celsius.
    float    catTempB1S2();
    /// Poll catalyst temperature at bank 2, sensor 2, in degrees Celsius.
    float    catTempB2S2();

    /// Poll the bitmap for Mode 01 PIDs 0x41 through 0x60. The first PID is the most significant bit.
    uint32_t supportedPIDs_41_60();

    /// Poll monitor readiness bit fields for the current drive cycle.
    uint32_t monitorDriveCycleStatus();
    /// Poll control module voltage in V.
    float    ctrlModVoltage();
    /// Poll absolute load value in percent.
    float    absLoad();
    /// Poll commanded air-fuel equivalence ratio.
    float    commandedAirFuelRatio();
    /// Poll relative throttle position in percent.
    float    relativeThrottle();
    /// Poll ambient air temperature in degrees Celsius.
    float    ambientAirTemp();
    /// Poll absolute throttle position B in percent.
    float    absThrottlePosB();
    /// Poll absolute throttle position C in percent.
    float    absThrottlePosC();
    /// Poll absolute throttle position D in percent.
    float    absThrottlePosD();
    /// Poll absolute throttle position E in percent.
    float    absThrottlePosE();
    /// Poll absolute throttle position F in percent.
    float    absThrottlePosF();
    /// Poll commanded throttle actuator in percent.
    float    commandedThrottleActuator();
    /// Poll time run with MIL on in min.
    uint16_t timeRunWithMIL();
    /// Poll time since trouble codes cleared in min.
    uint16_t timeSinceCodesCleared();
    /// Poll maximum value for air flow rate from mass air flow sensor in g/s.
    float    maxMafRate();
    /// Poll the SAE fuel type code.
    uint8_t  fuelType();
    /// Poll ethanol fuel in percent.
    float    ethanolPercent();
    /// Poll absolute evap. system vapor pressure in kPa.
    float    absEvapSysVapPressure();
    /// Poll evap. system vapor pressure in Pa.
    float    evapSysVapPressure2();
    /// Poll absolute fuel rail pressure in kPa.
    float    absFuelRailPressure();
    /// Poll relative accelerator pedal position in percent.
    float    relativePedalPos();
    /// Poll hybrid battery pack remaining life in percent.
    float    hybridBatLife();
    /// Poll engine oil temperature in degrees Celsius.
    float    oilTemp();
    /// Poll fuel injection timing in degrees.
    float    fuelInjectTiming();
    /// Poll engine fuel rate in L/h.
    float    fuelRate();
    /// Poll emission requirements to which vehicle is designed.
    uint8_t  emissionRqmts();


    /// Poll the bitmap for Mode 01 PIDs 0x61 through 0x80. The first PID is the most significant bit.
    uint32_t supportedPIDs_61_80();

    /// Poll driver's demanded engine torque in percent.
    float    demandedTorque();
    /// Poll actual engine torque in percent.
    float    torque();
    /// Poll engine reference torque in N m.
    uint16_t referenceTorque();
    /// Poll auxiliary input/output supported.
    uint16_t auxSupported();
    /// Print the buffered payload and current ELM status to Serial.
    void     printError();




private:
    char        query[QUERY_LEN] = { '\0' };
    bool        longQuery = false;
    bool        isMode0x22Query = false;
    uint32_t    previousTime = 0;
    bool        manualPidQuery = false;

    void clearResponse();
    uint64_t alignedResponse(uint8_t numExpectedBytes) const;

    static double calculator_0C();
    static double calculator_10();
    static double calculator_14();
    static double calculator_1F();
    static double calculator_22();
    static double calculator_23();
    static double calculator_32();
    static double calculator_3C();
    static double calculator_42();
    static double calculator_43();
    static double calculator_44();
    static double calculator_4F();
    static double calculator_50();
    static double calculator_53();
    static double calculator_54();
    static double calculator_55();
    static double calculator_5D();
    static double calculator_5E();

    obd_cmd_states nb_query_state = SEND_COMMAND; // Non-blocking query state

    void    formatQueryArray(const uint8_t&  service,
                             const uint16_t& pid,
                             const uint8_t&  num_responses);

    int8_t   getResponse(bool preserveLines);
    uint8_t  ctoi(uint8_t value);
    void    removeChar(char *from, const char *remove);
};
