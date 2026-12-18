#include <stdio.h>
#include <stdlib.h>
#include <getopt.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <vector>
#include <jack/jack.h>

#include <QApplication>
#include <QDir>
#include <QString>
#include <QLibraryInfo>
#include <QLocale>
#include <QObject>
#include <QTranslator>

#include "mainwindow.h"
#include "msoptions.h"
#include "config.h"
#include "main.h"
#include "resources.h"


#define AMSDIR ".alsamodular"

/* long-only options */
enum { OPT_NO_AUTOCONNECT = 256 };

static struct option options[] = {
         {"jack", 0, 0, 'J'},
#ifdef JACK_SESSION
         {"jack_session_uuid", 1, 0, 'U' },
#endif
         {"alsa", 0, 0, 'A'},
         {"device", 1, 0, 'd'},
#if defined (HAVE_CLALSADRV_API2) || defined (HAVE_LIBZITA_ALSA_PCMI)
         {"capture", 1, 0, 'C'},
         {"playback", 1, 0, 'P'},
#endif
         {"periodsize", 1, 0, 'p'},
         {"nfrag", 1, 0, 'n'},
         {"rate", 1, 0, 'r'},
         {"in", 1, 0, 'i'},
         {"out", 1, 0, 'o'},
         {"poly", 1, 0, 'y'},
         {"edge", 1, 0, 'e'},
         {"presetdir", 1, 0, 'D'},
         {"nogui", 0, 0, 'g'},
         {"help", 0, 0, 'h'},
         {"verbose", 0, 0, 'v'},
         {"version", 0, 0, 'V'},
         {"name", 1, 0, 'N'},
         {"no-autoconnect", 0, 0, OPT_NO_AUTOCONNECT},
         {0, 0, 0, 0}};


QTextStream StdOut(stdout);
QTextStream StdErr(stderr);

/* Limits for numeric command line options (Spec S24). MAXPOLY etc. size
   fixed arrays, so a larger value would overflow them. */
#define MINIMUM_PERIODSIZE 16
#define MAXIMUM_PERIODS 64
#define MINIMUM_RATE 8000
#define MAXIMUM_RATE 384000

static void badOptValue(const char *name, const char *arg, const char *range)
{
  fprintf(stderr, "ams: invalid value '%s' for --%s (expected %s)\n", arg, name,
          range);
  exit(EXIT_FAILURE);
}

/* Whole decimal number in [lo, hi], else print an error and exit */
static int parseIntOpt(const char *name, const char *arg, long lo, long hi)
{
  char *end;
  errno = 0;
  long v = strtol(arg, &end, 10);
  if (end == arg || *end != '\0' || errno == ERANGE || v < lo || v > hi) {
    char range[64];
    snprintf(range, sizeof(range), "a whole number %ld..%ld", lo, hi);
    badOptValue(name, arg, range);
  }
  return (int)v;
}

/* Number in [lo, hi], else print an error and exit */
static float parseFloatOpt(const char *name, const char *arg, double lo,
                           double hi)
{
  char *end;
  errno = 0;
  double v = strtod(arg, &end);
  if (end == arg || *end != '\0' || errno == ERANGE || !(v >= lo && v <= hi)) {
    char range[64];
    snprintf(range, sizeof(range), "a number %g..%g", lo, hi);
    badOptValue(name, arg, range);
  }
  return (float)v;
}

QString amsRcPath(const QString &synthName)
{
  return QString("%1/" AMSDIR "/%2.cfg").arg(QDir::homePath())
      .arg(synthName);
}

QString amsSynthName(const QString &name, unsigned int index)
{
  return QString("%1_%2").arg(name).arg(index);
}

int makeSynthName(QString &name)
{
    int fd;

    QDir amshome = QDir(QDir::homePath());
    if (!amshome.exists(AMSDIR)) {
        if (!amshome.mkdir(AMSDIR)) {
            qWarning("%s", QObject::tr("Could not create ams home "
                        "directory.").toLatin1().constData());
            return -1;
        }
    }

    for (unsigned int index = 1; index <= 9; index++) {
        QString rcPath = amsRcPath(amsSynthName(name, index));
        //StdOut << "Resource file path: " << rcPath << QT_ENDL;
        fd = open(rcPath.toLatin1().data(), O_CREAT|O_RDWR, 0666);
        if (fd == -1) {
            qWarning("%s", QObject::tr("Failed to open file '%1'")
                    .arg(rcPath).toLatin1().constData());
            return -1;
        }

        struct flock lock = {F_WRLCK, SEEK_SET, 0, 0, 0};
        if (fcntl(fd, F_SETLK, &lock) == -1) {
            close(fd);
            StdOut << "File occupied: " << rcPath << QT_ENDL;
        } else {
            lock.l_type = F_RDLCK;
            if (fcntl(fd, F_SETLK, &lock) == -1) {
                qWarning("%s", QObject::tr("Ooops in %1 at %2")
                        .arg(__FUNCTION__).arg(__LINE__).toLatin1().constData());
                return -1;
            }
            name = amsSynthName(name, index);
            return fd;
        }
    }
    qWarning("%s", QObject::tr("Client name '%1' occupied.").arg(name)
            .toLatin1().constData());
    return -1;
}


