@echo off
rem Starts the agent board (if it is not running yet) and opens it in your browser.
where pythonw >nul 2>nul
if errorlevel 1 (
  echo The agent board needs Python, and Windows could not find it. Tell the Agent Manager.
  pause
  exit /b 1
)
start "" pythonw "%~dp0serve.py"
