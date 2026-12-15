#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
export LAB4_ROOT="$PWD"
export DOTNET_CLI_HOME="$PWD/.cache/dotnet"
export NUGET_PACKAGES="$PWD/.cache/nuget"
export DOTNET_SKIP_FIRST_TIME_EXPERIENCE=1
export DOTNET_GENERATE_ASPNET_CERTIFICATE=false
export DOTNET_CLI_TELEMETRY_OPTOUT=1
cd dotnet
exec dotnet run -c Release -- "$@"
