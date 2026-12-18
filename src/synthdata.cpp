#include <sys/time.h>
#include <sys/resource.h>
#include <math.h>
#include <pthread.h>
#if defined(__x86_64__) || defined(__SSE__)
#include <xmmintrin.h>
#endif
#include <QApplication>
#include <qobject.h>
#include <qstring.h>
#include <QFont>
#include <QObject>

#include "guiwidget.h"
#include "midiwidget.h"
#include "synthdata.h"
#include "m_advmcv.h"
#include "m_env.h"
#include "m_vcenv.h"
#include "m_vcenv2.h"
#include "m_pcmout.h"
#include "m_pcmin.h"
#include "m_advenv.h"
#include "m_dynamicwaves.h"
#include "m_wavout.h"
#include "m_midiout.h"
#include "m_scope.h"
#include "resources.h"


union uf {
  struct {
    unsigned int mant:	23;
    unsigned int exp:	8;
    unsigned int sign:	1;
  } p;
  float f;
  unsigned u;
};

float SynthData::exp2_data[EXP2_BUF_LEN];

#ifdef JACK_SESSION
static const char JSFILENAME[] = "file.ams";
#endif


SynthData::SynthData(QObject* parent, const ModularSynthOptions& mso)
  : QObject(parent)
  , setAllNotesOff(false)
  , synthoptions(&mso)
  , edge(mso.edge)
  , poly(mso.poly)
  , port_sem(1)
  , name(mso.synthName)
  , bigFont("Helvetica", 10)
  , smallFont("Helvetica", 8)
  , activeMidiControllers(NULL)
  , framesDone(0)
  , framesGUIPinged(0)
{
  setObjectName("SynthData");
  if (pthread_mutex_init(&rtMutex, NULL) != 0) {
    StdErr << __PRETTY_FUNCTION__ << ": pthread_mutex_init() failed" << QT_ENDL;
    exit(-1);
  }
  if (pipe(pipeFd) < 0) {
    StdErr << __PRETTY_FUNCTION__ << ": pipe() failed" << QT_ENDL;
    exit(-1);
  }

  int l1, l2;
  double dphi, phi, dy, dyd;
  int decaytime;

  decaytime = (int)((float)WAVE_PERIOD / 16.0);
  initVoices();
  rate = 0;
  periods = 0;
  periodsize = 0;
  cyclesize = 0;
  doSynthesis = false;
  sustainFlag = false;
  midiChannel = -1;
  midi_in_port = -1;
  autoConnect = true;
  seq_handle = NULL;
  midiControllerMode = 0;
  colorPath = "";
  patchPath = "";
  rcPath = "";

  exp_data = (float *)malloc(EXP_TABLE_LEN * sizeof(float));
  wave_sine = (float *)malloc(WAVE_PERIOD * sizeof(float));
  wave_saw = (float *)malloc(WAVE_PERIOD * sizeof(float));
  wave_saw2 = (float *)malloc(WAVE_PERIOD * sizeof(float));
  wave_rect = (float *)malloc(WAVE_PERIOD * sizeof(float));
  wave_tri = (float *)malloc(WAVE_PERIOD * sizeof(float));

  dphi = 2.0 * M_PI / WAVE_PERIOD;
  phi = 0;
  for (l1 = 0; l1 < WAVE_PERIOD; l1++) {
    wave_sine[l1] = sin(phi);
    phi += dphi;
  }
  for (l1 = 0; l1 < EXP_TABLE_LEN; l1++)
    exp_data[l1] = exp(l1 / 1000.0 - 16.0);
  for (unsigned u = 0; u < EXP2_BUF_LEN; u++) {
    union uf e;
    e.f = exp2f((float)u / EXP2_BUF_LEN);
    e.p.exp = 0;
    exp2_data[u] = e.f;
  }
  dy = 2.0 / (float)(WAVE_PERIOD - decaytime);
  dyd = 2.0 / decaytime;
  l2 = 0;
  for (l1 = 0; l1 < (WAVE_PERIOD - decaytime)>>1; l1++)
    wave_saw[l2++] = (float)l1 * dy;

  for (l1 = 0; l1 < decaytime; l1++)
    wave_saw[l2++] = 1.0 - (float)l1 * dyd;

  for (l1 = 0; l1 < (WAVE_PERIOD - decaytime)>>1; l1++)
    wave_saw[l2++] = -1.0 + (float)l1 * dy;

  l2 = WAVE_PERIOD - 1;
  for (l1 = 0; l1 < (WAVE_PERIOD - decaytime)>>1; l1++)
    wave_saw2[l2--] = (float)l1 * dy;

  for (l1 = 0; l1 < decaytime; l1++)
    wave_saw2[l2--] = 1.0 - (float)l1 * dyd;

  for (l1 = 0; l1 < (WAVE_PERIOD - decaytime)>>1; l1++)
    wave_saw2[l2--] = -1.0 + (float)l1 * dy;

  l2 = 0;
  dyd = 4.0 / decaytime;
  for (l1 = 0; l1 < decaytime>>2; l1++)
    wave_rect[l2++] = (float)l1 * dyd;

  for (l1 = 0; l1 < (WAVE_PERIOD - decaytime)>>1; l1++)
    wave_rect[l2++] = 1.0;

  for (l1 = 0; l1 < decaytime>>1; l1++)
    wave_rect[l2++] = 1.0 - (float)l1 * dyd;

  for (l1 = 0; l1 < (WAVE_PERIOD - decaytime)>>1; l1++)
    wave_rect[l2++] = -1.0;

  for (l1 = 0; l1 < decaytime>>2; l1++)
    wave_rect[l2++] = -1.0 + (float)l1 * dyd;

  dy = 4.0 / (float)WAVE_PERIOD;
  for (l1 = 0; l1 < (WAVE_PERIOD>>2); l1++)
    wave_tri[l1] = (float)l1 * dy;

  for (l1 = (WAVE_PERIOD>>2); l1 < (WAVE_PERIOD >> 1) + (WAVE_PERIOD>>2); l1++)
    wave_tri[l1] = 1.0 - (float)(l1 - (WAVE_PERIOD>>2)) * dy;

  for (l1 = (WAVE_PERIOD >> 1) + (WAVE_PERIOD>>2); l1 < WAVE_PERIOD; l1++)
    wave_tri[l1] = -1.0 + (float)(l1 - (WAVE_PERIOD >> 1) - (WAVE_PERIOD>>2)) * dy;

  play_ports = 0;
  capt_ports = 0;
  withJack = false;
  withAlsa = false;
  jack_handle = NULL;
  alsa_handle = NULL;
  rw_pcm = NULL;
  rw_float = true;
  rw_buf = NULL;
  for (int i = 0; i < MAX_PLAY_PORTS / 2; i++) play_mods [i] = 0;
  for (int i = 0; i < MAX_CAPT_PORTS / 2; i++) capt_mods [i] = 0;
  colorBackground = QColor(COLOR_MAINWIN_BG);
  colorModuleBackground = QColor(COLOR_MODULE_BG);
  colorModuleBorder = QColor(195, 195, 195);
  colorModuleFont = QColor(255, 255, 255);
  colorPortFont = QColor(255, 255, 255);
  colorCable = QColor(180, 180, 180);
  colorJack = QColor(250, 200, 50);

#ifdef JACK_SESSION
    jsession_ev = NULL;
    js_filename = "";
#endif
}

