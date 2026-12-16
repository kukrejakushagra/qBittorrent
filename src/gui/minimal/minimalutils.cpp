/*
 * Bittorrent Client using Qt and libtorrent.
 * Copyright (C) 2026  sTorrent contributors
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
 *
 * In addition, as a special exception, the copyright holders give permission to
 * link this program with the OpenSSL project's "OpenSSL" library (or with
 * modified versions of it that use the same license as the "OpenSSL" library),
 * and distribute the linked executables. You must obey the GNU General Public
 * License in all respects for all of the code used other than "OpenSSL".  If you
 * modify file(s), you may extend this exception to your version of the file(s),
 * but you are not obligated to do so. If you do not wish to do so, delete this
 * exception statement from your version.
 */

#include "minimalutils.h"

#include <algorithm>
#include <cmath>
#include <initializer_list>

#include <QCoreApplication>
#include <QRegularExpression>

#include "base/global.h"

namespace
{
    const qint64 KIBI = 1024;
    const qint64 MEBI = KIBI * 1024;
    const qint64 GIBI = MEBI * 1024;
    const qint64 MAX_KNOWN_ETA = 8640000;  // same limit as the engine: 100 days
    const qreal MAX_KNOWN_RATIO = 9998;

    const QString SEPARATOR = u" · "_s;

    QString tr(const char *text)
    {
        return QCoreApplication::translate("MinimalUtils", text);
    }

    // One decimal, without a trailing ".0"
    QString oneDecimalShort(const qreal value)
    {
        const qreal rounded = std::round(value * 10) / 10;
        if (rounded == std::floor(rounded))
            return QString::number(static_cast<qint64>(rounded));
        return QString::number(rounded, 'f', 1);
    }

    int miniRank(const MinimalUtils::SimpleState state)
    {
        switch (MinimalUtils::filterGroup(state))
        {
        case MinimalUtils::FilterGroup::Errors:
            return 0;
        case MinimalUtils::FilterGroup::Downloading:
            return 1;
        case MinimalUtils::FilterGroup::Seeding:
            return 2;
        default:
            return 3;
        }
    }

    template <typename T>
    int threeWay(const T &left, const T &right)
    {
        if (left < right)
            return -1;
        if (right < left)
            return 1;
        return 0;
    }
}

QString MinimalUtils::spokenText(const QString &text)
{
    if (!text.contains(DOWN_ARROW) && !text.contains(UP_ARROW))
        return text;

    QString result = text;
    result.replace(DOWN_ARROW, (tr("download speed") + u' '));
    result.replace(UP_ARROW, (tr("upload speed") + u' '));
    return result;
}

QString MinimalUtils::formatSize(const qint64 bytes)
{
    const qint64 size = std::max<qint64>(bytes, 0);
    if (size >= GIBI)
        return tr("%1 GB").arg(QString::number((static_cast<qreal>(size) / GIBI), 'f', 1));

    if (size >= MEBI)
    {
        const qreal megabytes = static_cast<qreal>(size) / MEBI;
        if (megabytes >= 100)
        {
            const qint64 rounded = std::llround(megabytes);
            if (rounded >= 1024)
                return tr("%1 GB").arg(u"1.0"_s);
            return tr("%1 MB").arg(rounded);
        }
        return tr("%1 MB").arg(oneDecimalShort(megabytes));
    }

    const qint64 kilobytes = std::max<qint64>(1, std::llround(static_cast<qreal>(size) / KIBI));
    if (kilobytes >= 1024)
        return tr("%1 MB").arg(1);
    return tr("%1 KB").arg(kilobytes);
}

QString MinimalUtils::formatSpeed(const qint64 bytesPerSecond)
{
    const qint64 speed = std::max<qint64>(bytesPerSecond, 0);
    const qint64 kilobytes = std::llround(static_cast<qreal>(speed) / KIBI);
    if ((speed >= MEBI) || (kilobytes >= 1024))
        return tr("%1 MB/s").arg(QString::number((static_cast<qreal>(speed) / MEBI), 'f', 1));
    return tr("%1 KB/s").arg(kilobytes);
}

