# Security policy

## Reporting a vulnerability

Do not open a public issue for a vulnerability. Report it privately at
https://github.com/viperman1271/cppward/security/advisories/new, in English.

Include the output of `cppward --version`, your platform, the full command, the smallest
input that shows the problem, and the impact you expect.

## Scope

Examples include code execution or unintended file writes caused by a crafted source file,
`.clang-tidy` or `compile_commands.json`, and compromised release archives. Report false
positives, missed warnings and ordinary crashes as
[issues](https://github.com/viperman1271/cppward/issues).