void SynthData::initVoices()
{
  for (int l1 = 0; l1 < poly; ++l1) {
    notes[l1] = 0;
    velocity[l1] = 0;
    noteCounter[l1] = 1000000;
    sustainNote[l1] = false;
    channel[l1] = -1;
  }
}

void SynthData::stopPCM()
{
    if (withJack)
      closeJack();
    if (withAlsa)
      closeAlsa();
}

SynthData::~SynthData()
{
    free (exp_data);
    free (wave_sine);
    free (wave_saw);
    free (wave_saw2);
    free (wave_rect);
    free (wave_tri);
    if (poly > 0)
      free(zeroModuleData[0]);
    free (zeroModuleData);
    delete (midiWidget);
    delete (guiWidget);
}


int SynthData::getLadspaIDs(QString setName, QString pluginName, int *index, int *n)
{
  int subID1, subID2Name = -1, subID2Label = -1;
  QString qsn, qsl;

  setName = setName.trimmed();
  pluginName = pluginName.trimmed();
  subID1 = -1;
  QList<LadspaLib>::const_iterator li = ladspaLib.constBegin();
  for (int l1 = 0;
       li < ladspaLib.constEnd(); ++li, ++l1)
    if (setName == li->name.trimmed()) {
      subID1 = l1;

      QList<const LADSPA_Descriptor *>::const_iterator di =
	li->desc.constBegin();
      for (int l2 = 0; di < li->desc.constEnd(); ++di, ++l2) {
        qsl = (*di)->Label;
        qsn = (*di)->Name;
        if (pluginName == qsl.trimmed()) {
          subID2Label = l2;
          break;
        }
        if (pluginName == qsn.trimmed()) {
            // No break to give the priority to "Label"
            subID2Name = l2;
        }
      }
      break;
    }

  *index = subID1;
  // Use "Name" only if no match for "Label"
  *n = (subID2Label < 0) ? subID2Name : subID2Label;
  return( (subID1 >= 0) && ( (subID2Name >= 0) || (subID2Label >= 0) ) );
}

float SynthData::exp_table(float x) {

  int index;

  index = (int)((x + 16.0) * 1000.0);
  if (index >= EXP_TABLE_LEN) index = EXP_TABLE_LEN - 1;
  else if (index < 0) index = 0;
  return(exp_data[index]);
}

// float SynthData::exp_table_ln2(float x)
// { older version, less precise
//   int index = (int)(x * (float)(M_LN2 * 1000.0) + (float)(16.0 * 1000.0));
//   if (index >= EXP_TABLE_LEN)
//     index = EXP_TABLE_LEN - 1;
//   else
//     if (index < 0)
//       index = 0;
//   return exp_data[index];
// }
float SynthData::exp2_table(float f)
// { ultimate precision, slower
//   return __builtin_exp2f(f);
// }
{
  if (f < -16)
    return 0;

  union uf uf, uexp2;
  uf.f = f + 17;

  unsigned exp = (uf.u >> 23) - 0x7f;
  unsigned mant = uf.p.mant;

  unsigned e = exp;
  exp = 1 << e;
  exp += mant >> (23 - e);

  mant <<= e;
  mant &= (1<<23) - 1;
  mant >>= 23 - EXP2_DEPTH;

  uexp2.f = exp2_data[mant];
  uexp2.u |= (exp + 0x7F - 17) << 23;

  return uexp2.f;
}

void SynthData::create_zero_data(void)
{
  zeroModuleData = (float **) malloc(poly * sizeof(float *));
  for (int i = 0; i < poly; i++)
    if (i == 0) {
      zeroModuleData[0] = (float *) malloc(periodsize * sizeof(float));
      memset(zeroModuleData[0], 0, periodsize * sizeof(float));
    } else
      zeroModuleData[i] = zeroModuleData[0];
}


