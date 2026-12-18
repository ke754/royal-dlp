param([string]$Setup = (Join-Path (Split-Path $PSScriptRoot -Parent) 'RoyalDlp-Setup.exe'))
$ErrorActionPreference = 'Stop'
Add-Type @'
using System;
using System.Runtime.InteropServices;
public static class RoyalResourceReader {
    [DllImport("kernel32", CharSet=CharSet.Unicode, SetLastError=true)]
    public static extern IntPtr LoadLibraryEx(string file, IntPtr reserved, uint flags);
    [DllImport("kernel32", SetLastError=true)]
    public static extern IntPtr FindResource(IntPtr module, IntPtr name, IntPtr type);
    [DllImport("kernel32", SetLastError=true)]
    public static extern IntPtr LoadResource(IntPtr module, IntPtr resource);
    [DllImport("kernel32")]
    public static extern IntPtr LockResource(IntPtr resource);
    [DllImport("kernel32")]
    public static extern uint SizeofResource(IntPtr module, IntPtr resource);
    [DllImport("kernel32")]
    public static extern bool FreeLibrary(IntPtr module);
}
'@
$module = [RoyalResourceReader]::LoadLibraryEx((Resolve-Path -LiteralPath $Setup).Path, [IntPtr]::Zero, 2)
if ($module -eq [IntPtr]::Zero) { throw 'Cannot open setup resources' }
try {
    $icon = [RoyalResourceReader]::FindResource($module, [IntPtr]101, [IntPtr]14)
    if ($icon -eq [IntPtr]::Zero) { throw 'Setup icon group is missing' }
    $res = [RoyalResourceReader]::FindResource($module, [IntPtr]102, [IntPtr]10)
    if ($res -eq [IntPtr]::Zero) { throw 'Setup payload is missing' }
    $size = [RoyalResourceReader]::SizeofResource($module, $res)
    $ptr = [RoyalResourceReader]::LockResource([RoyalResourceReader]::LoadResource($module, $res))
    $bytes = New-Object byte[] $size
    [Runtime.InteropServices.Marshal]::Copy($ptr, $bytes, 0, $bytes.Length)
    $reader = New-Object IO.BinaryReader (New-Object IO.MemoryStream (,$bytes))
    try {
        if ([Text.Encoding]::ASCII.GetString($reader.ReadBytes(4)) -ne 'RDL1') { throw 'Invalid payload header' }
        $count = $reader.ReadUInt32()
        $sha = [Security.Cryptography.SHA256]::Create()
        try {
            for ($i = 0; $i -lt $count; $i++) {
                $name = [Text.Encoding]::ASCII.GetString($reader.ReadBytes($reader.ReadUInt32()))
                $length = $reader.ReadUInt64()
                if ($length -gt [int]::MaxValue) { throw 'Invalid file length' }
                $data = $reader.ReadBytes([int]$length)
                if ($data.Length -ne $length) { throw "Truncated payload: $name" }
                $expected = Join-Path (Join-Path $PSScriptRoot 'stage') $name
                $actualHash = [BitConverter]::ToString($sha.ComputeHash($data))
                $expectedHash = [BitConverter]::ToString($sha.ComputeHash([IO.File]::ReadAllBytes($expected)))
                if ($actualHash -ne $expectedHash) { throw "Payload mismatch: $name" }
            }
        } finally { $sha.Dispose() }
        if ($reader.BaseStream.Position -ne $reader.BaseStream.Length) { throw 'Unexpected payload data' }
        Write-Host "Verified setup icon and $count payload files."
    } finally { $reader.Dispose() }
} finally { [void][RoyalResourceReader]::FreeLibrary($module) }
