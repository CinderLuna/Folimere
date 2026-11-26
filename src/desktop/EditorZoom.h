// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#ifndef FOLIMERE_DESKTOP_EDITORZOOM_H
#define FOLIMERE_DESKTOP_EDITORZOOM_H
class QTextDocument;
namespace folimere
{
// Layout device only: does not alter document fonts, HTML or the undo stack.
void applyEditorZoom(QTextDocument *document, int percent, int dpiX, int dpiY);
} // namespace folimere

#endif // FOLIMERE_DESKTOP_EDITORZOOM_H
