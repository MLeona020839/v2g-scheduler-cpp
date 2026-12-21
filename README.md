# V2G scheduling simulator (C++17)

Work in progress. A rule-based vehicle-to-grid charge/discharge scheduler with a GoogleTest suite that checks the schedule never breaks the rules.

## Build and test

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
./build/v2g_sim
```
