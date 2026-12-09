# Contributing to SmartBenchPSU

Thank you for helping improve this project. Safety and reproducible evidence take priority over feature count.

## Before a change

- Read `AGENTS.md`, `docs/SAFETY.md`, `docs/REQUIREMENTS.md`, `docs/HARDWARE.md`, and the relevant qualification documents.
- Keep simulator, firmware, and physical-hardware evidence separate. Never describe a simulated test as a hardware test.
- Do not add pin assignments, device registers, ratings, or protection values without a source and evidence level.
- Do not add schematics, screenshots, binary firmware, or protocol captures unless publication rights and sensitive data have been reviewed.
- Do not add an online service, paid API, or external runtime dependency without an explicit project decision.

## Development checks

For current Python simulator and local UI changes:

```sh
python3 -m compileall -q simulator tests
python3 -m unittest discover -s tests -v
node --check web/app.js
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -Ifirmware/components/safety_core/include firmware/components/safety_core/safety_core.cpp tests/cpp/test_safety_core.cpp -o /tmp/smartbenchpsu-safety-test && /tmp/smartbenchpsu-safety-test
```

Keep new tests deterministic and offline. Add fault-injection coverage for safety or transport behavior. Keep CI jobs short and use least-privilege workflow permissions.

## Pull requests

Use the PR template. State exactly what is implemented, what is deferred, how it was tested, and whether physical hardware was involved. Keep hardware changes in Draft until a reviewer has checked the evidence. Never merge or publish a release as hardware-qualified based only on CI.