int SynthData::find_play_mod(void *M)
{
    for (int i = 0; i < play_ports / 2; i++)
        if (play_mods[i] == M)
            return i;
    return -1;
}

int SynthData::find_capt_mod(void *M)
{
    for (int i = 0; i < capt_ports / 2; i++)
        if (capt_mods[i] == M)
            return i;
    return -1;
}

void SynthData::set_capt_mod(unsigned int k, void *M)
{
  if (k < MAX_CAPT_PORTS / 2)
    capt_mods[k] = M;
}

void SynthData::set_play_mod(unsigned int k, void *M)
{
  if (k < MAX_PLAY_PORTS / 2)
    play_mods[k] = M;
}

static inline void setDenormalsToZero();

int SynthData::initAlsa(const QString& cname, const QString& pname,
        unsigned int fsamp, snd_pcm_uframes_t frsize,
        unsigned int nfrags, int ncapt, int nplay)
{
    withAlsa = true;
    ncapt &= ~1;
    nplay &= ~1;

#ifdef HAVE_LIBCLALSADRV
  #ifdef HAVE_CLALSADRV_API2
    alsa_handle = new Alsa_driver(
            (nplay > 0 && !pname.isEmpty()) ? pname.toLocal8Bit().constData() : 0,
            (ncapt > 0 && !cname.isEmpty()) ? cname.toLocal8Bit().constData() : 0,
            0, fsamp, frsize, nfrags);
  #else
    alsa_handle = new Alsa_driver(pname.toLocal8Bit().constData(), fsamp,
            frsize, nfrags, nplay > 0, ncapt > 0, false);
  #endif
    if (alsa_handle->stat () < 0)
#else
    /*libzita-alsa-pcmi*/
    alsa_handle = new Alsa_pcmi(
            (nplay > 0 && !pname.isEmpty()) ? pname.toLocal8Bit().constData() : 0,
            (ncapt > 0 && !cname.isEmpty()) ? cname.toLocal8Bit().constData() : 0,
            0, fsamp, frsize, nfrags, 0);
    if (alsa_handle->state() < 0)
#endif
    {
        qCritical("Can't connect to ALSA");
        return -ENODEV;
    }
    capt_ports = alsa_handle->ncapt();
    play_ports = alsa_handle->nplay();
    if (capt_ports <= 0 && play_ports <= 0) {
        /* e.g. a sound server plugin without mmap access */
        qCritical("Can't connect to ALSA: no usable ports");
        delete alsa_handle;
        alsa_handle = NULL;
        withAlsa = false;
        return -ENODEV;
    }
    if (capt_ports > ncapt)
        capt_ports = ncapt;
    if (play_ports > nplay)
        play_ports = nplay;
    if (capt_ports > MAX_CAPT_PORTS)
        capt_ports = MAX_CAPT_PORTS;
    if (play_ports > MAX_PLAY_PORTS)
        play_ports = MAX_PLAY_PORTS;

#if defined (HAVE_CLALSADRV_API2) || defined (HAVE_LIBZITA_ALSA_PCMI)
    if (capt_ports > 0)
        qWarning("ALSA capture device \"%s\" opened with %d inputs",
                cname.toUtf8().constData(), capt_ports);
    if (play_ports > 0)
        qWarning("ALSA playback device \"%s\" opened with %d outputs",
                pname.toUtf8().constData(), play_ports);
#else
    qWarning("ALSA device \"%s\" opened with %d inputs "
            "and %d outputs",
            pname.toUtf8().constData(), capt_ports, play_ports);
#endif

    rate = fsamp;
    periodsize = frsize;
    cyclesize  = frsize;
    create_zero_data ();

    return startAlsaThread();
}

int SynthData::startAlsaThread()
{
    pthread_attr_t attr;
    rlimit rlim;
    sched_param parm;
    if (getrlimit(RLIMIT_RTPRIO, &rlim))
	parm.sched_priority = sched_get_priority_max(SCHED_FIFO);
    else
	parm.sched_priority = rlim.rlim_cur;

    pthread_attr_init (&attr);
    pthread_attr_setdetachstate (&attr, PTHREAD_CREATE_DETACHED);
    pthread_attr_setschedpolicy (&attr, SCHED_FIFO);
    pthread_attr_setschedparam (&attr, &parm);
    pthread_attr_setscope (&attr, PTHREAD_SCOPE_SYSTEM);
    pthread_attr_setinheritsched (&attr, PTHREAD_EXPLICIT_SCHED);
    if (pthread_create (&alsa_thread, &attr, alsa_static_thr_main, this))
    {
        qWarning("%s", QObject::tr("Can't create ALSA thread with RT priority")
                .toUtf8().constData());
        pthread_attr_setschedpolicy (&attr, SCHED_OTHER);
        parm.sched_priority = sched_get_priority_max (SCHED_OTHER);
        pthread_attr_setschedparam (&attr, &parm);
        if (pthread_create (&alsa_thread, &attr, alsa_static_thr_main, this))
        {
            qWarning("%s", QObject::tr("Can't create ALSA thread").toUtf8().constData());
            exit (1);
	}
    }
    return 0;
}

