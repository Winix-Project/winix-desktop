// SPDX-License-Identifier: GPL-2.0-or-later
#include "runtimeplatform.h"
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSet>
#include <QStandardPaths>
#include <QtEndian>
#include <dlfcn.h>
#include <link.h>
#include <cstring>

namespace WinixDesktop::Runtime {
static int plasmaAbi(const QString &name)
{
    static const QRegularExpression expression(QStringLiteral("^libPlasma(?:Quick)?\\.so\\.([0-9]+)$"));
    return expression.match(name).captured(1).toInt();
}

ElfInfo elfInfo(const QString &path)
{
    ElfInfo info;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly) || file.size() > 64 * 1024 * 1024) {
        info.error = QStringLiteral("Cannot read ELF file: ") + path; return info;
    }
    const auto bytes = file.readAll();
    if (bytes.size() < 64 || bytes.left(4) != QByteArray("\177ELF", 4)
        || (bytes[4] != 1 && bytes[4] != 2) || (bytes[5] != 1 && bytes[5] != 2)) {
        info.error = QStringLiteral("Unsupported or truncated ELF file: ") + path; return info;
    }
    const bool wide = bytes[4] == 2, little = bytes[5] == 1;
    bool valid = true;
    const auto number = [&](quint64 offset, int size) -> quint64 {
        if (offset > quint64(bytes.size()) || quint64(size) > quint64(bytes.size()) - offset) {valid = false; return 0;}
        const auto *data = reinterpret_cast<const uchar *>(bytes.constData()) + offset;
        if (size == 2) return little ? qFromLittleEndian<quint16>(data) : qFromBigEndian<quint16>(data);
        if (size == 4) return little ? qFromLittleEndian<quint32>(data) : qFromBigEndian<quint32>(data);
        return little ? qFromLittleEndian<quint64>(data) : qFromBigEndian<quint64>(data);
    };
    const auto phoff = number(wide ? 32 : 28, wide ? 8 : 4);
    const auto phsize = number(wide ? 54 : 42, 2), count = number(wide ? 56 : 44, 2);
    struct Segment {quint64 offset, address, size;};
    QList<Segment> loads;
    Segment dynamic{};
    if (phsize < quint64(wide ? 56 : 32) || count > 4096) valid = false;
    if (valid) for (quint64 i = 0; i < count; ++i) {
        const auto pos = phoff + i * phsize;
        const auto type = number(pos, 4);
        Segment segment{number(pos + (wide ? 8 : 4), wide ? 8 : 4),
                        number(pos + (wide ? 16 : 8), wide ? 8 : 4),
                        number(pos + (wide ? 32 : 16), wide ? 8 : 4)};
        if (type == PT_LOAD) loads.append(segment);
        if (type == PT_DYNAMIC) dynamic = segment;
    }
    quint64 strings = 0, stringSize = 0, soname = 0;
    QList<quint64> needed;
    if (dynamic.offset > quint64(bytes.size()) || dynamic.size > quint64(bytes.size()) - dynamic.offset) valid = false;
    if (valid) for (quint64 pos = dynamic.offset; pos + quint64(wide ? 16 : 8) <= dynamic.offset + dynamic.size; pos += wide ? 16 : 8) {
        const auto tag = number(pos, wide ? 8 : 4), value = number(pos + (wide ? 8 : 4), wide ? 8 : 4);
        if (tag == DT_NULL) break;
        if (tag == DT_NEEDED) needed.append(value);
        if (tag == DT_STRTAB) strings = value;
        if (tag == DT_STRSZ) stringSize = value;
        if (tag == DT_SONAME) soname = value;
    }
    quint64 stringOffset = 0;
    bool mapped = false;
    for (const auto &segment : loads) if (strings >= segment.address && strings - segment.address < segment.size) {
        stringOffset = segment.offset + strings - segment.address; mapped = true; break;
    }
    if (!mapped || stringOffset > quint64(bytes.size()) || stringSize > quint64(bytes.size()) - stringOffset) valid = false;
    const auto string = [&](quint64 offset) -> QString {
        if (!valid || offset >= stringSize) {valid = false; return {};}
        const auto start = qsizetype(stringOffset + offset);
        const auto end = bytes.indexOf('\0', start);
        if (end < start || quint64(end) >= stringOffset + stringSize || end - start > 4096) {valid = false; return {};}
        return QString::fromLatin1(bytes.constData() + start, end - start);
    };
    for (const auto offset : needed) info.needed.append(string(offset));
    if (soname) info.soname = string(soname);
    if (!valid) { info.needed.clear(); info.soname.clear(); info.error = QStringLiteral("Malformed ELF dependency table: ") + path; }
    return info;
}

int loadedPlasmaAbi(QString *error)
{
    QSet<int> abis;
    dl_iterate_phdr([](dl_phdr_info *entry, size_t, void *data) -> int {
        const auto name = QFileInfo(QString::fromLocal8Bit(entry->dlpi_name)).fileName();
        if (!name.startsWith(QLatin1String("libPlasma.so.")) && !name.startsWith(QLatin1String("libPlasmaQuick.so."))) return 0;
        const ElfW(Dyn) *dynamic = nullptr;
        for (int i = 0; i < entry->dlpi_phnum; ++i) if (entry->dlpi_phdr[i].p_type == PT_DYNAMIC)
            dynamic = reinterpret_cast<const ElfW(Dyn) *>(entry->dlpi_addr + entry->dlpi_phdr[i].p_vaddr);
        const char *strings = nullptr; size_t soname = 0, size = 0;
        if (dynamic) for (auto *d = dynamic; d->d_tag != DT_NULL; ++d) {
            if (d->d_tag == DT_STRTAB) strings = reinterpret_cast<const char *>(d->d_un.d_ptr);
            if (d->d_tag == DT_SONAME) soname = d->d_un.d_val;
            if (d->d_tag == DT_STRSZ) size = d->d_un.d_val;
        }
        if (strings && soname < size) {
            const auto length = strnlen(strings + soname, qMin(size - soname, size_t(512)));
            const int abi = plasmaAbi(QString::fromLatin1(strings + soname, qsizetype(length)));
            if (abi) static_cast<QSet<int> *>(data)->insert(abi);
        }
        return 0;
    }, &abis);
    if (abis.size() > 1) {if (error) *error = QStringLiteral("Multiple incompatible Plasma ABIs are already loaded."); return 0;}
    return abis.isEmpty() ? 0 : *abis.begin();
}

int installedPlasmaAbi(QString *error, const QString &shell)
{
    const auto program = shell.isEmpty() ? QStandardPaths::findExecutable(QStringLiteral("plasmashell")) : shell;
    const auto info = elfInfo(program);
    QSet<int> abis;
    for (const auto &dependency : info.needed) if (const int abi = plasmaAbi(dependency)) abis.insert(abi);
    if (abis.size() != 1) {
        if (error) *error = info.error.isEmpty() ? QStringLiteral("Cannot identify the installed Plasma shell ABI: ") + program : info.error;
        return 0;
    }
    return *abis.begin();
}

QString modulePath(const void *address)
{
    Dl_info info{};
    return dladdr(address, &info) && info.dli_fname ? QFileInfo(QString::fromLocal8Bit(info.dli_fname)).absoluteFilePath() : QString{};
}
}