QString MinimalUtils::formatTimeLeft(const qint64 seconds)
{
    if ((seconds < 0) || (seconds >= MAX_KNOWN_ETA))
        return {};

    const qint64 minutes = std::max<qint64>(1, std::llround(static_cast<qreal>(seconds) / 60));
    if (minutes >= 60)
        return tr("%1 h left").arg(std::llround(static_cast<qreal>(minutes) / 60));
    return tr("%1 min left").arg(minutes);
}

QString MinimalUtils::formatRatio(const qreal ratio)
{
    if ((ratio < 0) || (ratio > MAX_KNOWN_RATIO) || std::isnan(ratio))
        return u"∞"_s;
    return QString::number(ratio, 'f', 2);
}

QString MinimalUtils::formatPercent(const qreal progress)
{
    const qreal bounded = std::clamp<qreal>(progress, 0, 1);
    // the small term keeps 0.29 (stored as 0.28999...) at 29%
    const int percent = std::min(100, static_cast<int>(std::floor((bounded * 100) + 1e-9)));
    return tr("%1%").arg(percent);
}

QString MinimalUtils::statusLine(const TorrentSummary &summary, const bool offline)
{
    const QString percent = formatPercent(summary.progress);
    const QString size = formatSize(summary.wantedSize);

    if (offline && ((summary.state == SimpleState::Downloading) || (summary.state == SimpleState::Seeding)
            || (summary.state == SimpleState::Stalled)))
    {
        return tr("Waiting for a connection · %1 of %2").arg(percent, size);
    }

    switch (summary.state)
    {
    case SimpleState::Downloading:
        {
            const QString timeLeft = formatTimeLeft(summary.etaSeconds);
            QString line = tr("%1 of %2 · %3").arg(percent, size, (DOWN_ARROW + formatSpeed(summary.downloadSpeed)));
            if (!timeLeft.isEmpty())
                line += SEPARATOR + timeLeft;
            return line;
        }
    case SimpleState::Seeding:
        return tr("Seeding, %1 · ratio %2 · %3").arg(size, formatRatio(summary.ratio), (UP_ARROW + formatSpeed(summary.uploadSpeed)));
    case SimpleState::Stalled:
        return tr("Stalled at %1 of %2 · no seeds right now").arg(percent, size);
    case SimpleState::Error:
        return tr("Error: %1").arg(summary.errorText.isEmpty() ? tr("something went wrong") : summary.errorText);
    case SimpleState::Checking:
        return tr("Checking files · %1").arg(percent);
    case SimpleState::FetchingMetadata:
        return tr("Getting torrent details");
    case SimpleState::Queued:
        return tr("Waiting for its turn · %1 of %2").arg(percent, size);
    case SimpleState::Paused:
        break;
    }

    if (summary.isFinished)
        return tr("Paused, finished · %1").arg(size);
    return tr("Paused at %1 of %2").arg(percent, size);
}

QString MinimalUtils::stateWord(const SimpleState state)
{
    switch (state)
    {
    case SimpleState::Downloading:
        return tr("Downloading");
    case SimpleState::Seeding:
        return tr("Seeding");
    case SimpleState::Paused:
        return tr("Paused");
    case SimpleState::Stalled:
        return tr("Stalled");
    case SimpleState::Error:
        return tr("Error");
    case SimpleState::Checking:
        return tr("Checking");
    case SimpleState::FetchingMetadata:
        return tr("Getting details");
    case SimpleState::Queued:
        return tr("Queued");
    }
    return {};
}

QString MinimalUtils::miniStateText(const TorrentSummary &summary, const bool offline)
{
    if (offline && ((summary.state == SimpleState::Downloading) || (summary.state == SimpleState::Seeding)
            || (summary.state == SimpleState::Stalled)))
    {
        return tr("Waiting");
    }

    if (summary.state == SimpleState::Downloading)
        return formatSpeed(summary.downloadSpeed);
    return stateWord(summary.state);
}

