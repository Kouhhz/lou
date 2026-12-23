/****************************************************************************
** Meta object code from reading C++ file 'PlayerController.h'
**
** Created by: The Qt Meta Object Compiler version 69 (Qt 6.11.2)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../../../src/PlayerController.h"
#include <QtCore/qmetatype.h>
#include <QtCore/QList>

#include <QtCore/qtmochelpers.h>

#include <memory>


#include <QtCore/qxptype_traits.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'PlayerController.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 69
#error "This file was generated using the moc from 6.11.2. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

#ifndef Q_CONSTINIT
#define Q_CONSTINIT
#endif

QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
QT_WARNING_DISABLE_GCC("-Wuseless-cast")
namespace {
struct qt_meta_tag_ZN16PlayerControllerE_t {};
} // unnamed namespace

template <> constexpr inline auto PlayerController::qt_create_metaobjectdata<qt_meta_tag_ZN16PlayerControllerE_t>()
{
    namespace QMC = QtMocConstants;
    QtMocHelpers::StringRefStorage qt_stringData {
        "PlayerController",
        "currentChanged",
        "",
        "libraryChanged",
        "historyChanged",
        "playbackChanged",
        "positionChanged",
        "volumeChanged",
        "modesChanged",
        "queueChanged",
        "playlistsChanged",
        "audioDevicesChanged",
        "notice",
        "message",
        "selectOutputDevice",
        "index",
        "playTrack",
        "QVariantMap",
        "track",
        "QVariantList",
        "list",
        "playPlaylistShuffled",
        "id",
        "togglePlaylistPlayback",
        "toggle",
        "next",
        "previous",
        "seek",
        "ms",
        "importFiles",
        "QList<QUrl>",
        "urls",
        "deleteTrackFromDevice",
        "toggleFavorite",
        "enqueue",
        "clearQueue",
        "importFolder",
        "QUrl",
        "folder",
        "playlistTracks",
        "createPlaylist",
        "name",
        "renamePlaylist",
        "deletePlaylist",
        "favoritePlaylist",
        "addToPlaylist",
        "playlistId",
        "trackId",
        "removeFromPlaylist",
        "moveInPlaylist",
        "offset",
        "current",
        "tracks",
        "playlists",
        "recent",
        "popular",
        "recommended",
        "playing",
        "activePlaylistId",
        "position",
        "duration",
        "volume",
        "shuffled",
        "repeatMode",
        "queue",
        "audioDevices",
        "outputDevice"
    };

    QtMocHelpers::UintData qt_methods {
        // Signal 'currentChanged'
        QtMocHelpers::SignalData<void()>(1, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'libraryChanged'
        QtMocHelpers::SignalData<void()>(3, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'historyChanged'
        QtMocHelpers::SignalData<void()>(4, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'playbackChanged'
        QtMocHelpers::SignalData<void()>(5, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'positionChanged'
        QtMocHelpers::SignalData<void()>(6, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'volumeChanged'
        QtMocHelpers::SignalData<void()>(7, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'modesChanged'
        QtMocHelpers::SignalData<void()>(8, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'queueChanged'
        QtMocHelpers::SignalData<void()>(9, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'playlistsChanged'
        QtMocHelpers::SignalData<void()>(10, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'audioDevicesChanged'
        QtMocHelpers::SignalData<void()>(11, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'notice'
        QtMocHelpers::SignalData<void(const QString &)>(12, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::QString, 13 },
        }}),
        // Method 'selectOutputDevice'
        QtMocHelpers::MethodData<void(int)>(14, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::Int, 15 },
        }}),
        // Method 'playTrack'
        QtMocHelpers::MethodData<void(const QVariantMap &, const QVariantList &)>(16, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 17, 18 }, { 0x80000000 | 19, 20 },
        }}),
        // Method 'playPlaylistShuffled'
        QtMocHelpers::MethodData<void(const QString &)>(21, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::QString, 22 },
        }}),
        // Method 'togglePlaylistPlayback'
        QtMocHelpers::MethodData<void(const QString &)>(23, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::QString, 22 },
        }}),
        // Method 'toggle'
        QtMocHelpers::MethodData<void()>(24, 2, QMC::AccessPublic, QMetaType::Void),
        // Method 'next'
        QtMocHelpers::MethodData<void()>(25, 2, QMC::AccessPublic, QMetaType::Void),
        // Method 'previous'
        QtMocHelpers::MethodData<void()>(26, 2, QMC::AccessPublic, QMetaType::Void),
        // Method 'seek'
        QtMocHelpers::MethodData<void(qint64)>(27, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::LongLong, 28 },
        }}),
        // Method 'importFiles'
        QtMocHelpers::MethodData<void(const QList<QUrl> &)>(29, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 30, 31 },
        }}),
        // Method 'deleteTrackFromDevice'
        QtMocHelpers::MethodData<void(const QString &)>(32, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::QString, 22 },
        }}),
        // Method 'toggleFavorite'
        QtMocHelpers::MethodData<void(const QString &)>(33, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::QString, 22 },
        }}),
        // Method 'enqueue'
        QtMocHelpers::MethodData<void(const QVariantMap &)>(34, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 17, 18 },
        }}),
        // Method 'clearQueue'
        QtMocHelpers::MethodData<void()>(35, 2, QMC::AccessPublic, QMetaType::Void),
        // Method 'importFolder'
        QtMocHelpers::MethodData<void(const QUrl &)>(36, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 37, 38 },
        }}),
        // Method 'playlistTracks'
        QtMocHelpers::MethodData<QVariantList(const QString &) const>(39, 2, QMC::AccessPublic, 0x80000000 | 19, {{
            { QMetaType::QString, 22 },
        }}),
        // Method 'createPlaylist'
        QtMocHelpers::MethodData<void(const QString &)>(40, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::QString, 41 },
        }}),
        // Method 'renamePlaylist'
        QtMocHelpers::MethodData<void(const QString &, const QString &)>(42, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::QString, 22 }, { QMetaType::QString, 41 },
        }}),
        // Method 'deletePlaylist'
        QtMocHelpers::MethodData<void(const QString &)>(43, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::QString, 22 },
        }}),
        // Method 'favoritePlaylist'
        QtMocHelpers::MethodData<void(const QString &)>(44, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::QString, 22 },
        }}),
        // Method 'addToPlaylist'
        QtMocHelpers::MethodData<void(const QString &, const QString &)>(45, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::QString, 46 }, { QMetaType::QString, 47 },
        }}),
        // Method 'removeFromPlaylist'
        QtMocHelpers::MethodData<void(const QString &, const QString &)>(48, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::QString, 46 }, { QMetaType::QString, 47 },
        }}),
        // Method 'moveInPlaylist'
        QtMocHelpers::MethodData<void(const QString &, const QString &, int)>(49, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::QString, 46 }, { QMetaType::QString, 47 }, { QMetaType::Int, 50 },
        }}),
    };
    QtMocHelpers::UintData qt_properties {
        // property 'current'
        QtMocHelpers::PropertyData<QVariantMap>(51, 0x80000000 | 17, QMC::DefaultPropertyFlags | QMC::EnumOrFlag, 0),
        // property 'tracks'
        QtMocHelpers::PropertyData<QVariantList>(52, 0x80000000 | 19, QMC::DefaultPropertyFlags | QMC::EnumOrFlag, 1),
        // property 'playlists'
        QtMocHelpers::PropertyData<QVariantList>(53, 0x80000000 | 19, QMC::DefaultPropertyFlags | QMC::EnumOrFlag, 8),
        // property 'recent'
        QtMocHelpers::PropertyData<QVariantList>(54, 0x80000000 | 19, QMC::DefaultPropertyFlags | QMC::EnumOrFlag, 2),
        // property 'popular'
        QtMocHelpers::PropertyData<QVariantList>(55, 0x80000000 | 19, QMC::DefaultPropertyFlags | QMC::EnumOrFlag, 2),
        // property 'recommended'
        QtMocHelpers::PropertyData<QVariantList>(56, 0x80000000 | 19, QMC::DefaultPropertyFlags | QMC::EnumOrFlag, 1),
        // property 'playing'
        QtMocHelpers::PropertyData<bool>(57, QMetaType::Bool, QMC::DefaultPropertyFlags, 3),
        // property 'activePlaylistId'
        QtMocHelpers::PropertyData<QString>(58, QMetaType::QString, QMC::DefaultPropertyFlags, 6),
        // property 'position'
        QtMocHelpers::PropertyData<qint64>(59, QMetaType::LongLong, QMC::DefaultPropertyFlags, 4),
        // property 'duration'
        QtMocHelpers::PropertyData<qint64>(60, QMetaType::LongLong, QMC::DefaultPropertyFlags, 4),
        // property 'volume'
        QtMocHelpers::PropertyData<double>(61, QMetaType::Double, QMC::DefaultPropertyFlags | QMC::Writable | QMC::StdCppSet, 5),
        // property 'shuffled'
        QtMocHelpers::PropertyData<bool>(62, QMetaType::Bool, QMC::DefaultPropertyFlags | QMC::Writable | QMC::StdCppSet, 6),
        // property 'repeatMode'
        QtMocHelpers::PropertyData<int>(63, QMetaType::Int, QMC::DefaultPropertyFlags | QMC::Writable | QMC::StdCppSet, 6),
        // property 'queue'
        QtMocHelpers::PropertyData<QVariantList>(64, 0x80000000 | 19, QMC::DefaultPropertyFlags | QMC::EnumOrFlag, 7),
        // property 'audioDevices'
        QtMocHelpers::PropertyData<QVariantList>(65, 0x80000000 | 19, QMC::DefaultPropertyFlags | QMC::EnumOrFlag, 9),
        // property 'outputDevice'
        QtMocHelpers::PropertyData<int>(66, QMetaType::Int, QMC::DefaultPropertyFlags, 9),
    };
    QtMocHelpers::UintData qt_enums {
    };
    return QtMocHelpers::metaObjectData<PlayerController, qt_meta_tag_ZN16PlayerControllerE_t>(QMC::MetaObjectFlag{}, qt_stringData,
            qt_methods, qt_properties, qt_enums);
}
Q_CONSTINIT const QMetaObject PlayerController::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN16PlayerControllerE_t>.stringdata,
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN16PlayerControllerE_t>.data,
    qt_static_metacall,
    nullptr,
    qt_staticMetaObjectRelocatingContent<qt_meta_tag_ZN16PlayerControllerE_t>.metaTypes,
    nullptr
} };

void PlayerController::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    auto *_t = static_cast<PlayerController *>(_o);
    if (_c == QMetaObject::InvokeMetaMethod) {
        switch (_id) {
        case 0: _t->currentChanged(); break;
        case 1: _t->libraryChanged(); break;
        case 2: _t->historyChanged(); break;
        case 3: _t->playbackChanged(); break;
        case 4: _t->positionChanged(); break;
        case 5: _t->volumeChanged(); break;
        case 6: _t->modesChanged(); break;
        case 7: _t->queueChanged(); break;
        case 8: _t->playlistsChanged(); break;
        case 9: _t->audioDevicesChanged(); break;
        case 10: _t->notice((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1]))); break;
        case 11: _t->selectOutputDevice((*reinterpret_cast<std::add_pointer_t<int>>(_a[1]))); break;
        case 12: _t->playTrack((*reinterpret_cast<std::add_pointer_t<QVariantMap>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<QVariantList>>(_a[2]))); break;
        case 13: _t->playPlaylistShuffled((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1]))); break;
        case 14: _t->togglePlaylistPlayback((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1]))); break;
        case 15: _t->toggle(); break;
        case 16: _t->next(); break;
        case 17: _t->previous(); break;
        case 18: _t->seek((*reinterpret_cast<std::add_pointer_t<qint64>>(_a[1]))); break;
        case 19: _t->importFiles((*reinterpret_cast<std::add_pointer_t<QList<QUrl>>>(_a[1]))); break;
        case 20: _t->deleteTrackFromDevice((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1]))); break;
        case 21: _t->toggleFavorite((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1]))); break;
        case 22: _t->enqueue((*reinterpret_cast<std::add_pointer_t<QVariantMap>>(_a[1]))); break;
        case 23: _t->clearQueue(); break;
        case 24: _t->importFolder((*reinterpret_cast<std::add_pointer_t<QUrl>>(_a[1]))); break;
        case 25: { QVariantList _r = _t->playlistTracks((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1])));
            if (_a[0]) *reinterpret_cast<QVariantList*>(_a[0]) = std::move(_r); }  break;
        case 26: _t->createPlaylist((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1]))); break;
        case 27: _t->renamePlaylist((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<QString>>(_a[2]))); break;
        case 28: _t->deletePlaylist((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1]))); break;
        case 29: _t->favoritePlaylist((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1]))); break;
        case 30: _t->addToPlaylist((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<QString>>(_a[2]))); break;
        case 31: _t->removeFromPlaylist((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<QString>>(_a[2]))); break;
        case 32: _t->moveInPlaylist((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<QString>>(_a[2])),(*reinterpret_cast<std::add_pointer_t<int>>(_a[3]))); break;
        default: ;
        }
    }
    if (_c == QMetaObject::IndexOfMethod) {
        if (QtMocHelpers::indexOfMethod<void (PlayerController::*)()>(_a, &PlayerController::currentChanged, 0))
            return;
        if (QtMocHelpers::indexOfMethod<void (PlayerController::*)()>(_a, &PlayerController::libraryChanged, 1))
            return;
        if (QtMocHelpers::indexOfMethod<void (PlayerController::*)()>(_a, &PlayerController::historyChanged, 2))
            return;
        if (QtMocHelpers::indexOfMethod<void (PlayerController::*)()>(_a, &PlayerController::playbackChanged, 3))
            return;
        if (QtMocHelpers::indexOfMethod<void (PlayerController::*)()>(_a, &PlayerController::positionChanged, 4))
            return;
        if (QtMocHelpers::indexOfMethod<void (PlayerController::*)()>(_a, &PlayerController::volumeChanged, 5))
            return;
        if (QtMocHelpers::indexOfMethod<void (PlayerController::*)()>(_a, &PlayerController::modesChanged, 6))
            return;
        if (QtMocHelpers::indexOfMethod<void (PlayerController::*)()>(_a, &PlayerController::queueChanged, 7))
            return;
        if (QtMocHelpers::indexOfMethod<void (PlayerController::*)()>(_a, &PlayerController::playlistsChanged, 8))
            return;
        if (QtMocHelpers::indexOfMethod<void (PlayerController::*)()>(_a, &PlayerController::audioDevicesChanged, 9))
            return;
        if (QtMocHelpers::indexOfMethod<void (PlayerController::*)(const QString & )>(_a, &PlayerController::notice, 10))
            return;
    }
    if (_c == QMetaObject::ReadProperty) {
        void *_v = _a[0];
        switch (_id) {
        case 0: *reinterpret_cast<QVariantMap*>(_v) = _t->current(); break;
        case 1: *reinterpret_cast<QVariantList*>(_v) = _t->tracks(); break;
        case 2: *reinterpret_cast<QVariantList*>(_v) = _t->playlists(); break;
        case 3: *reinterpret_cast<QVariantList*>(_v) = _t->recent(); break;
        case 4: *reinterpret_cast<QVariantList*>(_v) = _t->popular(); break;
        case 5: *reinterpret_cast<QVariantList*>(_v) = _t->recommended(); break;
        case 6: *reinterpret_cast<bool*>(_v) = _t->playing(); break;
        case 7: *reinterpret_cast<QString*>(_v) = _t->activePlaylistId(); break;
        case 8: *reinterpret_cast<qint64*>(_v) = _t->position(); break;
        case 9: *reinterpret_cast<qint64*>(_v) = _t->duration(); break;
        case 10: *reinterpret_cast<double*>(_v) = _t->volume(); break;
        case 11: *reinterpret_cast<bool*>(_v) = _t->shuffled(); break;
        case 12: *reinterpret_cast<int*>(_v) = _t->repeatMode(); break;
        case 13: *reinterpret_cast<QVariantList*>(_v) = _t->queue(); break;
        case 14: *reinterpret_cast<QVariantList*>(_v) = _t->audioDevices(); break;
        case 15: *reinterpret_cast<int*>(_v) = _t->outputDevice(); break;
        default: break;
        }
    }
    if (_c == QMetaObject::WriteProperty) {
        void *_v = _a[0];
        switch (_id) {
        case 10: _t->setVolume(*reinterpret_cast<double*>(_v)); break;
        case 11: _t->setShuffled(*reinterpret_cast<bool*>(_v)); break;
        case 12: _t->setRepeatMode(*reinterpret_cast<int*>(_v)); break;
        default: break;
        }
    }
}

const QMetaObject *PlayerController::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *PlayerController::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_staticMetaObjectStaticContent<qt_meta_tag_ZN16PlayerControllerE_t>.strings))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int PlayerController::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 33)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 33;
    }
    if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 33)
            *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType();
        _id -= 33;
    }
    if (_c == QMetaObject::ReadProperty || _c == QMetaObject::WriteProperty
            || _c == QMetaObject::ResetProperty || _c == QMetaObject::BindableProperty
            || _c == QMetaObject::RegisterPropertyMetaType) {
        qt_static_metacall(this, _c, _id, _a);
        _id -= 16;
    }
    return _id;
}

// SIGNAL 0
void PlayerController::currentChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 0, nullptr);
}

// SIGNAL 1
void PlayerController::libraryChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 1, nullptr);
}

// SIGNAL 2
void PlayerController::historyChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 2, nullptr);
}

// SIGNAL 3
void PlayerController::playbackChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 3, nullptr);
}

// SIGNAL 4
void PlayerController::positionChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 4, nullptr);
}

// SIGNAL 5
void PlayerController::volumeChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 5, nullptr);
}

// SIGNAL 6
void PlayerController::modesChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 6, nullptr);
}

// SIGNAL 7
void PlayerController::queueChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 7, nullptr);
}

// SIGNAL 8
void PlayerController::playlistsChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 8, nullptr);
}

// SIGNAL 9
void PlayerController::audioDevicesChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 9, nullptr);
}

// SIGNAL 10
void PlayerController::notice(const QString & _t1)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 10, nullptr, _t1);
}
QT_WARNING_POP
