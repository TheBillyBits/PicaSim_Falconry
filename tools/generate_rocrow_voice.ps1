<#
Regenerates a single FalconryRC spoken call-out as headerless 16-bit PCM mono/22050Hz raw
(matching the format AudioManager::Sound expects - see AudioManager.cpp).

Originally these three call-outs were synthesised with Windows SAPI (es-ES, "Microsoft Helena
Desktop") - see the commit that added the spoken call-outs. This script reproduces that pipeline
for one line at a time, so a single mispronounced word can be fixed without touching the others.

Usage:
    powershell -File tools/generate_rocrow_voice.ps1 -Text "..." -OutFile "data/SystemData/Audio/....raw" [-Pronounce word=ipa[,word=ipa...]] [-TrimSilence]

-Pronounce overrides the pronunciation of specific words using IPA (International Phonetic
Alphabet), via SpeechSynthesizer's PromptBuilder.AppendTextWithPronunciation. This bypasses
whatever grapheme-to-phoneme/lexicon quirk causes a mispronunciation, regardless of its cause.

-TrimSilence cuts the silence SAPI leaves before and after the words (keeping a few milliseconds),
for short call-outs that have to fit one after another - e.g. the Capture countdown, one number a second.

OutFile is best given as an absolute path: .NET writes it relative to its own current directory.
#>
param(
    [Parameter(Mandatory=$true)][string]$Text,
    [Parameter(Mandatory=$true)][string]$OutFile,
    [string]$Pronounce = "",
    [string]$Voice = "Microsoft Helena Desktop",
    [switch]$TrimSilence
)

Add-Type -AssemblyName System.Speech

$synth = New-Object System.Speech.Synthesis.SpeechSynthesizer
$synth.SelectVoice($Voice)
$synth.Rate = 0
$synth.Volume = 100

$builder = New-Object System.Speech.Synthesis.PromptBuilder

# Split $Text on each overridden word (case-insensitive whole-word match) and splice in the
# phonetic override for it, so only that word bypasses normal pronunciation.
$overrides = @{}
if ($Pronounce -ne "") {
    foreach ($pair in $Pronounce -split ",") {
        $kv = $pair -split "=", 2
        $overrides[$kv[0]] = $kv[1]
    }
}

$pattern = if ($overrides.Count -gt 0) { '(' + (($overrides.Keys | ForEach-Object { [regex]::Escape($_) }) -join '|') + ')' } else { $null }
$pos = 0
if ($pattern) {
    foreach ($m in [regex]::Matches($Text, $pattern, [System.Text.RegularExpressions.RegexOptions]::IgnoreCase)) {
        if ($m.Index -gt $pos) {
            $builder.AppendText($Text.Substring($pos, $m.Index - $pos))
        }
        $builder.AppendTextWithPronunciation($m.Value, $overrides[$m.Value.ToLower()])
        $pos = $m.Index + $m.Length
    }
}
if ($pos -lt $Text.Length) {
    $builder.AppendText($Text.Substring($pos))
}

$format = New-Object System.Speech.AudioFormat.SpeechAudioFormatInfo(22050, [System.Speech.AudioFormat.AudioBitsPerSample]::Sixteen, [System.Speech.AudioFormat.AudioChannel]::Mono)

$tempWav = [System.IO.Path]::GetTempFileName() + ".wav"
$synth.SetOutputToWaveFile($tempWav, $format)
$synth.Speak($builder)
$synth.SetOutputToNull()

# Strip the WAV header (44 bytes for this simple PCM format) to get headerless raw PCM
$bytes = [System.IO.File]::ReadAllBytes($tempWav)
$pcm = New-Object byte[] ($bytes.Length - 44)
[System.Array]::Copy($bytes, 44, $pcm, 0, $pcm.Length)

if ($TrimSilence) {
    # Find the first and last 16-bit samples louder than the threshold, and keep just a little either side
    $threshold = 300
    $padding = [int](0.03 * 22050)
    $numSamples = [int]($pcm.Length / 2)
    $first = 0
    while ($first -lt $numSamples -and [math]::Abs([System.BitConverter]::ToInt16($pcm, $first * 2)) -le $threshold) { $first++ }
    $last = $numSamples - 1
    while ($last -gt $first -and [math]::Abs([System.BitConverter]::ToInt16($pcm, $last * 2)) -le $threshold) { $last-- }
    $first = [math]::Max(0, $first - $padding)
    $last = [math]::Min($numSamples - 1, $last + $padding)
    $trimmed = New-Object byte[] (($last - $first + 1) * 2)
    [System.Array]::Copy($pcm, $first * 2, $trimmed, 0, $trimmed.Length)
    $pcm = $trimmed
}

[System.IO.File]::WriteAllBytes($OutFile, $pcm)
Remove-Item $tempWav

Write-Host "Wrote $OutFile ($($pcm.Length) bytes, $([math]::Round($pcm.Length / 2 / 22050, 2))s)"