int SynthData::closeAlsa ()
{
    qWarning("%s", QObject::tr("Closing ALSA...").toUtf8().constData());
    withAlsa = false;
    //TODO: check pthread_join(alsa_thread, &thr_result);
    sleep (1);
    delete alsa_handle;
    alsa_handle = NULL;
    if (rw_pcm) {
        snd_pcm_close(rw_pcm);
        rw_pcm = NULL;
    }
    free(rw_buf);
    rw_buf = NULL;
    return 0;
}

/* Spec S14: no ALSA device given. Play through the desktop sound server
   with read/write access (zita-alsa-pcmi needs mmap, which the PipeWire
   and PulseAudio ALSA plugins do not offer). Playback only: no microphone.
   Devices are tried in order; "default" also covers systems without a
   sound server. */
int SynthData::initAlsaDesktop(unsigned int fsamp, snd_pcm_uframes_t frsize,
        unsigned int nfrags, int nplay)
{
    static const char *devices[] = { "pipewire", "pulse", "default" };

    if (nplay < 2) {
        qCritical("Can't connect to ALSA: no outputs requested");
        return -ENODEV;
    }
    snd_config_update();
    for (const char *dev : devices) {
        /* skip sound server plugins that are not installed (alsa-lib
           would print an error for them) */
        snd_config_t *node;
        if (strcmp(dev, "default") != 0 && snd_config &&
                snd_config_search(snd_config,
                    (QString("pcm.") + dev).toLatin1().constData(),
                    &node) < 0)
            continue;
        if (openAlsaRW(dev, fsamp, frsize, nfrags) == 0) {
            qWarning("ALSA playback device \"%s\" opened with 2 outputs "
                    "(desktop sound, no capture)", dev);
            withAlsa = true;
            capt_ports = 0;
            play_ports = 2;
            rate = fsamp;
            periodsize = frsize;
            cyclesize = frsize;
            create_zero_data ();
            return startAlsaThread();
        }
    }
    qCritical("Can't connect to ALSA");
    return -ENODEV;
}

int SynthData::openAlsaRW(const char *device, unsigned int fsamp,
        snd_pcm_uframes_t frsize, unsigned int nfrags)
{
    snd_pcm_t *pcm;
    int err = snd_pcm_open(&pcm, device, SND_PCM_STREAM_PLAYBACK, 0);
    if (err < 0) {
        if (synthoptions->verbose)
            qWarning("ALSA %s: %s", device, snd_strerror(err));
        return err;
    }
    unsigned int latency = (unsigned int)
        ((unsigned long long)frsize * nfrags * 1000000ULL / fsamp);
    rw_float = true;
    err = snd_pcm_set_params(pcm, SND_PCM_FORMAT_FLOAT,
            SND_PCM_ACCESS_RW_INTERLEAVED, 2, fsamp, 1, latency);
    if (err < 0) {
        rw_float = false;
        err = snd_pcm_set_params(pcm, SND_PCM_FORMAT_S16,
                SND_PCM_ACCESS_RW_INTERLEAVED, 2, fsamp, 1, latency);
    }
    if (err < 0) {
        if (synthoptions->verbose)
            qWarning("ALSA %s: %s", device, snd_strerror(err));
        snd_pcm_close(pcm);
        return err;
    }
    rw_buf = (float *)calloc(2 * frsize, sizeof(float));
    if (!rw_buf) {
        snd_pcm_close(pcm);
        return -ENOMEM;
    }
    rw_pcm = pcm;
    return 0;
}

/* Same cycle as alsa_thr_main, but writes interleaved frames with
   snd_pcm_writei (blocking, outside rtMutex). */
void *SynthData::alsa_rw_thr_main(void)
{
    const unsigned int n = cyclesize;
    short *s16 = (short *)rw_buf;   /* in place: 2n shorts fit in 2n floats */

    setDenormalsToZero();
    while (withAlsa)
    {
        pthread_mutex_lock(&rtMutex);
        readAlsaMidiEvents();
        M_pcmout *P = doSynthesis ? (M_pcmout *)(play_mods[0]) : 0;
        if (P) {
            P->generateCycle();
            for (unsigned int i = 0; i < n; i++) {
                rw_buf[2 * i]     = P->pcmdata[0][i];
                rw_buf[2 * i + 1] = P->pcmdata[1][i];
            }
        }
        else
            memset(rw_buf, 0, 2 * n * sizeof(float));
        if (doSynthesis)
            call_modules();
        pthread_mutex_unlock(&rtMutex);

        if (!rw_float)
            for (unsigned int i = 0; i < 2 * n; i++) {
                float v = rw_buf[i];
                v = v > 1.0f ? 1.0f : (v < -1.0f ? -1.0f : v);
                s16[i] = (short)(v * 32767.0f);
            }

        const char *p = (const char *)rw_buf;
        const size_t frameBytes = rw_float ? 2 * sizeof(float) : 2 * sizeof(short);
        snd_pcm_uframes_t left = n;
        while (left > 0 && withAlsa) {
            snd_pcm_sframes_t w = snd_pcm_writei(rw_pcm, p, left);
            if (w < 0) {
                if (snd_pcm_recover(rw_pcm, (int)w, 1) < 0) {
                    qWarning("ALSA write: %s", snd_strerror((int)w));
                    withAlsa = false;
                }
                continue;
            }
            p += w * frameBytes;
            left -= w;
        }
    }
    return 0;
}

// B3: the build no longer uses -ffast-math, whose startup code set
// flush-to-zero / denormals-are-zero for the whole process. Set them in each
// audio thread instead: denormals in filter and reverb tails cost a lot of CPU.
// MXCSR is per thread, so call this from the thread that runs the modules.
static inline void setDenormalsToZero()
{
#if defined(__x86_64__) || defined(__SSE__)
    unsigned int csr = _mm_getcsr() | 0x8000;   // FTZ
#if defined(__x86_64__) || defined(__SSE3__)
    csr |= 0x0040;                               // DAZ (not on SSE-only CPUs)
#endif
    _mm_setcsr(csr);
#endif
}

