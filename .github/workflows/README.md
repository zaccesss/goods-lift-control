# Workflows

| Workflow | Runs on | What it does |
| --- | --- | --- |
| [`tests.yml`](tests.yml) | Push to `main`, every pull request, by hand | Builds the firmware, tests the rules on the runner, runs the real program on a simulated Arduino Uno and lints the markdown |
