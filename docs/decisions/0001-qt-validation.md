# 0001 — Native Qt Widgets foundation

Status: adopted; physical language/accessibility and energy qualification remain pending.

Use C++17 and Qt Widgets with QTextEdit/QTextDocument rather than building a text engine.
Folimere prioritizes offline writing, maintainable native controls and long sessions.
Representative rich-text, persistence and document-operation tests support this foundation.

Qt Widgets is not a measured battery-life conclusion. Alternative frameworks have not
been comparatively benchmarked. Revisit if actual input, accessibility, continuous editing,
large-document behavior or controlled power measurements expose unacceptable costs.
See [validation](../VALIDATION.md) for evidence required before performance claims.
