## What changed

<!-- One paragraph. Say what the console expects, what the code now does, and which module owns it. -->

## Evidence

<!-- The log line, counter, sha256 or test output that proves it. Numbers without a source line are removed in review. -->

## Checks run

- [ ] No comments in source (`git diff origin/main...HEAD -- '*.c' '*.cpp' '*.h' '*.py' '*.sh' '*.yml' | grep -E '^\+\s*(//|#|/\*|\*([[:space:]]|/|$))' | grep -v -E '^\+\s*#!' | grep -v -E '^\+\s*#\s*(include|if|ifdef|ifndef|else|elif|endif|define|undef|pragma|error|line)\b'` prints nothing)
- [ ] `tools/check-language.sh` prints `no Indonesian words`
- [ ] `python3 tools/coverage.py --check`
- [ ] `make -C host check`
- [ ] Reproducible build where the module claims it (two builds, same sha256)
- [ ] Graphics change: `graphics/tests/run.sh` under Wine
- [ ] Run log attached or quoted for a behaviour change

## Notes

<!-- Anything a reviewer needs: the order of commits in a split, a measurement that surprised you, what you chose not to do. -->
