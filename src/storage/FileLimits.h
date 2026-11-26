// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 Folimere contributors.
#ifndef FOLIMERE_STORAGE_FILELIMITS_H
#define FOLIMERE_STORAGE_FILELIMITS_H

#include <QFile>

namespace folimere
{
// Bound serialized input before JSON/UTF-8 decoding. This is a safety ceiling,
// not a claim that documents of this size are responsive.
inline constexpr qint64 maximumProjectBytes = 128 * 1024 * 1024;
inline constexpr qint64 maximumImportBytes = 32 * 1024 * 1024;

inline bool readBoundedFile(QFile &file, qint64 maximumBytes, QByteArray &bytes, QString &error)
{
    if (file.size() > maximumBytes)
    {
        error = QStringLiteral("The file exceeds the %1 MiB safety limit. It was not changed.")
                    .arg(maximumBytes / (1024 * 1024));
        return false;
    }
    // Read one extra byte to detect a file growing after the size check.
    const QByteArray candidate = file.read(maximumBytes + 1);
    if (file.error() != QFileDevice::NoError)
    {
        error = file.errorString();
        return false;
    }
    if (candidate.size() > maximumBytes)
    {
        error = QStringLiteral("The file grew beyond the safety limit. It was not changed.");
        return false;
    }
    bytes = candidate;
    return true;
}
} // namespace folimere

#endif // FOLIMERE_STORAGE_FILELIMITS_H
