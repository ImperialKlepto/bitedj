// bitedj-sz-mappingcheck: prüft ein MIDI-Mapping ohne Controller.
//
// Startet die ganze Anwendung ohne Bildschirm (Qt-Plattform "offscreen", neues
// Einstellungsverzeichnis), lädt ein Mapping auf einen simulierten
// MIDI-Controller und schickt für jede Eingabe-Bindung des Mappings
// Nachrichten hinein. Das Skript läuft dabei gegen die echte Engine mit den
// echten Controls. Auf stderr erscheint vor jeder Nachricht eine Zeile
// "MIDI ...", danach folgen die Warnungen der Anwendung dazu ("Unknown
// control", Skriptfehler). sz/tools/mappingcheck.py wertet die Ausgabe aus.
//
//     bitedj-sz-mappingcheck [--decks 2|4] [--controls DATEI] mapping.midi.xml
//
// Exit-Code 0: das Mapping wurde geladen und alle Nachrichten sind durch;
// 2: die Anwendung oder das Mapping ließ sich nicht starten.
//
// Der Start der Anwendung folgt src/test/visual/main.cpp.

#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QThread>
#include <QTimer>
#include <algorithm>
#include <cstdio>
#include <memory>
#include <vector>

#include "config.h"
#include "control/control.h"
#include "controllers/controllermanager.h"
#include "controllers/legacycontrollermappingfilehandler.h"
#include "controllers/midi/legacymidicontrollermapping.h"
#include "controllers/midi/midicontroller.h"
#include "controllers/midi/midimessage.h"
#include "controllers/midi/midiutils.h"
#include "coreservices.h"
#include "errordialoghandler.h"
#include "mixxxapplication.h"
#include "mixxxmainwindow.h"
#include "preferences/configobject.h"
#include "util/cmdlineargs.h"
#include "util/logging.h"
#include "util/time.h"

namespace {

constexpr int kErrorExitCode = 2;

/// Ein MIDI-Controller ohne Gerät: nimmt alles an, was das Mapping sendet, und
/// lässt sich Nachrichten unterschieben, als kämen sie vom Gerät.
class SimulatedMidiController : public MidiController {
  public:
    SimulatedMidiController()
            : MidiController(QStringLiteral("SZ mapping check")) {
        setInputDevice(true);
        setOutputDevice(true);
    }
    ~SimulatedMidiController() override {
        if (isOpen()) {
            close();
        }
    }

    int open() override {
        startEngine();
        const bool applied = applyMapping();
        setOpen(true);
        return applied ? 0 : -1;
    }

    int close() override {
        // Wie PortMidiController::close(): erst das Skript beenden (ruft
        // dessen shutdown()), dann die LED-Ausgaben abbauen.
        stopEngine();
        MidiController::close();
        setOpen(false);
        return 0;
    }

    void inject(unsigned char status, unsigned char control, unsigned char value) {
        receivedShortMessage(status, control, value, mixxx::Time::elapsed());
    }

    int sentMessages() const {
        return m_sentMessages;
    }

  protected:
    void sendShortMsg(unsigned char, unsigned char, unsigned char) override {
        ++m_sentMessages;
    }
    void sendBytes(const QByteArray&) override {
        ++m_sentMessages;
    }

  private:
    int m_sentMessages = 0;
};

void say(const QString& line) {
    fprintf(stderr, "%s\n", qPrintable(line));
    fflush(stderr);
}

QString hex(unsigned char value) {
    return QStringLiteral("0x%1").arg(value, 2, 16, QLatin1Char('0')).toUpper().replace(
            QLatin1Char('X'), QLatin1Char('x'));
}

/// Die Werte, mit denen eine Bindung ausprobiert wird: Tasten gedrückt und
/// losgelassen, Regler und Encoder knapp über und unter der Mitte sowie an
/// beiden Enden.
QList<unsigned char> valuesFor(unsigned char status) {
    switch (MidiUtils::opCodeFromStatus(status)) {
    case MidiOpCode::NoteOn:
        return {0x7F, 0x00};
    case MidiOpCode::NoteOff:
        return {0x00};
    case MidiOpCode::ControlChange:
        return {0x41, 0x3F, 0x7F, 0x00};
    default:
        return {0x40};
    }
}

void dumpControls(const QString& fileName) {
    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        say(QStringLiteral("mappingcheck: cannot write %1").arg(fileName));
        return;
    }
    QStringList lines;
    const auto controls = ControlDoublePrivate::getAllInstances();
    for (const auto& pControl : controls) {
        if (pControl) {
            lines.append(pControl->getKey().group + QLatin1Char(',') + pControl->getKey().item);
        }
    }
    lines.sort();
    file.write(lines.join(QLatin1Char('\n')).toUtf8());
    file.write("\n");
}

