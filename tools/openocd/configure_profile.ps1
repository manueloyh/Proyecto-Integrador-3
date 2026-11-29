param([ValidateSet('P3_Debug','Local_Debug','Gateway_Debug')][string]$Configuration = 'P3_Debug')
# Generate a LOCAL GDB Hardware Debugging profile; do not connect to a target.
$ErrorActionPreference = 'Stop'
$p3RepoRoot = [System.IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..'))
$p3ProjectRoot = Join-Path $p3RepoRoot 'Software\firmware\stm32'
$p3PathsFile = Join-Path $PSScriptRoot 'tool_paths.txt'
$p3Paths = @{}
foreach ($p3Line in [System.IO.File]::ReadAllLines($p3PathsFile)) {
    $p3Pair = $p3Line.Split('=', 2)
    if ($p3Pair.Count -eq 2) { $p3Paths[$p3Pair[0]] = $p3Pair[1] }
}
foreach ($p3Key in @('OPENOCD_EXE', 'ST_SCRIPTS', 'GDB_EXE')) {
    if (-not $p3Paths.ContainsKey($p3Key) -or -not (Test-Path -LiteralPath $p3Paths[$p3Key])) {
        throw "Falta una ruta valida para $p3Key. Ejecutar find_cubeide_tools.bat."
    }
}
[xml]$p3Project = [System.IO.File]::ReadAllText((Join-Path $p3ProjectRoot '.cproject'))
$p3Config = $p3Project.SelectSingleNode("/cproject/storageModule[@moduleId='org.eclipse.cdt.core.settings']/cconfiguration[storageModule[@name='$Configuration']]")
if ($null -eq $p3Config) { throw "No existe $Configuration en el proyecto CubeIDE." }
[xml]$p3Profile = [System.IO.File]::ReadAllText((Join-Path $PSScriptRoot 'SmartHomeBridge_P3.launch.example'))
$p3Profile.SelectSingleNode("/launchConfiguration/stringAttribute[@key='org.eclipse.cdt.dsf.gdb.DEBUG_NAME']").SetAttribute('value', $p3Paths['GDB_EXE'])
$p3Profile.SelectSingleNode("/launchConfiguration/stringAttribute[@key='org.eclipse.cdt.launch.PROJECT_BUILD_CONFIG_ID_ATTR']").SetAttribute('value', $p3Config.GetAttribute('id'))
$p3ProfileName = if ($Configuration -eq 'Local_Debug') { 'smarthouse_bridge Local OpenOCD.launch' } elseif ($Configuration -eq 'Gateway_Debug') { 'smarthouse_bridge Gateway OpenOCD.launch' } else { 'smarthouse_bridge P3 OpenOCD.launch' }
$p3Elf = if ($Configuration -eq 'Local_Debug') { 'Local_Debug/smarthouse_bridge_local.elf' } elseif ($Configuration -eq 'Gateway_Debug') { 'Gateway_Debug/smarthouse_bridge_gateway.elf' } else { 'P3_Debug/smarthouse_bridge_p3.elf' }
$p3Profile.SelectSingleNode("/launchConfiguration/stringAttribute[@key='org.eclipse.cdt.launch.PROGRAM_NAME']").SetAttribute('value', $p3Elf)
if ($Configuration -eq 'Gateway_Debug') {
    $p3Init = $p3Profile.SelectSingleNode("/launchConfiguration/stringAttribute[@key='org.eclipse.cdt.debug.gdbjtag.core.initCommands']")
    if ($null -ne $p3Init) { $p3Init.SetAttribute('value', "monitor reset halt`nset breakpoint pending on") }
    $p3Run = $p3Profile.SelectSingleNode("/launchConfiguration/stringAttribute[@key='org.eclipse.cdt.debug.gdbjtag.core.runCommands']")
    if ($null -ne $p3Run) { $p3Run.SetAttribute('value', "monitor reset halt`ncompare-sections .isr_vector`ncompare-sections .text`nsource ../../tools/openocd/gateway.gdb") }
}
$p3LocalProfile = Join-Path $p3ProjectRoot $p3ProfileName
if (Test-Path -LiteralPath $p3LocalProfile) {
    $p3BackupDir = Join-Path $p3RepoRoot 'build\p3-debug-profile-backups'
    [System.IO.Directory]::CreateDirectory($p3BackupDir) | Out-Null
    $p3BackupPath = Join-Path $p3BackupDir (([guid]::NewGuid().ToString()) + '.launch')
    [System.IO.File]::Copy($p3LocalProfile, $p3BackupPath, $false)
    Write-Output 'Perfil anterior respaldado en build/p3-debug-profile-backups.'
}
$p3WriterSettings = New-Object System.Xml.XmlWriterSettings
$p3WriterSettings.Indent = $true
$p3WriterSettings.Encoding = New-Object System.Text.UTF8Encoding($false)
$p3Writer = [System.Xml.XmlWriter]::Create($p3LocalProfile, $p3WriterSettings)
try { $p3Profile.Save($p3Writer) } finally { $p3Writer.Dispose() }
Write-Output "Perfil local creado: $p3ProfileName (GDB Hardware Debugging)."
Write-Output "Destino: 127.0.0.1:3333. Compilacion: $Configuration."
Write-Output 'No se inicio OpenOCD ni se conecto/grabo ninguna placa.'