void *SynthData::alsa_static_thr_main (void *arg)
{
    SynthData *sd = (SynthData *) arg;
    return sd->rw_pcm ? sd->alsa_rw_thr_main () : sd->alsa_thr_main ();
}

void *SynthData::alsa_thr_main (void)
{
    int		i;
    unsigned int k;
    M_pcmin     *C;
    M_pcmout    *P;

    setDenormalsToZero();
    alsa_handle->pcm_start ();

    while (withAlsa)
    {
	k = alsa_handle->pcm_wait();
	pthread_mutex_lock(&rtMutex);

        readAlsaMidiEvents();

        while (k >= cyclesize)
       	{
            if (capt_ports)
	    {
                alsa_handle->capt_init (cyclesize);
                for (i = 0; i < capt_ports; i += 2)
                {
                    C = doSynthesis ? (M_pcmin *)(capt_mods [i / 2]) : 0;
                    if (C)
                    {
                        alsa_handle->capt_chan(i,     C->pcmdata[0], cyclesize);
                        alsa_handle->capt_chan(i + 1, C->pcmdata[1], cyclesize);
		    }
		}
                alsa_handle->capt_done(cyclesize);
	    }

            if (play_ports)
	    {
                alsa_handle->play_init(cyclesize);
                for (i = 0; i < play_ports; i += 2)
                {
                    P = doSynthesis ? (M_pcmout *)(play_mods [i / 2]) : 0;
                    if (P)
                    {
                        P->generateCycle();
                        alsa_handle->play_chan(i,     P->pcmdata[0], cyclesize);
                        alsa_handle->play_chan(i + 1, P->pcmdata[1], cyclesize);
		    }
	            else
                    {
                        alsa_handle->clear_chan(i, cyclesize);
                        alsa_handle->clear_chan(i + 1, cyclesize);
		    }
		}
                alsa_handle->play_done(cyclesize);
	    }

            if (doSynthesis) call_modules();

            k -= cyclesize;
	}
	pthread_mutex_unlock(&rtMutex);
    }

    alsa_handle->pcm_stop ();

    return 0;
}



int SynthData::initJack (int ncapt, int nplay)
{
    QString qs;

    withJack = true;

    play_ports = nplay & ~1;
    capt_ports = ncapt & ~1;
    if (capt_ports > MAX_CAPT_PORTS) capt_ports = MAX_CAPT_PORTS;
    if (play_ports > MAX_PLAY_PORTS) play_ports = MAX_PLAY_PORTS;

    /* Without -J do not let libjack spawn a JACK server: on a PipeWire
       desktop that server would take the sound card away from the desktop.
       ams then falls back to the ALSA "default" device (PipeWire). */
    jack_options_t jackOptions = synthoptions->forceJack ?
        JackNullOption : JackNoStartServer;

#ifdef JACK_SESSION
    if (synthoptions->global_jack_session_uuid.isEmpty())
        jack_handle = jack_client_open(name.toLatin1().constData(),
                jackOptions, NULL);
    else
        jack_handle = jack_client_open(name.toLatin1().constData(),
                (jack_options_t)(jackOptions | JackSessionID), NULL,
                synthoptions->global_jack_session_uuid.constData());
#else
    jack_handle = jack_client_open(name.toLatin1().constData(),
            jackOptions, NULL);

#endif

    if (!jack_handle) {
        withJack = false;
        qWarning("%s", QObject::tr("Can't connect to JACK")
                .toUtf8().constData());
        return -ENODEV;
    }
    jack_set_process_callback (jack_handle, jack_static_callback, (void *)this);

    rate = jack_get_sample_rate (jack_handle);
    periodsize = MAXIMUM_PERIODSIZE;
    /* F29: set the cycle size now, not only in the first process callback:
       modules made before that callback (patch loaded at start) size their
       buffers from it */
    cyclesize = jack_get_buffer_size (jack_handle);
    if (cyclesize > MAXIMUM_PERIODSIZE)
        cyclesize = MAXIMUM_PERIODSIZE;
    create_zero_data ();

    for (int i = 0; i < play_ports; i++)
    {
        qs = QString("out_%1").arg(i);
        jack_out [i] = jack_port_register(jack_handle,
                qs.toLatin1().constData(), JACK_DEFAULT_AUDIO_TYPE,
                JackPortIsOutput, 0);
    }
    for (int i = 0; i < capt_ports; i++)
    {
        qs = QString("in_%1").arg(i);
        jack_in [i] = jack_port_register (jack_handle,
                qs.toLatin1().constData(), JACK_DEFAULT_AUDIO_TYPE,
                JackPortIsInput, 0);
    }

#ifdef JACK_SESSION
    /*register jack session callback*/
    int result = jack_set_session_callback(jack_handle,
            jack_session_static_callback, (void *) this );
    if (result != 0)
        qWarning("JACK session callback registration failed: %d", result);
    else
        if (synthoptions->verbose == 1)
            qWarning("JACK session callback registration success");
#endif

    if (jack_activate (jack_handle))
    {
        qWarning("%s", QObject::tr("Can't activate JACK")
                .toUtf8().constData());
        exit (1);
    }

    if (synthoptions->verbose == 1)
        qWarning("Connected to JACK with %d inputs and %d outputs",
            capt_ports, play_ports);

    if (autoConnect)
        connectJackOutputs();

    return 0;
}

