# ELMduino scripted Stream tests

The desktop runner and Arduino sketch use the same fixtures. The scripted
Stream checks the outgoing command before returning the corresponding bytes.
The suite needs no diagnostic adapter or vehicle.

## Desktop

From the repository root, build and run with Zig in PowerShell.

```powershell
$testExe = Join-Path $env:TEMP 'elmduino-stream-tests.exe'
zig c++ -std=c++11 -Wall -Wextra -Itests/host -Isrc src/ELMduino.cpp tests/host/main.cpp -o $testExe
if ($LASTEXITCODE -eq 0) { & $testExe }
```

With a Visual Studio Developer Command Prompt, use MSVC. Add
`/fsanitize=address /Zi` to enable AddressSanitizer.

```bat
cl /nologo /EHsc /std:c++14 /W3 /Itests/host /Isrc /Fo"%TEMP%\\" /Fe"%TEMP%\elmduino-stream-tests.exe" src\ELMduino.cpp tests\host\main.cpp
"%TEMP%\elmduino-stream-tests.exe"
```

With GCC or Clang, use the same source files and include paths as for Zig.
Pass a case name, such as `rpm` or `initialize`, to run just that case. The
desktop runner returns a nonzero exit code for a failed or unknown case.

## Teensy 4.1

Open `ScriptedStream/ScriptedStream.ino` with the Teensy core installed. Select
Teensy 4.1 with USB Type set to Serial. After uploading, send a lowercase `t`
on the USB serial monitor. The sketch reports each case and ends with
`PASS suite` or `FAIL suite`.

## Coverage

- Every public telemetry getter has a named fixture that checks its exact
  command, pending and terminal status, and decoded value.
- The lifecycle fixtures check the initialization command sequence, automatic
  protocol discovery, fallback, reinitialization, and invalid buffer size.
- Manual command fixtures exercise both `queryPID` overloads, raw sending and
  polling, callback and scalar conversion, timeout, error output, and input
  draining. They verify the public raw response and all eight byte fields.
- Parser fixtures cover exact capacity, overflow and recovery, out-of-order or
  incomplete numbered frames, responses longer than 255 characters, and replies
  from multiple ECUs.
- Diagnostic fixtures cover CAN and legacy VIN, malformed VIN, blocking and
  polled DTC retrieval, clear acknowledgments, invalid replies, voltage, and
  PID support interval boundaries.

These fixtures model the byte stream after the adapter's framing and protocol
handling. Adapter firmware and vehicle interoperability require a physical
setup.
