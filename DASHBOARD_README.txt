SMARTSORT LOCAL WEB DASHBOARD - WINDOWS SETUP
============================================

WHAT THIS ADDS
- Local browser dashboard at http://127.0.0.1:8765
- Keeps the existing C++17 sorting engine and all five algorithms.
- Custom benchmark runs all standard algorithms and automatically tests
  hybrid thresholds 8, 16, 24, 32, 48, 64, 96 and 128.
- Full benchmark keeps the existing dataset, input-size and threshold suites.
- Balanced Pareto recommendation excludes incorrect rows.
- Analyze a saved CSV or upload a compatible benchmark CSV.
- Local benchmark history, CSV downloads and existing Python graphs.

FIRST-TIME SETUP
1. Install Python 3.10+ and enable "Add Python to PATH".
2. Make sure g++ works in PowerShell. Your existing SmartSort C++ project
   already uses this compiler. If needed, install MinGW-w64 and add its bin
   folder to PATH.
3. Double-click SETUP_DASHBOARD.bat once. It installs pandas/matplotlib
   used by the existing graph generator.
4. Double-click "SmartSort Dashboard.vbs" to start the local app without
   keeping a terminal window open. Your browser opens automatically.
5. If the browser does not open, visit http://127.0.0.1:8765 manually.

NORMAL USE
- Double-click "SmartSort Dashboard.vbs".
- Use Overview / Run benchmark / CSV analysis / History / Graphs.
- No terminal commands are needed for normal benchmark use.
- Keep the browser open while a benchmark runs.

STOPPING
- Close the browser tab, then use Task Manager to end the dashboard's
  pythonw.exe process if you want to stop the local server.
- The dashboard only listens on 127.0.0.1 (this computer), not your LAN.

FILES AND DATA
- Existing source files remain under src/.
- CSVs and dashboard_history.json are under results/.
- Existing graph script and graph images remain under graphs/.
- The dashboard calls the existing C++ executable; it does not reimplement
  the sorting algorithms in Python or JavaScript.

NOTES
- A recommendation is specific to the dataset and size being compared.
- The balanced score gives equal weight to normalized runtime and comparisons.
- Uploaded CSV files should use SmartSort's standard column headings.