/* Spec S14: on a PipeWire desktop libjack (jackd2) finds no JACK server.
   Then start ams again under pw-jack, so it gets JACK through PipeWire
   (low latency, auto-connect). Not with -A, not twice (AMS_PWJACK), not
   when a JACK server answers, not without PipeWire or pw-jack: in those
   cases this returns and ams goes on as before. */
static void reexecUnderPwJack(const std::vector<char *>& args, int verbose)
{
    if (getenv("AMS_PWJACK"))
        return;
    const char *rt = getenv("XDG_RUNTIME_DIR");
    if (!rt || access((QString(rt) + "/pipewire-0").toLocal8Bit().constData(),
                F_OK) != 0)
        return;

    jack_status_t status;
    jack_client_t *probe = jack_client_open("ams-probe", JackNoStartServer,
            &status);
    if (probe) {
        jack_client_close(probe);
        return;
    }

    std::vector<char *> pwArgs;
    pwArgs.push_back(const_cast<char *>("pw-jack"));
    pwArgs.insert(pwArgs.end(), args.begin(), args.end());
    pwArgs.push_back(NULL);

    setenv("AMS_PWJACK", "1", 1);
    if (verbose)
        qWarning("No JACK server; starting again under pw-jack");
    execvp("pw-jack", pwArgs.data());
    /* pw-jack not installed: go on without it */
    if (verbose)
        qWarning("pw-jack not found: %s", strerror(errno));
}