/* Connect out_0..out_n to the physical playback ports, in order (Spec S12).
   Inputs stay unconnected: connecting them would open the microphone.
   Returns the number of connections made. */
int SynthData::connectJackOutputs()
{
    if (!jack_handle)
        return 0;

    const char **physical = jack_get_ports(jack_handle, NULL,
            JACK_DEFAULT_AUDIO_TYPE, JackPortIsPhysical | JackPortIsInput);
    if (!physical) {
        qWarning("%s", QObject::tr("JACK: no physical playback ports to "
                    "connect to").toUtf8().constData());
        return 0;
    }

    int connected = 0;
    for (int i = 0; i < play_ports && physical[i] != NULL; i++) {
        if (!jack_out[i])
            continue;
        int err = jack_connect(jack_handle, jack_port_name(jack_out[i]),
                physical[i]);
        if (err == 0 || err == EEXIST)
            connected++;
        else
            qWarning("JACK: could not connect %s to %s",
                    jack_port_name(jack_out[i]), physical[i]);
    }
    jack_free(physical);

    if (synthoptions->verbose)
        qWarning("JACK: %d output(s) connected to playback", connected);
    return connected;
}

/* Subscribe "ams in" to every hardware MIDI source (Spec S13).
   Called from the GUI thread only. Already existing subscriptions are kept.
   Returns the number of new subscriptions. */
int SynthData::connectMidiSources()
{
    if (!seq_handle || midi_in_port < 0)
        return 0;

    int self = snd_seq_client_id(seq_handle);
    int connected = 0;
    snd_seq_client_info_t *cinfo;
    snd_seq_port_info_t *pinfo;
    snd_seq_client_info_alloca(&cinfo);
    snd_seq_port_info_alloca(&pinfo);

    snd_seq_client_info_set_client(cinfo, -1);
    while (snd_seq_query_next_client(seq_handle, cinfo) >= 0) {
        int client = snd_seq_client_info_get_client(cinfo);
        if (client == self || client == SND_SEQ_CLIENT_SYSTEM)
            continue;
#ifdef SND_SEQ_CLIENT_LEGACY_MIDI
        /* MIDI 2.0 client: port 0 is the endpoint that carries all groups;
           the group ports carry the same events again */
        bool ump = snd_seq_client_info_get_midi_version(cinfo) !=
            SND_SEQ_CLIENT_LEGACY_MIDI;
#else
        bool ump = false;
#endif
        snd_seq_port_info_set_client(pinfo, client);
        snd_seq_port_info_set_port(pinfo, -1);
        while (snd_seq_query_next_port(seq_handle, pinfo) >= 0) {
            unsigned int caps = snd_seq_port_info_get_capability(pinfo);
            unsigned int type = snd_seq_port_info_get_type(pinfo);
            int port = snd_seq_port_info_get_port(pinfo);
            const unsigned int need =
                SND_SEQ_PORT_CAP_READ | SND_SEQ_PORT_CAP_SUBS_READ;
            if ((caps & need) != need)
                continue;
            if (caps & SND_SEQ_PORT_CAP_NO_EXPORT)
                continue;
#ifdef SND_SEQ_PORT_CAP_INACTIVE
            if (caps & SND_SEQ_PORT_CAP_INACTIVE)
                continue;
#endif
            if (!(type & SND_SEQ_PORT_TYPE_HARDWARE))
                continue;
            if (ump && port == 0)
                continue;

            snd_seq_addr_t sender = { (unsigned char)client,
                (unsigned char)port };
            snd_seq_addr_t dest = {
                (unsigned char)self, (unsigned char)midi_in_port };
            snd_seq_port_subscribe_t *sub;
            snd_seq_port_subscribe_alloca(&sub);
            snd_seq_port_subscribe_set_sender(sub, &sender);
            snd_seq_port_subscribe_set_dest(sub, &dest);
            if (snd_seq_get_port_subscription(seq_handle, sub) == 0)
                continue;           /* already connected */
            if (snd_seq_subscribe_port(seq_handle, sub) == 0) {
                connected++;
                qWarning("MIDI: connected %s (%d:%d)",
                        snd_seq_port_info_get_name(pinfo), client, port);
            }
        }
    }
    return connected;
}

int SynthData::closeJack()
{
    if (!jack_handle)
        return 0;

    if (synthoptions->verbose == 1)
        qWarning("%s", QObject::tr("Closing JACK...").toUtf8().constData());

    int result = jack_client_close(jack_handle);
    if (result)
        qWarning("JACK client close failed: %d.", result);

    return 0;
}


#ifdef JACK_SESSION
void SynthData::jack_session_static_callback(jack_session_event_t *ev,
        void *arg)
{
    ((SynthData*) arg)->jack_session_callback(ev);
}


void SynthData::jack_session_callback(jack_session_event_t *ev)
{
    jsession_ev = ev;
    jack_session_event();
}


