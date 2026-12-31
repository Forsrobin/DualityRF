#include "storage/RemoteStore.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QSaveFile>

namespace duality {

RemoteStore::RemoteStore(const QString &dataRoot)
    : m_dir(dataRoot + QStringLiteral("/Remote"))
{
}

QString RemoteStore::base(int index) const
{
    return m_dir + QStringLiteral("/key-%1").arg(index + 1);
}

bool RemoteStore::valid(int index, const RecordingMetadata &meta) const
{
    // Only accept the two owned basenames. Never resolve a path supplied by
    // metadata outside this key, even when removing an old capture.
    const QString prefix = QFileInfo(base(index)).fileName();
    if (meta.file != prefix + "-a.iq" && meta.file != prefix + "-b.iq")
        return false;
    const QFileInfo file(m_dir + '/' + meta.file);
    constexpr qint64 stride = bytesPerSample(SampleFormat::Cs16);
    return meta.frequencyHz > 0 && meta.sampleRateHz > 0 && meta.samples > 0 &&
           meta.format == SampleFormat::Cs16 && file.isFile() && !file.isSymLink() &&
           file.isReadable() && file.size() % stride == 0 && file.size() / stride == meta.samples;
}

std::optional<RemoteStore::Key> RemoteStore::load(int index) const
{
    if (index < 0 || index >= kKeys)
        return {};
    QFile file(base(index) + ".json");
    if (!file.open(QIODevice::ReadOnly))
        return {};
    const auto json = QJsonDocument::fromJson(file.readAll()).object();
    const auto meta = RecordingMetadata::fromJson(json);
    if (json.value("format").toString() != "cs16" || !valid(index, meta))
        return {};
    return Key{json.value("name").toString().left(kNameLength), meta, m_dir + '/' + meta.file};
}

QString RemoteStore::nextPath(int index) const
{
    if (index < 0 || index >= kKeys || !QDir().mkpath(m_dir))
        return {};
    const auto old = load(index);
    return base(index) + (old && old->path.endsWith("-a.iq") ? "-b.iq" : "-a.iq");
}

bool RemoteStore::write(int index, const QString &name, const RecordingMetadata &meta)
{
    auto json = meta.toJson();
    json.insert("name", name.simplified().left(kNameLength));
    const auto data = QJsonDocument(json).toJson();
    QSaveFile file(base(index) + ".json");
    return file.open(QIODevice::WriteOnly) && file.write(data) == data.size() && file.commit();
}

bool RemoteStore::save(int index, const QString &name, const RecordingMetadata &meta)
{
    // The IQ writer stages the inactive file. Publish its metadata atomically
    // before removing the previous IQ so a cancelled replacement keeps working.
    if (index < 0 || index >= kKeys || !valid(index, meta))
        return false;
    const auto old = load(index);
    if (!write(index, name, meta))
        return false;
    if (old && old->recording.file != meta.file)
        QFile::remove(old->path);
    return true;
}

bool RemoteStore::rename(int index, const QString &name)
{
    const auto key = load(index);
    return key && write(index, name, key->recording);
}

bool RemoteStore::clear(int index)
{
    if (index < 0 || index >= kKeys || !QFile::remove(base(index) + ".json"))
        return false;
    QFile::remove(base(index) + "-a.iq");
    QFile::remove(base(index) + "-b.iq");
    return true;
}

} // namespace duality
