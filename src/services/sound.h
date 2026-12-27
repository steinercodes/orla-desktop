#pragma once

#include "item_model.h"
#include "sound_preferences.h"
#include "sound_server.h"

#include <KConfigWatcher>

#include <QElapsedTimer>
#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

class QJSEngine;
class QQmlEngine;

namespace Orla
{
class SoundDevices : public ItemModel<SoundDevice>
{
    Q_OBJECT

public:
    using ItemModel::ItemModel;
};

class SoundPrograms : public ItemModel<SoundProgram>
{
    Q_OBJECT

public:
    using ItemModel::ItemModel;
};

// The sound of the computer for the interface: what the server has, and the preferences of Orla about it.
class Sound : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // Without a server nothing else here has a meaning.
    Q_PROPERTY(bool available READ isAvailable NOTIFY changed)
    // Of the output in use, which may be none.
    Q_PROPERTY(Orla::SoundDevice output READ output NOTIFY changed)
    Q_PROPERTY(int volume READ volume WRITE setVolume NOTIFY changed)
    Q_PROPERTY(bool muted READ isMuted WRITE setMuted NOTIFY changed)
    Q_PROPERTY(int balance READ balance WRITE setBalance NOTIFY changed)
    // Of the input in use.
    Q_PROPERTY(Orla::SoundDevice input READ input NOTIFY changed)
    Q_PROPERTY(int inputVolume READ inputVolume WRITE setInputVolume NOTIFY changed)
    Q_PROPERTY(bool inputMuted READ isInputMuted WRITE setInputMuted NOTIFY changed)

    // The models keep each item while its values change. The lists are for what goes through all of them.
    Q_PROPERTY(QAbstractItemModel *outputs READ outputs CONSTANT)
    Q_PROPERTY(QAbstractItemModel *inputs READ inputs CONSTANT)
    Q_PROPERTY(QAbstractItemModel *programs READ programs CONSTANT)
    Q_PROPERTY(QList<Orla::SoundDevice> outputList READ outputList NOTIFY changed)
    Q_PROPERTY(QList<Orla::SoundDevice> inputList READ inputList NOTIFY changed)
    Q_PROPERTY(QList<Orla::SoundProgram> programList READ programList NOTIFY changed)

    // How loud the output is now, from 0 to 1. Only followed while "metering" is on.
    Q_PROPERTY(double level READ level NOTIFY levelChanged)
    Q_PROPERTY(bool metering READ isMetering WRITE setMetering NOTIFY meteringChanged)

    // Decibels of the five bands: 60, 230, 910, 3600 and 14000 hertz.
    Q_PROPERTY(QList<int> equalizer READ equalizer WRITE setEqualizer NOTIFY preferencesChanged)
    Q_PROPERTY(bool mono READ isMono WRITE setMono NOTIFY preferencesChanged)
    Q_PROPERTY(bool effects READ hasEffects WRITE setEffects NOTIFY preferencesChanged)
    Q_PROPERTY(QString timbre READ timbre WRITE setTimbre NOTIFY preferencesChanged)
    Q_PROPERTY(int effectsVolume READ effectsVolume WRITE setEffectsVolume NOTIFY preferencesChanged)
    // Of soundEffects(): those that are not heard, also when the others are.
    Q_PROPERTY(QStringList silenced READ silenced NOTIFY preferencesChanged)
    // Whether the volume of the output can go above 100%, and the most that it can have now.
    Q_PROPERTY(bool amplified READ isAmplified WRITE setAmplified NOTIFY preferencesChanged)
    Q_PROPERTY(int volumeLimit READ volumeLimit NOTIFY preferencesChanged)

public:
    explicit Sound(const KSharedConfig::Ptr &config, QObject *parent = nullptr);
    static Sound *create(QQmlEngine *engine, QJSEngine *);