bool SynthData::jack_session_event()
{
    if (jsession_ev == NULL) {
        qCritical("%s", QObject::tr("No JACK session event set.")
                .toUtf8().constData());
        return false;
    }

    /* assemble new patch file name*/
    js_filename = jsession_ev->session_dir;
    js_filename += JSFILENAME;

    /* send mainwindow an action message */
    switch (jsession_ev->type) {
        case JackSessionSave:
            emit jackSessionEvent(jsaSave);
            break;
        case JackSessionSaveAndQuit:
            emit jackSessionEvent(jsaSaveAndQuit);
            break;
        default:
            qWarning("Unsupported JACK session type: %d",
                    jsession_ev->type);
            break;
    }

    /* assemble ams start command line */
    QString command = PACKAGE " \"${SESSION_DIR}\"";
    command.append(JSFILENAME);
    command.append(" -U ");
    command.append(jsession_ev->client_uuid);

    jsession_ev->command_line = strdup(command.toLatin1());
    jack_session_reply(jack_handle, jsession_ev);

    /* prepare application quit if requested by jack */
    if (jsession_ev->type == JackSessionSaveAndQuit)
        emit jackSessionEvent(jsaAppQuit);

    jack_session_event_free(jsession_ev);

    return false;
}


QString SynthData::getJackSessionFilename() const
{
    return js_filename;
}
#endif


int SynthData::jack_static_callback (jack_nframes_t nframes, void *arg)
{
    return ((SynthData *) arg)->jack_callback (nframes);
}


int SynthData::jack_callback(jack_nframes_t nframes)
{
    int i, j;

    setDenormalsToZero();   // cheap; JACK owns this thread (B3)

    if (nframes > MAXIMUM_PERIODSIZE) {
        fprintf(stderr, "nframes exceeds allowed value %d\n", MAXIMUM_PERIODSIZE);
        return 0;
    }

    pthread_mutex_lock(&rtMutex);

    readAlsaMidiEvents();

    cyclesize = nframes;

    for (i = 0; i < capt_ports; i += 2) {
      M_pcmin *C = doSynthesis ? (M_pcmin *)(capt_mods [i / 2]) : 0;
      if (C)
	for (j = 0; j < 2; j++)
	  C->pcmdata[j] = (float *)jack_port_get_buffer(jack_in[i + j], nframes);
    }

    for (i = 0; i < play_ports; i += 2) {
      M_pcmout *P = doSynthesis ? (M_pcmout *)(play_mods [i >> 1]) : 0;
      if (P) {
	P->pcmdata[0] = (jack_default_audio_sample_t *)jack_port_get_buffer(jack_out[i], nframes);
	P->pcmdata[1] = (jack_default_audio_sample_t *)jack_port_get_buffer(jack_out[i + 1], nframes);
	P->generateCycle();
      } else
	for (j = 0; j < 2; j++) {
	  void *p = jack_port_get_buffer(jack_out [i + j], nframes);
	  memset(p, 0, sizeof(jack_default_audio_sample_t) * nframes);
	}
    }

    if (doSynthesis)
      call_modules();

   pthread_mutex_unlock(&rtMutex);
   return 0;
}

void SynthData::call_modules(void)
{
  int i;

  for (i = 0; i < wavoutModuleList.count(); i++)
    wavoutModuleList.at(i)->generateCycle();

  for (i = 0; i < scopeModuleList.count(); i++)
    scopeModuleList.at(i)->generateCycle();

#ifdef OUTDATED_CODE
  for (i = 0; i < spectrumModuleList.count(); i++)
    spectrumModuleList.at(i)->generateCycle();
#endif

  for (i = 0; i < midioutModuleList.count(); i++)
    midioutModuleList.at(i)->generateCycle();

  //FIXME: moduleList is member of modularsynth class
  for (i = 0; i < moduleList.count(); i++)
    moduleList.at(i)->cycleReady = false;

  for (i = 0; i < poly; i++) {
    noteCounter[i]++;
    if (noteCounter[i] > 1000000000)
      noteCounter[i] = 1000000000;
  }
  framesDone += cyclesize;
  if (framesDone - framesGUIPinged > 2000 && pipeMessage)
    if (write(pipeFd[1], &pipeMessage, 1) == 1) {
      framesGUIPinged = framesDone;
      pipeMessage = 0;
    }
}

void SynthData::readAlsaMidiEvents(void)
{
    if (!seq_handle)
        return;

    snd_seq_event_t *ev;
    int result;

    for (int pending = snd_seq_event_input_pending(seq_handle, 1);
            pending > 0; --pending) {
        result = snd_seq_event_input(seq_handle, &ev);
        if (result < 0)
            break;
        if (ev != NULL)
            processAlsaMidiEvent(ev);
    }

    if (!setAllNotesOff)
	return;

    setAllNotesOff = false;
    for (int l2 = 0; l2 < synthdata->poly; ++l2)
	if (synthdata->noteCounter[l2] < 1000000)
	    synthdata->noteCounter[l2] = 1000000;
    noteList.reset();
}

void SynthData::processAlsaMidiEvent(snd_seq_event_t *ev)
{
    switch (ev->type) {
        case SND_SEQ_EVENT_NOTEON:
            handleMidiEventNoteOn(ev);
            break;
        case SND_SEQ_EVENT_NOTEOFF:
            handleMidiEventNoteOff(ev);
            break;
        case SND_SEQ_EVENT_CONTROLLER:
            handleMidiEventController(ev);
            break;
        case SND_SEQ_EVENT_PITCHBEND:
            handleMidiEventPitchbend(ev);
            break;
        case SND_SEQ_EVENT_PGMCHANGE:
            handleMidiEventPgmChange(ev);
            break;
        case SND_SEQ_EVENT_CHANPRESS:
            handleMidiEventChanPress(ev);
            break;
        case SND_SEQ_EVENT_CONTROL14:
            handleMidiEventControll14(ev);
            break;

	// New MIDI port or client (System Announce): the GUI thread rescans
	// and connects new hardware sources (Spec S13)
	case SND_SEQ_EVENT_PORT_START:
	case SND_SEQ_EVENT_CLIENT_START:
	    pipeMessage |= 8;
	    break;

	// Ignore list
	case SND_SEQ_EVENT_PORT_SUBSCRIBED:
	case SND_SEQ_EVENT_PORT_UNSUBSCRIBED:
	case SND_SEQ_EVENT_PORT_EXIT:
	case SND_SEQ_EVENT_PORT_CHANGE:
	case SND_SEQ_EVENT_CLIENT_EXIT:
	case SND_SEQ_EVENT_CLIENT_CHANGE:
	case SND_SEQ_EVENT_SENSING:
            break;

	default:
	    MidiControllerKey mcK(ev);
	    mckDump.put(mcK);
	    pipeMessage |= 2;
	    break;
    }
}