MinimalUtils::ProgressTone MinimalUtils::progressTone(const SimpleState state)
{
    switch (state)
    {
    case SimpleState::Seeding:
        return ProgressTone::Success;
    case SimpleState::Stalled:
        return ProgressTone::Warning;
    case SimpleState::Error:
        return ProgressTone::Danger;
    case SimpleState::Paused:
    case SimpleState::Queued:
        return ProgressTone::Muted;
    default:
        return ProgressTone::Brand;
    }
}

bool MinimalUtils::isRunning(const SimpleState state)
{
    return (state != SimpleState::Paused) && (state != SimpleState::Error);
}

bool MinimalUtils::canAskForPeers(const SimpleState state)
{
    return (state == SimpleState::Downloading) || (state == SimpleState::Seeding) || (state == SimpleState::Stalled);
}

QString MinimalUtils::selectedSizeText(const qint64 wantedSize, const qint64 totalSize)
{
    return tr("%1 of %2 selected").arg(formatSize(wantedSize), formatSize(totalSize));
}

QString MinimalUtils::fileLine(const qint64 size, const qreal progress, const bool skipped, const qint64 speed, const bool showSpeed)
{
    const QString sizeText = formatSize(size);
    if (skipped)
        return sizeText + SEPARATOR + tr("Skipped");
    if (progress >= 1)
        return sizeText + SEPARATOR + tr("Done");

    QString line = sizeText + SEPARATOR + formatPercent(progress);
    if (showSpeed)
        line += SEPARATOR + formatSpeed(speed);
    return line;
}

MinimalUtils::FileKind MinimalUtils::fileKind(const QString &fileName)
{
    const qsizetype dot = fileName.lastIndexOf(u'.');
    if ((dot < 0) || (dot == (fileName.size() - 1)))
        return FileKind::Other;

    const QString extension = fileName.mid(dot + 1).toLower();
    const auto isOneOf = [&extension](const std::initializer_list<QStringView> extensions)
    {
        return std::ranges::any_of(extensions, [&extension](const QStringView item) { return extension == item; });
    };
    if (isOneOf({u"mp4", u"mkv", u"avi", u"mov", u"webm", u"m4v", u"wmv", u"mpg", u"mpeg", u"ts"}))
        return FileKind::Video;
    if (isOneOf({u"jpg", u"jpeg", u"png", u"gif", u"webp", u"heic", u"bmp", u"tif", u"tiff", u"svg"}))
        return FileKind::Image;
    if (isOneOf({u"flac", u"mp3", u"wav", u"ogg", u"m4a", u"opus", u"aac", u"wma"}))
        return FileKind::Audio;
    if (isOneOf({u"pdf", u"doc", u"docx", u"txt", u"md", u"srt", u"epub", u"nfo", u"odt", u"rtf"}))
        return FileKind::Document;
    if (isOneOf({u"py", u"js", u"c", u"cpp", u"h", u"json", u"sh", u"html", u"css", u"xml"}))
        return FileKind::Code;
    if (isOneOf({u"zip", u"7z", u"rar", u"iso", u"tar", u"gz", u"xz", u"bz2", u"zst", u"img"}))
        return FileKind::Archive;
    return FileKind::Other;
}

MinimalUtils::FilterGroup MinimalUtils::filterGroup(const SimpleState state)
{
    switch (state)
    {
    case SimpleState::Seeding:
        return FilterGroup::Seeding;
    case SimpleState::Paused:
        return FilterGroup::Paused;
    case SimpleState::Error:
        return FilterGroup::Errors;
    default:
        return FilterGroup::Downloading;
    }
}

bool MinimalUtils::matchesFilter(const SimpleState state, const FilterGroup filter)
{
    return (filter == FilterGroup::All) || (filterGroup(state) == filter);
}

QString MinimalUtils::filterLabel(const FilterGroup group)
{
    switch (group)
    {
    case FilterGroup::All:
        return tr("All");
    case FilterGroup::Downloading:
        return tr("Downloading");
    case FilterGroup::Seeding:
        return tr("Seeding");
    case FilterGroup::Paused:
        return tr("Paused");
    case FilterGroup::Errors:
        return tr("Errors");
    }
    return {};
}

