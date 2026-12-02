param([string]$Port = 'COM3')

$ErrorActionPreference = 'Stop'
$sp = New-Object System.IO.Ports.SerialPort $Port,115200,([System.IO.Ports.Parity]::None),8,([System.IO.Ports.StopBits]::One)
$sp.Handshake = [System.IO.Ports.Handshake]::None
$sp.ReadTimeout = 200
$sp.WriteTimeout = 3000
$sp.DtrEnable = $true
$sp.RtsEnable = $false
$sp.ReadBufferSize = 8192
# 28591 (Latin1) maps every byte to one char, so no data is lost on read
$sp.Encoding = [System.Text.Encoding]::GetEncoding(28591)
$sp.Open()
Start-Sleep -Milliseconds 200
$sp.DiscardInBuffer()

function Test-Payload([string]$name, [byte[]]$payload, [int]$waitMs) {
    $sp.DiscardInBuffer()
    $sp.Write($payload, 0, $payload.Length)
    $got = New-Object 'System.Collections.Generic.List[byte]'
    $deadline = (Get-Date).AddMilliseconds($waitMs)
    while ((Get-Date) -lt $deadline) {
        try { $chunk = $sp.ReadExisting() } catch { $chunk = '' }
        if ($chunk.Length -gt 0) {
            foreach ($c in $chunk.ToCharArray()) { $got.Add([byte][int]$c) }
        } else {
            Start-Sleep -Milliseconds 5
        }
        if ($got.Count -ge $payload.Length) { break }
    }
    Start-Sleep -Milliseconds 120
    try { $tail = $sp.ReadExisting() } catch { $tail = '' }
    foreach ($c in $tail.ToCharArray()) { $got.Add([byte][int]$c) }

    $same = ($got.Count -eq $payload.Length)
    if ($same) {
        for ($i = 0; $i -lt $payload.Length; $i++) {
            if ($got[$i] -ne $payload[$i]) { $same = $false; break }
        }
    }
    "{0,-14} sent={1,4} recv={2,4} byte-exact={3}" -f $name, $payload.Length, $got.Count, $same
}

# "ni hao" in UTF-8: E4 BD A0 E5 A5 BD
$nihao = [byte[]](0xE4,0xBD,0xA0,0xE5,0xA5,0xBD)

Test-Payload 'nihao-6B' $nihao 1200
Test-Payload 'nihao+CRLF-8B' ([byte[]]($nihao + 0x0D + 0x0A)) 1200

# 1000 bytes: crosses the 128-byte chunk and the 512-byte ring wrap
$unit = [byte[]]($nihao + [System.Text.Encoding]::ASCII.GetBytes('hello123 ABC'))
$long = New-Object 'System.Collections.Generic.List[byte]'
while ($long.Count -lt 1000) { foreach ($b in $unit) { $long.Add($b) } }
Test-Payload 'long-1000B' ($long.GetRange(0, 1000).ToArray()) 4000

for ($k = 1; $k -le 5; $k++) {
    Test-Payload ("burst-$k") $nihao 600
}

$sp.Close()
'CLOSED'