int main(int argc, char *argv[])
{
  char aboutText[] = AMS_LONGNAME " " VERSION;
  /* copy before QApplication and getopt change argv */
  std::vector<char *> origArgs(argv, argv + argc);
  QApplication app(argc, argv);

  // translator for Qt library strings
  QTranslator qtTr;
  QLocale loc = QLocale::system();

  if (qtTr.load(QString("qt_") + loc.name(),
              QLibraryInfo::location(QLibraryInfo::TranslationsPath)))
      app.installTranslator(&qtTr);

  // translator for ams strings
  QTranslator amsTr;

  if (amsTr.load(QString("ams_") + loc.name(), TRANSLATIONSDIR))
      app.installTranslator(&amsTr);

  int getopt_return;
  int option_index;
  QString pcmname = DEFAULT_PCMNAME;
  bool deviceGiven = false;     /* no device: desktop sound, Spec S14 */
  ModularSynthOptions msoptions;

  msoptions.synthName = "ams";
  msoptions.cname = "";
  msoptions.pname = "";
  msoptions.frsize = DEFAULT_PERIODSIZE;
  msoptions.fsamp = DEFAULT_RATE;
  msoptions.ncapt = DEFAULT_CAPT_PORTS;
  msoptions.nfrags = DEFAULT_PERIODS;
  msoptions.nplay = DEFAULT_PLAY_PORTS;
  msoptions.poly = 1;
  msoptions.edge = 1.0;
  msoptions.noGui = false;
  msoptions.presetName = "";
  msoptions.presetPath = "";
  msoptions.havePreset = false;
  msoptions.havePresetPath = false;
  msoptions.forceJack = false;
  msoptions.forceAlsa = false;
  msoptions.noAutoConnect = false;
  msoptions.verbose = 0;
#ifdef JACK_SESSION
  msoptions.global_jack_session_uuid = "";
#endif
#ifdef NSM_SUPPORT
  msoptions.execName = argv[0];
#endif

  while ((getopt_return = getopt_long(argc, argv,
                  "AaD:d:e:ghi:JjN:n:o:p:r:vVy:"
#ifdef JACK_SESSION
                  "U:"
#endif
#if defined (HAVE_CLALSADRV_API2) || defined (HAVE_LIBZITA_ALSA_PCMI)
                  "C:P:"
#endif
                  , options, &option_index)) >= 0) {
    switch(getopt_return) {
    case 'J':
    case 'j':
        msoptions.forceJack = true;
        msoptions.forceAlsa = false;
        break;
#ifdef JACK_SESSION
    case 'U':
        msoptions.global_jack_session_uuid = QString(optarg);
        break;
#endif
    case 'A':
    case 'a':
        msoptions.forceJack = false;
        msoptions.forceAlsa = true;
        break;
    case 'd':
        pcmname = optarg;
        deviceGiven = true;
        break;
#if defined (HAVE_CLALSADRV_API2) || defined (HAVE_LIBZITA_ALSA_PCMI)
    case 'C':
        msoptions.cname = optarg;
        break;
    case 'P':
        msoptions.pname = optarg;
        break;
#endif
    case 'p':
      msoptions.frsize = parseIntOpt("periodsize", optarg, MINIMUM_PERIODSIZE,
                                     MAXIMUM_PERIODSIZE);
      break;
    case 'n':
      msoptions.nfrags = parseIntOpt("nfrag", optarg, 1, MAXIMUM_PERIODS);
      break;
    case 'r':
      msoptions.fsamp = parseIntOpt("rate", optarg, MINIMUM_RATE, MAXIMUM_RATE);
      break;
    case 'i':
      msoptions.ncapt = parseIntOpt("in", optarg, 0, MAX_CAPT_PORTS);
      break;
    case 'o':
      msoptions.nplay = parseIntOpt("out", optarg, 0, MAX_PLAY_PORTS);
      break;
    case 'y':
      msoptions.poly = parseIntOpt("poly", optarg, 1, MAXPOLY);
      break;
    case 'e':
      msoptions.edge = parseFloatOpt("edge", optarg, 0.0, 10.0);
      break;
    case 'D':
        msoptions.presetPath = optarg;
        msoptions.havePresetPath = true;
        break;
    case 'g':
        msoptions.noGui = true;
        break;
    case 'v':
        msoptions.verbose++;
        break;
    case 'V':
        printf("%s\n", aboutText);
        exit(EXIT_SUCCESS);
        break;
    case 'N':
        msoptions.synthName += optarg;
        break;
    case OPT_NO_AUTOCONNECT:
        msoptions.noAutoConnect = true;
        break;
    case 'h':
	printf("%s\n\n", aboutText);
	printf("Usage:\tams [OPTION]... [PRESETFILE]\n\nOptions:\n");
        printf("  -J, --jack                    Force JACK\n");
#ifdef JACK_SESSION
        printf("  -U, --jack_session_uuid       JACK session UUID\n");
#endif
        printf("  -A, --alsa                    Force ALSA\n");
        printf("    -d, --device <device>       ALSA device, e.g. %s\n"
               "                                [none: desktop sound (pipewire, pulse\n"
               "                                or default), playback only]\n", DEFAULT_PCMNAME);
#if defined (HAVE_CLALSADRV_API2) || defined (HAVE_LIBZITA_ALSA_PCMI)
        printf("    -C, --capture <device>        Capture device\n");
        printf("    -P, --playback <device>       Playback device\n");
#endif
        printf("    -p, --periodsize <frames>     Period size [%d]\n", DEFAULT_PERIODSIZE);
        printf("    -n, --nfrag <nfrags>          Number of fragments [%d]\n", DEFAULT_PERIODS);
        printf("    -r, --rate <samples/s>        Samplerate [%d]\n", DEFAULT_RATE);
        printf("  -i, --in <num>                Number of ALSA/JACK input ports\n");
        printf("  -o, --out <num>               Number of ALSA/JACK output ports\n");
        printf("  -y, --poly <1..%d>           Polyphony [1]\n", MAXPOLY);
        printf("  -e, --edge <0..10>            VCO Edge [1.0]\n");
        printf("  -D, --presetdir <dir>         Preset directory\n");
        printf("  -g, --nogui                   Start without GUI\n");
        printf("  -h, --help                    Show this message\n");
        printf("  -v, --verbose 		verbose warning messages\n");
        printf("  -V, --version			Display program version information\n");
        printf("  -N, --name <name>             ALSA/JACK clientname, windowtitle\n");
        printf("      --no-autoconnect          Do not connect audio outputs and MIDI\n"
               "                                keyboards automatically (this session)\n\n");

        exit(EXIT_SUCCESS);
        break;
    }
  }

  /* Without -d/-C/-P, cname and pname stay empty: ModularSynth::go() then
     plays through the desktop sound server (Spec S14) */
#if defined (HAVE_CLALSADRV_API2) || defined (HAVE_LIBZITA_ALSA_PCMI)
  if (msoptions.cname.isEmpty() && msoptions.pname.isEmpty() && deviceGiven) {
      msoptions.cname = pcmname;
      msoptions.pname = pcmname;
  }
#else
  if (deviceGiven) {
      msoptions.cname = pcmname;
      msoptions.pname = pcmname;
  }
#endif

  if (optind < argc){
      msoptions.presetName = argv[optind];
      msoptions.havePreset = true;
  }

  if (!msoptions.forceAlsa)
      reexecUnderPwJack(origArgs, msoptions.verbose);

  msoptions.rcFd = makeSynthName(msoptions.synthName);
  if (msoptions.rcFd == -1)
      exit(1);

  MainWindow* top = new MainWindow(msoptions);
  Q_CHECK_PTR(top);

  return app.exec();
}