QList<MinimalUtils::FilterChip> MinimalUtils::filterChips(const QList<SimpleState> &states, const FilterGroup selected)
{
    const StateCounts counts = countStates(states);
    const QList<std::pair<FilterGroup, int>> all
    {
        {FilterGroup::All, static_cast<int>(states.size())},
        {FilterGroup::Downloading, counts.downloading},
        {FilterGroup::Seeding, counts.seeding},
        {FilterGroup::Paused, counts.paused},
        {FilterGroup::Errors, counts.errors}
    };

    QList<FilterChip> chips;
    for (const auto &[group, count] : all)
    {
        const bool isSelected = (group == selected);
        if ((group == FilterGroup::All) || (count > 0) || isSelected)
            chips.append({group, filterLabel(group), count, isSelected});
    }
    return chips;
}

QString MinimalUtils::speedLine(const qint64 totalDownloadSpeed, const qint64 totalUploadSpeed, const bool offline)
{
    if (offline)
        return tr("Offline");
    return (DOWN_ARROW + formatSpeed(totalDownloadSpeed)) + SEPARATOR + (UP_ARROW + formatSpeed(totalUploadSpeed));
}

QString MinimalUtils::selectionLabel(const int count)
{
    if (count == 1)
        return tr("1 torrent selected");
    return tr("%1 torrents selected").arg(count);
}

MinimalUtils::StateCounts MinimalUtils::countStates(const QList<SimpleState> &states)
{
    StateCounts counts;
    for (const SimpleState state : states)
    {
        switch (filterGroup(state))
        {
        case FilterGroup::Seeding:
            ++counts.seeding;
            break;
        case FilterGroup::Paused:
            ++counts.paused;
            break;
        case FilterGroup::Errors:
            ++counts.errors;
            break;
        default:
            ++counts.downloading;
            break;
        }
    }
    return counts;
}

QString MinimalUtils::miniSummaryLine(const StateCounts &counts)
{
    QStringList parts;
    if (counts.downloading > 0)
        parts.append(tr("%1 downloading").arg(counts.downloading));
    if (counts.seeding > 0)
        parts.append(tr("%1 seeding").arg(counts.seeding));
    if (counts.paused > 0)
        parts.append(tr("%1 paused").arg(counts.paused));
    if (counts.errors == 1)
        parts.append(tr("1 error"));
    else if (counts.errors > 1)
        parts.append(tr("%1 errors").arg(counts.errors));

    if (parts.isEmpty())
        return tr("No torrents");
    return parts.join(SEPARATOR);
}

bool MinimalUtils::looksLikeMagnet(const QString &text)
{
    return text.trimmed().startsWith(u"magnet", Qt::CaseInsensitive);
}

bool MinimalUtils::isFullMagnetLink(const QString &text)
{
    static const QRegularExpression re {uR"(^magnet:\?(?:[^\s]*&)?xt=urn:bt(?:ih|mh):[a-z0-9]{8,})"_s
        , QRegularExpression::CaseInsensitiveOption};
    return re.match(text.trimmed()).hasMatch();
}

bool MinimalUtils::isIncompleteMagnetLink(const QString &text)
{
    return looksLikeMagnet(text) && !isFullMagnetLink(text) && (text.trimmed().length() > 7);
}

bool MinimalUtils::isTrackerAddress(const QString &line)
{
    static const QRegularExpression re {uR"(^(?:udp|https?|wss)://\S+$)"_s, QRegularExpression::CaseInsensitiveOption};
    return re.match(line).hasMatch();
}

MinimalUtils::TrackerLines MinimalUtils::parseTrackerLines(const QString &text)
{
    TrackerLines result;
    const QList<QStringView> rawLines = QStringView(text).split(u'\n');
    for (const QStringView rawLine : rawLines)
    {
        const QString line = rawLine.trimmed().toString();
        if (line.isEmpty())
            continue;

        result.lines.append(line);
        if ((result.firstInvalidLine == 0) && !isTrackerAddress(line))
            result.firstInvalidLine = static_cast<int>(result.lines.size());
    }
    return result;
}

QString MinimalUtils::trackerErrorText(const int line)
{
    return tr("Line %1 is not a tracker address.").arg(line);
}

