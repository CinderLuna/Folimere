# Security policy

## Supported versions

Folimere is currently in public beta. Only the latest release receives security fixes.

| Version | Supported | Notes |
| :--- | :--- | :--- |
| 0.1.x Beta | Yes | Windows 10/11 x64 only |
| Development | No | Source tree on main branch |

## Reporting a vulnerability

Do not open a public issue for security bugs.

Report potential vulnerabilities privately through either:
- GitHub Private Vulnerability Reporting: https://github.com/CinderLuna/Folimere/security/advisories/new
- Email: `security@cinderluna.com`

Include:
- A description of the issue.
- Steps to reproduce it or a minimal sample file.
- The version of Folimere and Windows used.

You will receive an acknowledgment within 48 hours. Fixes will be coordinated and released with credit in the release notes.

## Security model

Folimere is an offline desktop application. It does not run network listeners, transmit manuscript data, or connect to remote servers. All file operations remain local to your computer.