/// Legt eine Kopie des Mappings an, die vor den eigenen Skripten
/// mappingcheck-shim.js lädt. Die Skripte des Mappings selbst findet die
/// Anwendung in res/controllers; ein Mapping von woanders bringt seine
/// Skripte deshalb als Kopie mit.
QString addShim(const QString& mappingFile, const QDir& controllersDir, const QDir& tempDir) {
    QFile original(mappingFile);
    if (!original.open(QIODevice::ReadOnly)) {
        return QString();
    }
    QByteArray xml = original.readAll();
    const QByteArray tag = QByteArrayLiteral("<scriptfiles>");
    const auto position = xml.indexOf(tag);
    if (position < 0) {
        return QString();
    }
    xml.insert(position + tag.size(),
            QByteArrayLiteral("<file filename=\"mappingcheck-shim.js\"/>"));
    const QString copyName = tempDir.filePath(QFileInfo(mappingFile).fileName());
    QFile copy(copyName);
    if (!copy.open(QIODevice::WriteOnly) || copy.write(xml) != xml.size()) {
        return QString();
    }
    const QDir originalDir = QFileInfo(mappingFile).absoluteDir();
    if (originalDir != controllersDir) {
        const QStringList scripts = originalDir.entryList({QStringLiteral("*.js")}, QDir::Files);
        for (const QString& script : scripts) {
            QFile::copy(originalDir.filePath(script), tempDir.filePath(script));
        }
    }
    if (!QFile::copy(QStringLiteral(BITEDJ_SZ_SOURCE_DIR "/sz/tools/mappingcheck-shim.js"),
                tempDir.filePath(QStringLiteral("mappingcheck-shim.js")))) {
        return QString();
    }
    return copyName;
}

bool runCheck(const QString& mappingFile,
        const QString& controllersDir,
        const QString& controlsFile) {
    QTemporaryDir shimDir;
    const QString shimmedFile = shimDir.isValid()
            ? addShim(mappingFile, QDir(controllersDir), QDir(shimDir.path()))
            : QString();
    if (shimmedFile.isEmpty()) {
        say(QStringLiteral("mappingcheck: cannot prepare %1").arg(mappingFile));
        return false;
    }
    const std::shared_ptr<LegacyControllerMapping> pMapping =
            LegacyControllerMappingFileHandler::loadMapping(
                    QFileInfo(shimmedFile), QDir(controllersDir));
    const auto pMidiMapping = std::dynamic_pointer_cast<LegacyMidiControllerMapping>(pMapping);
    if (!pMidiMapping) {
        say(QStringLiteral("mappingcheck: %1 is not a MIDI mapping").arg(mappingFile));
        return false;
    }

    if (!controlsFile.isEmpty()) {
        dumpControls(controlsFile);
    }

    // In der Reihenfolge von Status und Nummer, damit zwei Läufe dieselbe
    // Ausgabe geben (das Mapping hält die Bindungen in einem Hash).
    QList<MidiInputMapping> inputs = pMidiMapping->getInputMappings().values();
    std::sort(inputs.begin(), inputs.end(), [](const auto& a, const auto& b) {
        return a.key.status != b.key.status
                ? a.key.status < b.key.status
                : a.key.control < b.key.control;
    });

    // Bindungen, die im XML direkt auf ein Control zeigen, und LED-Ausgaben.
    for (const MidiInputMapping& input : std::as_const(inputs)) {
        const auto* pKey = std::get_if<ConfigKey>(&input.control);
        if (pKey && !input.options.testFlag(MidiOption::Script)) {
            say(QStringLiteral("USE xml-input %1 %2").arg(pKey->group, pKey->item));
        }
    }
    const QList<ConfigKey> outputs = pMidiMapping->getOutputMappings().uniqueKeys();
    for (const ConfigKey& key : outputs) {
        say(QStringLiteral("USE xml-output %1 %2").arg(key.group, key.item));
    }

    SimulatedMidiController controller;
    controller.setMapping(pMapping);
    say(QStringLiteral("CHECK init"));
    if (controller.open() != 0) {
        say(QStringLiteral("mappingcheck: the mapping could not be applied"));
        return false;
    }
    QCoreApplication::processEvents();

    for (const MidiInputMapping& input : std::as_const(inputs)) {
        const auto values = valuesFor(input.key.status);
        for (const unsigned char value : values) {
            say(QStringLiteral("MIDI %1 %2 %3 %4")
                            .arg(hex(input.key.status),
                                    hex(input.key.control),
                                    hex(value),
                                    input.description));
            controller.inject(input.key.status, input.key.control, value);
            QCoreApplication::processEvents();
        }
    }

    say(QStringLiteral("CHECK shutdown"));
    controller.close();
    QCoreApplication::processEvents();
    say(QStringLiteral("CHECK done inputs=%1 sent=%2")
                    .arg(inputs.size())
                    .arg(controller.sentMessages()));
    return true;
}

} // anonymous namespace

