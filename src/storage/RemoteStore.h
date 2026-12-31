#pragma once

#include "storage/RecordingMetadata.h"
#include "storage/SessionStore.h"

namespace duality {

// Separate from Sessions so normal recording cleanup cannot erase a remote.
class RemoteStore {
public:
    static constexpr int kKeys = 8;
    static constexpr int kNameLength = 16;
    struct Key {
        QString name;
        RecordingMetadata recording;
        QString path;
    };

    explicit RemoteStore(const QString &dataRoot = SessionStore::defaultDataRoot());
    std::optional<Key> load(int index) const;
    QString nextPath(int index) const;
    bool save(int index, const QString &name, const RecordingMetadata &meta);
    bool rename(int index, const QString &name);
    bool clear(int index);

private:
    QString base(int index) const;
    bool valid(int index, const RecordingMetadata &meta) const;
    bool write(int index, const QString &name, const RecordingMetadata &meta);
    QString m_dir;
};

} // namespace duality
