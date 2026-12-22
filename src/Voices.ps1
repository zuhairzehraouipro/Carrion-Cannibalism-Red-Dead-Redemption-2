# Windows SAPI voices. No samples from the game.
$ErrorActionPreference='Stop'
$root=Join-Path $PSScriptRoot '..\bin'
foreach($code in 'fr','en'){
    $speaker=New-Object -ComObject SAPI.SpVoice
    $token=New-Object -ComObject SAPI.SpObjectToken
    $which=if($code -eq "fr"){"TTS_MS_FR-FR_HORTENSE_11.0"}else{"TTS_MS_EN-US_ZIRA_11.0"}
    $token.SetId("HKEY_LOCAL_MACHINE\SOFTWARE\Microsoft\Speech\Voices\Tokens\$which")
    $speaker.Voice=$token
    $speaker.Rate=-2
    $audio=New-Object -ComObject SAPI.SpFileStream
    $audio.Format.Type=26
    $audio.Open((Join-Path $root "voice-$code.wav"),3,$false)
    $speaker.AudioOutputStream=$audio
    $text=if($code -eq 'fr'){"Tu te souviens de moi ? ... Je suis encore ici."}else{"Do you remember me? ... I am still here."}
    $null=$speaker.Speak($text)
    $audio.Close()
}
