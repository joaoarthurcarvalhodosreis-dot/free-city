@echo off
rem Free City v1.2.27 - preparar musicas do radio do carro.
rem Coloque este arquivo e o ffmpeg.exe na pasta das suas musicas
rem (mp3/m4a/ogg/flac/wma/wav) e abra. Gera musicas\01.wav..99.wav
rem em IMA ADPCM estereo 48 kHz (~2,9 MB/min). Depois copie a pasta
rem musicas para: Xbox = ao lado do default.xex (FreeCity\musicas);
rem Android = Android\data\com.cidadelivre.game\files\musicas
setlocal EnableDelayedExpansion
where ffmpeg >nul 2>nul
if errorlevel 1 if not exist ffmpeg.exe (
  echo ERRO: ffmpeg.exe nao encontrado nesta pasta nem no PATH.
  pause
  exit /b 1
)
mkdir musicas 2>nul
set n=0
set erros=0
for %%f in (*.mp3 *.m4a *.ogg *.flac *.wma *.wav) do call :c "%%f"
echo.
echo Pronto: !n! musica(s) convertida(s) em musicas\, !erros! erro(s).
if !n! GTR 99 echo AVISO: o jogo le no maximo 99 faixas ^(01.wav..99.wav^).
pause
goto :eof
:c
if !n! GEQ 99 (
  echo Pulando %~1: limite de 99 musicas atingido.
  goto :eof
)
set /a n+=1
set num=0!n!
set num=!num:~-2!
ffmpeg -loglevel error -y -i %1 -vn -ac 2 -ar 48000 -c:a adpcm_ima_wav "musicas\!num!.wav"
if errorlevel 1 (
  echo ERRO ao converter %~1
  set /a erros+=1
  set /a n-=1
) else (
  echo !num!.wav  ^<-  %~1
)
goto :eof