QString MinimalUtils::trackerConfirmText(const int count)
{
    if (count <= 0)
        return tr("Type an address to start");
    if (count == 1)
        return tr("Add 1 tracker");
    return tr("Add %1 trackers").arg(count);
}

QString MinimalUtils::trackersAddedToastTitle(const int count)
{
    if (count == 1)
        return tr("1 tracker added");
    return tr("%1 trackers added").arg(count);
}

QString MinimalUtils::trackersAddedToastText(const bool toAllTorrents, const QString &torrentName)
{
    if (toAllTorrents || torrentName.isEmpty())
        return tr("To every torrent, and to new ones");
    return tr("To %1").arg(torrentName);
}

MinimalUtils::SearchMatch MinimalUtils::matchTorrent(const QString &query, const QString &torrentName
        , const QStringList &lowerCaseFileNames, const QStringList &originalFileNames)
{
    const QString needle = query.trimmed().toLower();
    if (needle.isEmpty() || looksLikeMagnet(needle) || torrentName.contains(needle, Qt::CaseInsensitive))
        return {.matches = true, .fileNote = {}};

    QString firstHit;
    int hits = 0;
    for (qsizetype i = 0; i < lowerCaseFileNames.size(); ++i)
    {
        if (!lowerCaseFileNames[i].contains(needle))
            continue;

        if (hits == 0)
            firstHit = (i < originalFileNames.size()) ? originalFileNames[i] : lowerCaseFileNames[i];
        ++hits;
    }

    if (hits == 0)
        return {};
    if (hits == 1)
        return {.matches = true, .fileNote = tr("File match: %1").arg(firstHit)};
    return {.matches = true, .fileNote = tr("File match: %1 and %2 more").arg(firstHit).arg(hits - 1)};
}

QList<MinimalUtils::SortField> MinimalUtils::sortFields()
{
    return {SortField::DateAdded, SortField::Name, SortField::Size, SortField::Progress, SortField::Status
        , SortField::DownloadSpeed, SortField::UploadSpeed, SortField::Ratio};
}

QString MinimalUtils::fieldLabel(const SortField field)
{
    switch (field)
    {
    case SortField::DateAdded:
        return tr("Date added");
    case SortField::Name:
        return tr("Name");
    case SortField::Size:
        return tr("Size");
    case SortField::Progress:
        return tr("Progress");
    case SortField::Status:
        return tr("Status");
    case SortField::DownloadSpeed:
        return tr("Download speed");
    case SortField::UploadSpeed:
        return tr("Upload speed");
    case SortField::Ratio:
        return tr("Ratio");
    }
    return {};
}

Qt::SortOrder MinimalUtils::defaultOrder(const SortField field)
{
    return ((field == SortField::Name) || (field == SortField::Status)) ? Qt::AscendingOrder : Qt::DescendingOrder;
}

QString MinimalUtils::orderButtonText(const SortField field, const Qt::SortOrder order)
{
    const bool ascending = (order == Qt::AscendingOrder);
    switch (field)
    {
    case SortField::DateAdded:
        return ascending ? tr("Oldest first") : tr("Newest first");
    case SortField::Name:
    case SortField::Status:
        return ascending ? tr("A to Z") : tr("Z to A");
    case SortField::Size:
        return ascending ? tr("Smallest first") : tr("Largest first");
    default:
        return ascending ? tr("Lowest first") : tr("Highest first");
    }
}

int MinimalUtils::compare(const TorrentSummary &left, const TorrentSummary &right, const SortField field)
{
    switch (field)
    {
    case SortField::DateAdded:
        return threeWay(left.addedOn, right.addedOn);
    case SortField::Name:
        {
            const int result = left.name.compare(right.name, Qt::CaseInsensitive);
            return (result < 0) ? -1 : ((result > 0) ? 1 : 0);
        }
    case SortField::Size:
        return threeWay(left.wantedSize, right.wantedSize);
    case SortField::Progress:
        return threeWay(left.progress, right.progress);
    case SortField::Status:
        {
            const int result = stateWord(left.state).compare(stateWord(right.state), Qt::CaseInsensitive);
            return (result < 0) ? -1 : ((result > 0) ? 1 : 0);
        }
    case SortField::DownloadSpeed:
        return threeWay(left.downloadSpeed, right.downloadSpeed);
    case SortField::UploadSpeed:
        return threeWay(left.uploadSpeed, right.uploadSpeed);
    case SortField::Ratio:
        return threeWay(left.ratio, right.ratio);
    }
    return 0;
}

