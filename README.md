# FSUIPC Emulator

**Note: This is a legacy proof-of-concept project from 2016 and is now considered outdated.**

It was originally developed to demonstrate compatibility between **Falcon BMS 4.33** and **FSUIPC 4**, specifically to [allow the use of vPAR (Virtual PAR/GCA) with BMS 4.33](https://forum.falcon-bms.com/topic/6141/release-flying-par-gca-approaches-in-bms-with-vpar-fsuipcemulator).

Since its creation, both platforms have evolved significantly (Falcon BMS is now at 4.38+, FSUIPC at version 7, and MSFS 2020/2024 is the current standard). This emulator only implements the minimal set of FSUIPC offsets required for that specific 2016 use case and is not a complete FSUIPC emulation.

It is released here for historical interest and as a starting point for anyone wishing to explore BMS shared memory integration.

## How it works

This project reads flight data from Falcon BMS's shared memory and presents it through an interface compatible with FSUIPC, allowing specific utilities designed for FSX/P3D to be used with BMS.

## Build from Source

To build the project, you will need Visual Studio 2022 with the C++ desktop development workload installed.

1.  Clone the repository.
2.  Open `FSUIPCEmulator.sln` in Visual Studio.
3.  Build the solution.

## License

This project is licensed under the Apache License 2.0. See the [LICENSE](LICENSE) file for details.

## Third-Party Code

This project uses the FSUIPC SDK. The licensing terms for the FSUIPC SDK are not clearly defined for redistribution. As such, this project is released as-is, and users should be aware of any potential licensing issues related to the FSUIPC SDK components.

The `FlightData.h` file is from the Falcon BMS 4.33 shared memory examples.