    [[nodiscard]] bool isAvailable() const
    {
        return m_server.state().available;
    }
    [[nodiscard]] SoundDevice output() const
    {
        return inUse(m_server.state().outputs);
    }
    [[nodiscard]] int volume() const
    {
        return output().volume;
    }
    [[nodiscard]] bool isMuted() const
    {
        return output().muted;
    }
    [[nodiscard]] int balance() const
    {
        return output().balance;
    }
    [[nodiscard]] SoundDevice input() const
    {
        return inUse(m_server.state().inputs);
    }
    [[nodiscard]] int inputVolume() const
    {
        return input().volume;
    }
    [[nodiscard]] bool isInputMuted() const
    {
        return input().muted;
    }
    [[nodiscard]] QAbstractItemModel *outputs()
    {
        return &m_outputs;
    }
    [[nodiscard]] QAbstractItemModel *inputs()
    {
        return &m_inputs;
    }
    [[nodiscard]] QAbstractItemModel *programs()
    {
        return &m_programs;
    }
    [[nodiscard]] QList<SoundDevice> outputList() const
    {
        return m_server.state().outputs;
    }
    [[nodiscard]] QList<SoundDevice> inputList() const
    {
        return m_server.state().inputs;
    }
    [[nodiscard]] QList<SoundProgram> programList() const
    {
        return m_programs.items();
    }
    [[nodiscard]] double level() const
    {
        return m_level;
    }
    [[nodiscard]] bool isMetering() const
    {
        return m_metering;
    }
    [[nodiscard]] QList<int> equalizer() const;
    [[nodiscard]] bool isMono() const
    {
        return m_preferences.values().mono;
    }
    [[nodiscard]] bool hasEffects() const
    {
        return m_preferences.values().effects;
    }
    [[nodiscard]] QString timbre() const
    {
        return m_preferences.values().timbre;
    }
    [[nodiscard]] int effectsVolume() const
    {
        return m_preferences.values().effectsVolume;
    }
    [[nodiscard]] QStringList silenced() const
    {
        return m_preferences.values().silenced;
    }
    [[nodiscard]] bool isAmplified() const
    {
        return m_preferences.values().amplified;
    }
    [[nodiscard]] int volumeLimit() const
    {
        return isAmplified() ? SoundServer::loudest : 100;
    }

    // A volume that is chosen also ends the silence, as in the prototype.
    void setVolume(int percent);
    void setMuted(bool muted);
    void setBalance(int balance);
    void setInputVolume(int percent);
    void setInputMuted(bool muted);
    void setMetering(bool metering);
    void setEqualizer(const QList<int> &gains);
    void setMono(bool mono)
    {
        change(&SoundPreferences::mono, mono);
    }
    void setEffects(bool effects)
    {
        change(&SoundPreferences::effects, effects);
    }
    void setTimbre(const QString &timbre)
    {
        change(&SoundPreferences::timbre, timbre);
    }
    void setEffectsVolume(int percent)
    {
        change(&SoundPreferences::effectsVolume, percent);
    }
    // Without it, an output that was above 100% goes back there.
    void setAmplified(bool amplified);

    // The applications have better names than those that their programs give to the server.
    void setRecognize(Recognize recognize);

    Q_INVOKABLE void useOutput(const QString &id);
    Q_INVOKABLE void useInput(const QString &id);
    Q_INVOKABLE void setProgramVolume(const QString &program, int percent);
    // One of soundEffects(). Nothing is heard when the person does not want it, or while the output is silent.
    Q_INVOKABLE void play(const QString &effect);
    // One after the other, because the person asked to hear how they are. Also those that they do not want.
    Q_INVOKABLE void listen(const QStringList &effects);
    Q_INVOKABLE void setSilenced(const QStringList &effects, bool silenced);

Q_SIGNALS:
    void changed();
    // The phones or the speaker that played went away, and now everybody around hears it.
    void outputLost();
    void levelChanged();
    void meteringChanged();
    void preferencesChanged();
    // The change was refused or could not be written. The properties keep what is stored.
    void saveFailed();

private:
    [[nodiscard]] static SoundDevice inUse(const QList<SoundDevice> &devices);
    void take();
    void watchOutput();
    [[nodiscard]] QList<SoundProgram> recognized(QList<SoundProgram> programs) const;
    void save(const SoundPreferences &next);
    template <typename Value>
    void change(Value SoundPreferences::*preference, const Value &value)
    {
        SoundPreferences next = m_preferences.values();
        next.*preference = value;
        save(next);
    }

    SoundServer m_server;
    SoundDevices m_outputs;
    SoundDevices m_inputs;
    SoundPrograms m_programs;
    Recognize m_recognize;
    StoredValues<SoundPreferences> m_preferences;
    KConfigWatcher::Ptr m_watcher;
    // The last output in use that somebody can take away.
    SoundDevice m_portable;
    QElapsedTimer m_sincePortable; // Since another one took its place. Not valid while it is in use.
    double m_level = 0;
    bool m_metering = false;
    QString m_played;
    QElapsedTimer m_sincePlayed;
};
} // namespace Orla