bool MinimalUtils::sortsBefore(const TorrentSummary &left, const TorrentSummary &right, const SortField field, const Qt::SortOrder order)
{
    const int result = compare(left, right, field);
    if (result != 0)
        return (order == Qt::AscendingOrder) ? (result < 0) : (result > 0);

    // the same value: newest first
    return right.addedOn < left.addedOn;
}

bool MinimalUtils::miniSortsBefore(const TorrentSummary &left, const TorrentSummary &right)
{
    const int leftRank = miniRank(left.state);
    const int rightRank = miniRank(right.state);
    if (leftRank != rightRank)
        return leftRank < rightRank;
    return right.addedOn < left.addedOn;
}

QString MinimalUtils::addConfirmText(const bool sourceReady, const int selectedFiles, const qint64 selectedBytes)
{
    if (!sourceReady)
        return tr("Paste a link to start");
    if (selectedFiles <= 0)
        return tr("Select something");
    if (selectedFiles == 1)
        return tr("Download 1 file, %1").arg(formatSize(selectedBytes));
    return tr("Download %1 files, %2").arg(selectedFiles).arg(formatSize(selectedBytes));
}

bool MinimalUtils::isAddConfirmEnabled(const bool sourceReady, const int selectedFiles)
{
    return sourceReady && (selectedFiles > 0);
}

QString MinimalUtils::addConfirmTextWithoutFileList()
{
    return tr("Download all files");
}

QString MinimalUtils::addedToastTitle(const int count)
{
    if (count == 1)
        return tr("Torrent added");
    return tr("%1 torrents added").arg(count);
}

QString MinimalUtils::addedToastText(const QString &savePath)
{
    return tr("Saving to %1").arg(savePath);
}

QString MinimalUtils::removeTitle(const int count)
{
    if (count == 1)
        return tr("Remove this torrent?");
    return tr("Remove %1 torrents?").arg(count);
}

QString MinimalUtils::removeDescription(const int count, const QString &firstName, const bool deleteFiles)
{
    const QString lead = (count == 1) ? tr("%1 leaves the list.").arg(firstName) : tr("They leave the list.");
    const QString rest = deleteFiles
            ? tr("The downloaded files are deleted from your disk. This cannot be undone.")
            : tr("The downloaded files stay on your disk.");
    return lead + u' ' + rest;
}

QString MinimalUtils::removeConfirmText(const bool deleteFiles)
{
    return deleteFiles ? tr("Remove and delete files") : tr("Remove");
}

QString MinimalUtils::removedToastTitle(const int count)
{
    if (count == 1)
        return tr("Torrent removed");
    return tr("%1 torrents removed").arg(count);
}

QString MinimalUtils::removedToastText(const bool filesDeleted)
{
    return filesDeleted ? tr("Files deleted") : tr("Files kept on disk");
}

QString MinimalUtils::askedForPeersToastTitle(const int trackerCount)
{
    if (trackerCount <= 0)
        return tr("Asked the network for more peers");
    if (trackerCount == 1)
        return tr("Asked 1 tracker for more peers");
    return tr("Asked %1 trackers for more peers").arg(trackerCount);
}

QString MinimalUtils::pausedToastTitle(const int count)
{
    return tr("%1 paused").arg(count);
}

QString MinimalUtils::resumedToastTitle(const int count)
{
    return tr("%1 resumed").arg(count);
}

QString MinimalUtils::pauseManyText(const int count)
{
    return tr("Pause %1 torrents").arg(count);
}

QString MinimalUtils::resumeManyText(const int count)
{
    return tr("Resume %1 torrents").arg(count);
}

QString MinimalUtils::removeManyText(const int count)
{
    return tr("Remove %1 torrents").arg(count);
}