int main(int argc, char* argv[]) {
    qputenv("QT_QPA_PLATFORM", "offscreen");
    qputenv("QT_QPA_OFFSCREEN_NO_GLX", "1");
    qunsetenv("DISPLAY");
    qunsetenv("WAYLAND_DISPLAY");

    QStringList arguments;
    for (int i = 0; i < argc; ++i) {
        arguments.append(QString::fromLocal8Bit(argv[i]));
    }
    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Bite DJ MIDI mapping check"));
    parser.addHelpOption();
    const QCommandLineOption decksOption(QStringLiteral("decks"),
            QStringLiteral("Settings -> General -> Decks: 2 or 4."),
            QStringLiteral("count"),
            QStringLiteral("4"));
    const QCommandLineOption controlsOption(QStringLiteral("controls"),
            QStringLiteral("Write the list of all controls of the running application here."),
            QStringLiteral("file"));
    const QCommandLineOption resourceOption(QStringLiteral("resource-path"),
            QStringLiteral("The application's res/ directory."),
            QStringLiteral("dir"),
            QStringLiteral(BITEDJ_SZ_SOURCE_DIR "/res"));
    parser.addOptions({decksOption, controlsOption, resourceOption});
    parser.addPositionalArgument(QStringLiteral("mapping"), QStringLiteral("The .midi.xml file."));
    parser.process(arguments);
    if (parser.positionalArguments().size() != 1) {
        fputs("mappingcheck: give exactly one mapping file\n", stderr);
        return kErrorExitCode;
    }
    const QString mappingFile = QFileInfo(parser.positionalArguments().first()).absoluteFilePath();
    const QString controlsFile = parser.isSet(controlsOption)
            ? QFileInfo(parser.value(controlsOption)).absoluteFilePath()
            : QString();

    const QString controllersDir =
            QDir(parser.value(resourceOption)).absoluteFilePath(QStringLiteral("controllers"));

    // Ein frisches Profil, damit nichts aus ~/.bitedj mitspielt.
    QTemporaryDir settingsDir;
    if (!settingsDir.isValid()) {
        fputs("mappingcheck: cannot create a settings directory\n", stderr);
        return kErrorExitCode;
    }
    {
        ConfigObject<ConfigValue> config(
                QDir(settingsDir.path()).filePath(MIXXX_SETTINGS_FILE),
                QString(),
                QString());
        config.set(ConfigKey(QStringLiteral("[BiteDJ]"), QStringLiteral("four_decks")),
                ConfigValue(parser.value(decksOption) == QStringLiteral("4") ? 1 : 0));
        config.save();
    }

    const QByteArray program = QByteArray(argv[0]);
    const QList<QByteArray> appArguments = {program,
            QByteArrayLiteral("--settings-path"),
            settingsDir.path().toLocal8Bit(),
            QByteArrayLiteral("--resource-path"),
            parser.value(resourceOption).toLocal8Bit(),
            QByteArrayLiteral("--log-level"),
            QByteArrayLiteral("warning")};
    std::vector<char*> appArgv;
    for (const QByteArray& argument : appArguments) {
        appArgv.push_back(const_cast<char*>(argument.constData()));
    }
    int appArgc = static_cast<int>(appArgv.size());
    appArgv.push_back(nullptr);

    QCoreApplication::setOrganizationDomain(QStringLiteral("mixxx.org"));
#ifdef MIXXX_USE_QOPENGL
    QApplication::setAttribute(Qt::AA_ShareOpenGLContexts);
#endif
    CmdlineArgs& args = CmdlineArgs::Instance();
    if (!args.parse(appArgc, appArgv.data())) {
        return kErrorExitCode;
    }
    QThread::currentThread()->setObjectName(QStringLiteral("Main"));
    ErrorDialogHandler::instance();

    MixxxApplication app(appArgc, appArgv.data());

    int exitCode = kErrorExitCode;
    {
        const auto pCoreServices = std::make_shared<mixxx::CoreServices>(args, &app);
        MixxxMainWindow mainWindow(pCoreServices);
        app.processEvents();
        app.installEventFilter(&mainWindow);
        QObject::connect(pCoreServices.get(),
                &mixxx::CoreServices::initializationProgressUpdate,
                &mainWindow,
                &MixxxMainWindow::initializationProgressUpdate);

        pCoreServices->initialize(&app);
#ifdef MIXXX_USE_QOPENGL
        mainWindow.initializeQOpenGL();
#else
        mainWindow.initialize();
#endif
        pCoreServices->getControllerManager()->setUpDevices();

        if (ErrorDialogHandler::instance()->checkError()) {
            fputs("mappingcheck: the application failed to start\n", stderr);
        } else {
            mainWindow.resize(800, 480);
            mainWindow.show();
            // Erst prüfen, wenn Skin und Decks stehen.
            QTimer::singleShot(1500, &app, [&]() {
                exitCode = runCheck(mappingFile, controllersDir, controlsFile)
                        ? 0
                        : kErrorExitCode;
                app.quit();
            });
            app.exec();
        }
    }
    mixxx::Logging::shutdown();
    return exitCode;
}
