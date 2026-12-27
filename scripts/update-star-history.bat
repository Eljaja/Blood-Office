@echo off
setlocal
set "GIT_TERMINAL_PROMPT=0"
cd /d "%~dp0.." || exit /b 1

set "PY="
where python >nul 2>nul && set "PY=python"
if not defined PY (
  where py >nul 2>nul && set "PY=py -3"
)
if not defined PY (
  echo [star-history] ERROR: Python 3 is required.
  echo [star-history] Install it from https://www.python.org/downloads/
  exit /b 1
)

%PY% -c "import PIL" >nul 2>nul
if errorlevel 1 (
  echo [star-history] Installing Pillow...
  %PY% -m pip install --disable-pip-version-check pillow || exit /b 1
)

echo [star-history] Fetching GitHub stargazers and rendering images...
%PY% scripts\star_history.py
if errorlevel 1 (
  echo [star-history] ERROR: failed to fetch star history. Check network access or GITHUB_TOKEN.
  exit /b 1
)

echo [star-history] Refreshing repository badges...
%PY% scripts\repo_badges.py
if errorlevel 1 echo [star-history] Warning: badge refresh failed; keeping existing badges.

git add docs\assets\star-history-dark.png docs\assets\star-history-light.png docs\assets\badges || exit /b 1
git diff --cached --quiet
if not errorlevel 1 (
  echo [star-history] Up to date; no commit needed.
  exit /b 0
)

echo [star-history] Star count changed; committing and pushing...
git commit -m "chore: refresh star history image and badges [skip ci]" || exit /b 1
git pull --rebase --autostash origin main
if errorlevel 1 (
  git rebase --abort >nul 2>nul
  echo [star-history] ERROR: rebase failed; commit kept locally. Resolve manually.
  exit /b 1
)
git push origin main
if errorlevel 1 (
  echo [star-history] ERROR: push failed. Check GitHub credentials.
  exit /b 1
)
echo [star-history] Pushed. GitHub caches raw images for up to 5 minutes; press Ctrl+F5 to see it immediately.
echo [star-history] Done.
exit /b 0
