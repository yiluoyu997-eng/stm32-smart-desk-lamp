param(
    [string]$PortName = 'COM9',
    [int]$TimeoutSeconds = 6,
    [string]$ExpectedText = 'SMARTLAMP HEARTBEAT'
)

$ErrorActionPreference = 'Stop'
$serial = [System.IO.Ports.SerialPort]::new(
    $PortName,
    115200,
    [System.IO.Ports.Parity]::None,
    8,
    [System.IO.Ports.StopBits]::One
)
$serial.ReadTimeout = 250
$serial.NewLine = "`r`n"
$deadline = [DateTime]::UtcNow.AddSeconds($TimeoutSeconds)
$received = [System.Text.StringBuilder]::new()

try {
    $serial.Open()
    while ([DateTime]::UtcNow -lt $deadline) {
        try {
            [void]$received.Append($serial.ReadExisting())
        }
        catch [System.TimeoutException] {
        }

        if ($received.ToString().Contains($ExpectedText)) {
            Write-Host $received.ToString()
            Write-Host "Bring-up serial check OK on $PortName."
            exit 0
        }
        Start-Sleep -Milliseconds 100
    }

    Write-Host $received.ToString()
    throw "Did not receive '$ExpectedText' from $PortName within $TimeoutSeconds seconds."
}
finally {
    if ($serial.IsOpen) {
        $serial.Close()
    }
    $serial.Dispose()
}
