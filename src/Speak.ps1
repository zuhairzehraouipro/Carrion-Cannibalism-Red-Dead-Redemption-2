# Render the original subtitle lines locally with Windows speech.
$ErrorActionPreference='Stop'
$root=Join-Path $PSScriptRoot '..\bin\lines'
[void][IO.Directory]::CreateDirectory($root)
foreach($code in 'fr','en'){
    foreach($part in 'm','f'){
        $speaker=New-Object -ComObject SAPI.SpVoice
        $token=New-Object -ComObject SAPI.SpObjectToken
        $voice=if($code -eq 'fr'){if($part -eq 'm'){'frFR_PaulM'}else{'frFR_JulieM'}}else{if($part -eq 'm'){'enUS_DavidM'}else{'enUS_ZiraM'}}
        $token.SetId("HKEY_LOCAL_MACHINE\SOFTWARE\Microsoft\Speech_OneCore\Voices\Tokens\MSTTS_V110_$voice")
        $speaker.Voice=$token
        Write-Output $speaker.Voice.GetDescription()
        foreach($line in Get-Content -LiteralPath (Join-Path $PSScriptRoot "..\RDR2\lml\Cannibalism\languages\$code.dat") -Encoding utf8){
            if($line -notmatch '^((Vo[A-Z]\w*|Wh[0-8])) = (.+)$'){continue}
            $key=$Matches[1];$words=$Matches[3]
            if($env:CBA_NEW -and !$key.StartsWith('VoZ')){continue}
            $speaker.Rate=if($key.StartsWith('Wh') -or $key.StartsWith('VoZGhost')){-2}else{0}
            if($env:CBA_LINE -and $key -ne $env:CBA_LINE){continue}
            $audio=New-Object -ComObject SAPI.SpFileStream
            $audio.Format.Type=26
            $audio.Open((Join-Path $root "$code-$part-$key.wav"),3,$false)
            $speaker.AudioOutputStream=$audio
            $null=$speaker.Speak($words)
            $audio.Close()
        }
    }
}