void SynthData::handleMidiEventNoteOn(snd_seq_event_t *ev)
{
    if (ev->data.note.velocity == 0) {
        handleMidiEventNoteOff(ev);
        return;
    }

    if (midiChannel < 0 || midiChannel == ev->data.control.channel) {
        int osc = 0;
        int noteCount = 0;
        bool foundOsc = false;

        for (int i = 0; i < poly; ++i)
            if (noteCounter[i] > noteCount) {
                noteCount = noteCounter[i];
                osc = i;
                foundOsc = true;
            }

        if (foundOsc) {
            noteCounter[osc] = 0;
            sustainNote[osc] = false;
            velocity[osc] = ev->data.note.velocity;
            channel[osc] = ev->data.note.channel;
            notes[osc] = ev->data.note.note;
	    if (poly == 1)
		noteList.pushNote(ev->data.note.note);
        }

    }

    MidiControllerContext *mcctx = getMidiControllerContext(ev);
    if (mcctx)
        mcctx->setMidiValueRT(
                (ev->data.note.velocity << 7) + ev->data.note.velocity);
}

void SynthData::handleMidiEventNoteOff(snd_seq_event_t *ev)
{
    if (midiChannel < 0 || midiChannel == ev->data.control.channel) {
	for (int i = 0; i < poly; ++i)
	    if (channel[i] == ev->data.note.channel) {
		if (poly == 1)
		    noteList.deleteNote(ev->data.note.note);
		if (notes[i] == ev->data.note.note && noteCounter[i] < 1000000) {
		    if (poly == 1 && noteList.anyNotesPressed()) {
			notes[i] = noteList.lastNote();
			noteCounter[i] = 0;
		    } else
			if (sustainFlag)
			    sustainNote[i] = true;
			else
			    noteCounter[i] = 1000000;
		}
	    }
    }
    MidiControllerContext *mcctx = getMidiControllerContext(ev);
    if (mcctx)
        mcctx->setMidiValueRT(0);
}

void SynthData::handleMidiEventPgmChange(snd_seq_event_t *ev)
{
    guiWidget->setCurrentPreset(ev->data.control.value, true);
    pipeMessage |= 4;
}

void SynthData::handleMidiEventController(snd_seq_event_t *ev)
{
    MidiControllerContext* mcctx = getMidiControllerContext(ev);
    if (mcctx != NULL)
        mcctx->setMidiValueRT(
                (ev->data.control.value << 7) + ev->data.control.value);

    if (ev->data.control.param == MIDI_CTL_ALL_NOTES_OFF){
        for (int i = 0; i < poly; ++i)
            if (noteCounter[i] < 1000000 && channel[i] == ev->data.note.channel)
                noteCounter[i] = 1000000;
    }

    else if (ev->data.control.param == MIDI_CTL_SUSTAIN) {
        bool sustainFlag = ev->data.control.value > 63;
        if (!sustainFlag)
            for (int i = 0; i < poly; ++i)
                if (sustainNote[i])
                    noteCounter[i] = 1000000;
    }

    for (int i = 0; i < synthdata->listM_advmcv.count(); ++i)
        synthdata->listM_advmcv.at(i)->controllerEvent(
                ev->data.control.param, ev->data.control.value);
}

void SynthData::handleMidiEventPitchbend(snd_seq_event_t *ev)
{
    MidiControllerContext* mcctx = getMidiControllerContext(ev);
    if (mcctx != NULL)
        mcctx->setMidiValueRT(ev->data.control.value + 8192);

    for (int i = 0; i < synthdata->listM_advmcv.count(); ++i)
        synthdata->listM_advmcv.at(i)->pitchbendEvent(
                ev->data.control.value);
}

void SynthData::handleMidiEventChanPress(snd_seq_event_t *ev)
{
    for (int i = 0; i < synthdata->listM_advmcv.count(); ++i)
        synthdata->listM_advmcv.at(i)->aftertouchEvent(
                ev->data.control.value);
}

void SynthData::handleMidiEventControll14(snd_seq_event_t *ev)
{
    MidiControllerContext* mcctx = getMidiControllerContext(ev);
    if (mcctx != NULL)
        mcctx->setMidiValueRT(ev->data.control.value);
}

MidiControllerContext* SynthData::getMidiControllerContext(snd_seq_event_t *ev)
{
    MidiControllerContext* result = NULL;
    MidiControllerKey mcK(ev);

    QList<MidiController>::const_iterator it =
        std::lower_bound(activeMidiControllers->constBegin(),
                activeMidiControllers->constEnd(), mcK);
    if (it != activeMidiControllers->constEnd())
        result = it->context;

    if (midiWidget->isVisible()) {
        mckRead.put(mcK);
        pipeMessage |= 2;
    }
    return result;
}

