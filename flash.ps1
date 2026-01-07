# flash.ps1 - Build and flash ant-nexus-fwmgr to ESP32-S3
# Usage: .\flash.ps1 [-Port COM3] [-Monitor]
#
# Requires: ESP-IDF 5.4.x installed and environment set up
# Run from ESP-IDF PowerShell or after running export.ps1

param(
    [string]$Port = "",
    [switch]$NoMonitor,
    [switch]$BuildOnly,
    [switch]$NoBuild,
    [switch]$Help
)

if ($Help) {
    Write-Host @"
Usage: .\flash.ps1 [-Port COM3] [-NoMonitor] [-BuildOnly] [-NoBuild]

Options:
  -Port       Serial port (e.g., COM3). Auto-detected if omitted.
  -NoMonitor  Don't open serial monitor after flashing (monitor is default)
  -BuildOnly  Only build, don't flash
  -NoBuild    Skip build, flash existing binary
  -Help       Show this help

Examples:
  .\flash.ps1                      # Build, flash, and monitor (default)
  .\flash.ps1 -Port COM3           # Flash to COM3 and monitor
  .\flash.ps1 -BuildOnly           # Just build
  .\flash.ps1 -NoBuild             # Flash existing binary and monitor
  .\flash.ps1 -NoMonitor           # Build and flash, no monitor
"@
    exit 0
}

# Check IDF_PATH
if (-not $env:IDF_PATH) {
    Write-Host "Error: IDF_PATH not set. Run from ESP-IDF PowerShell or run export.ps1 first." -ForegroundColor Red
    Write-Host ""
    Write-Host "To set up ESP-IDF environment:" -ForegroundColor Yellow
    Write-Host "  1. Open ESP-IDF PowerShell from Start Menu, or"
    Write-Host "  2. Run: . `$env:IDF_PATH\export.ps1"
    exit 1
}

Write-Host "ESP-IDF: $env:IDF_PATH" -ForegroundColor Cyan

# Skip build if -NoBuild
if ($NoBuild) {
    Write-Host "Skipping build (-NoBuild specified)" -ForegroundColor Yellow

    # Verify binary exists
    if (-not (Test-Path "build/ant-nexus-fwmgr.bin")) {
        Write-Host "Error: build/ant-nexus-fwmgr.bin not found. Run without -NoBuild first." -ForegroundColor Red
        exit 1
    }
} else {
    # Set target if not already set
    $targetFile = "build\.target"
    if (-not (Test-Path $targetFile)) {
        Write-Host "Setting target to esp32s3..." -ForegroundColor Yellow
        idf.py set-target esp32s3
        if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    }

    # Build
    Write-Host "Building..." -ForegroundColor Green
    idf.py build
    if ($LASTEXITCODE -ne 0) {
        Write-Host "Build failed!" -ForegroundColor Red
        exit $LASTEXITCODE
    }

    # Show size
    Write-Host ""
    Write-Host "Firmware size:" -ForegroundColor Cyan
    idf.py size

    if ($BuildOnly) {
        Write-Host "Build complete (flash skipped)." -ForegroundColor Green
        exit 0
    }
}

# Auto-detect port if not specified
if (-not $Port) {
    $ports = Get-CimInstance -ClassName Win32_SerialPort | Where-Object { $_.Description -match "USB|Serial|CP210|CH340|FTDI" }
    if ($ports) {
        $Port = $ports[0].DeviceID
        Write-Host "Auto-detected port: $Port" -ForegroundColor Yellow
    } else {
        # Try common COM ports
        $commonPorts = @("COM3", "COM4", "COM5", "COM6")
        foreach ($p in $commonPorts) {
            if (Test-Path "\\.\$p") {
                $Port = $p
                Write-Host "Found port: $Port" -ForegroundColor Yellow
                break
            }
        }
    }

    if (-not $Port) {
        Write-Host "Error: No serial port detected. Specify with -Port COM3" -ForegroundColor Red
        exit 1
    }
}

# Flash
Write-Host ""
Write-Host "Flashing to $Port..." -ForegroundColor Green
idf.py -p $Port flash
if ($LASTEXITCODE -ne 0) {
    Write-Host "Flash failed!" -ForegroundColor Red
    Write-Host ""
    Write-Host "If device is not responding, try:" -ForegroundColor Yellow
    Write-Host "  1. Hold BOOT button while plugging in USB"
    Write-Host "  2. Or hold BOOT, tap RESET, release BOOT"
    exit $LASTEXITCODE
}

Write-Host ""
Write-Host "Flash complete!" -ForegroundColor Green

# Monitor (default unless -NoMonitor)
if (-not $NoMonitor) {
    Write-Host "Opening monitor (Ctrl+] to exit)..." -ForegroundColor Cyan
    idf.py -p $Port monitor
}
