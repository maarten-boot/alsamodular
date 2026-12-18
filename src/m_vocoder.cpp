/*
  Vocoder - derived from m_delay.cpp

  Copyright (C) 2011 Bill Yerazunis <yerazunis@yahoo.com>

  This file is part of ams.

  ams is free software: you can redistribute it and/or modify
  it under the terms of the GNU General Public License version 2 as
  published by the Free Software Foundation.

  ams is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with ams.  If not, see <http://www.gnu.org/licenses/>.
*/

#include <qwidget.h>
#include <qstring.h>
#include <qslider.h>
#include <qcheckbox.h>
#include <qlabel.h>
#include <qspinbox.h>
#include <qradiobutton.h>
#include <qpushbutton.h>
#include <qdialog.h>
#include <qpainter.h>
#include <QTimer>
#include <utility>
#include <alsa/asoundlib.h>
#include "synthdata.h"
#include "midicheckbox.h"
#include "midislider.h"
#include "port.h"
#include "m_vocoder.h"

//   Window function - One way to make the FFT behave
//   and give more continuous results over edge steps.

float M_vocoder::windowcurve (int windowfunc, unsigned int len, int elem, float alpha)
{
  float out;
  out = 1.0;
  switch (windowfunc)
    {
    case 0:
      //  Rectangular window
      out = 1.0;
      break;
    case 1:
      //  Trapezoidal window.
      out = 1.0;
      if (elem < alpha * len)
	{
	  out = elem / (alpha * len);
	}
      if ( (len - elem) > len - (alpha * len) )
	{
	  out = (len - elem) / (alpha * len) ;
	}
      break;
    case 2:
      //  Hann window (raised cosine)
      out = 0.5 * (1.0 - cos (3.14159 * 2 * (elem / (len - 1.0))));
      break;
    case 3:
      //  Hamming window
      out = 0.54 - 0.46 * cos (3.14159 * 2 * (elem / (len - 1.0)));
      break;
    case 4:
      //  Tukey window
      out = 1;
      if ( elem <= (alpha * len / 2) )
	out = (1 + cos (3.14159 * (((2 * elem) / (alpha * len))
				   - 1))) / 2.0;
      if (elem >= (len * (1 - alpha/2)))
	out = (1 + cos (3.14159 * (((2 * elem) / (alpha * len))
				   - (2 * alpha)
				   + 1))) / 2.0;
      break;
    case 5:
      //  Blackman-Nutall (least spillover)
      out =
	0.3635819
	- 0.4891775 * cos (2 * 3.14159 * elem / (len - 1))
	+ 0.1365995 * cos (4 * 3.14159 * elem / (len - 1))
	- 0.0106411 * cos (6 * 3.14159 * elem / (len - 1));
      break;
    }
  return (out);
}


M_vocoder::M_vocoder(QWidget* parent, int id)
  : Module(M_type_vocoder, id, 5, parent, tr("FFT Vocoder"))
{
  QString  qs;

  setGeometry(MODULE_NEW_X, MODULE_NEW_Y, MODULE_VOCODER_WIDTH, MODULE_VOCODER_HEIGHT);
  port_M_modulator = new Port(tr("Modulator"), PORT_IN, 0, this);
  port_M_pitchshift = new Port(tr("Pitch Shift"), PORT_IN, 1, this);
  port_M_freqshift = new Port(tr("Freq Shift"), PORT_IN, 2, this);
  port_M_channels = new Port(tr("Channels"), PORT_IN, 3, this);
  port_M_carrier = new Port(tr("Carrier"), PORT_IN, 4, this);
  cv.out_off = 65;
  port_altmodulator_out = new Port (tr("Altered Mod"), PORT_OUT, 0, this);
  port_vocoder_out = new Port(tr("Vocoder Out"), PORT_OUT, 1, this);
  port_modfft_out = new Port (tr("Modulator FFT"), PORT_OUT, 2, this);
  port_firstharmonic_out = new Port (tr("Mod 1st H"), PORT_OUT, 3, this);

  //  F29: cyclesize is 0 until the audio backend has set it; fall back to
  //  the default period size instead of building a 0-sized FFT.
  unsigned int basesize = synthdata->cyclesize ?
      synthdata->cyclesize : DEFAULT_PERIODSIZE;

  channels = 16;
  //  Fixed maximum: the FFT size follows the JACK buffer size at run time
  //  (S17), so a maximum taken from the start cycle size went stale.
  //  generateCycle() keeps every index in range for any value (F27).
  configDialog->addSlider(tr("&Bins/Channel"), channels, 1, 999);
  vcchannels = 0;
  configDialog->addSlider(tr("&VC Bins/Channels"), vcchannels, -100, 100);
  attack = 0;
  configDialog->addSlider(tr("&Attack time"), attack, 0,1);
  release = 0;
  configDialog->addSlider(tr("&Release time"), release, 0, 1);
  pitchshift = 0;
  configDialog->addSlider(tr("&Pitch shift (octaves)"), pitchshift, -3, 3);
  vcpitch = 0;
  configDialog->addSlider(tr("V&C Pitch shift"), vcpitch, -5, 5);
  freqshift = 0;
  configDialog->addSlider(tr("&Frequency (Bode) shift"), freqshift, -999, 999);
  vcfreqshift = 0;
  configDialog->addSlider(tr("VC Fre&q shift"), vcfreqshift, -500, 500);
  phaseshift = 0;
  configDialog->addSlider(tr("P&hase shift"), phaseshift, -6.283, 6.283);
  myFFTWindowFunc = 0;
  QStringList windowFormats;
  windowFormats << tr("Rectangular");
  windowFormats << tr("Trapezoidal");
  windowFormats << tr("Hann (Cosine)");
  windowFormats << tr("Hamming (min 1st sidelobe)");
  windowFormats << tr("Tukey (flattop cosine)");
  windowFormats << tr("Blackman-Nutall (minimum spill)");
  configDialog->addComboBox (tr("FFT &Window function"),
			     myFFTWindowFunc, windowFormats);
  dynsplice = 0;
  configDialog->addCheckBox(tr("Dynamic &splicing"), dynsplice);
  rtheta = 0;
  configDialog->addCheckBox(tr("R-&Theta modulator"), rtheta);

  whichwin = 0;
  FftBufs b;
  allocFft(b, basesize * 4);
  swapFft(b);            // members were empty: b holds nothing to free
  wantedFftsize = fftsize;

  //  S17: rebuild the FFT state when the cycle size changed (JACK buffer
  //  size, e.g. PipeWire quantum). Planning is not real-time safe, so it
  //  runs here on the GUI thread, never in generateCycle().
  rebuildTimer = new QTimer(this);
  QObject::connect(rebuildTimer, SIGNAL(timeout()), this, SLOT(rebuildFft()));
  rebuildTimer->start(250);
}


void M_vocoder::allocFft(FftBufs &b, unsigned int size)
{
  b.fftsize = size;

  b.modbuf = (float **)malloc(synthdata->poly * sizeof(float *));
  b.carrbuf = (float **)malloc(synthdata->poly * sizeof(float *));
  for (int l1 = 0; l1 < synthdata->poly; l1++) {
    b.modbuf[l1] = (float *)calloc(size, sizeof(float));
    b.carrbuf[l1] = (float *)calloc(size, sizeof(float));
  }

  b.modmap = (float *)calloc(size, sizeof(float));
  b.armodmap = (float *)calloc(size, sizeof(float));

  b.window = (float *)malloc(size * sizeof(float));
  for (unsigned int l2 = 0; l2 < size; l2++)
    b.window[l2] = windowcurve(myFFTWindowFunc, size, l2, 0.25);

  //  FFTW setup stuff. resize, not reserve: the buffers are indexed and
  //  copied as fftsize elements (F25). Sizes never change afterwards, so the
  //  data() pointers given to the FFTW plans stay valid; swapping vectors
  //  keeps them too.
  b.carrinforward.resize(size);
  b.carrinbackward.resize(size);
  b.carroutforward.resize(size);
  b.carroutbackward.resize(size);
  b.modinforward.resize(size);
  b.modinbackward.resize(size);
  b.modoutforward.resize(size);
  b.modoutbackward.resize(size);

  fftw_set_timelimit(5.0);

  b.planmodforward = fftw_plan_dft_1d(size,
          reinterpret_cast<fftw_complex*> (b.modinforward.data()),
          reinterpret_cast<fftw_complex*> (b.modoutforward.data()),
          FFTW_FORWARD, FFTW_MEASURE);

  b.planmodbackward = fftw_plan_dft_1d(size,
          reinterpret_cast<fftw_complex*> (b.modinbackward.data()),
          reinterpret_cast<fftw_complex*> (b.modoutbackward.data()),
          FFTW_BACKWARD, FFTW_MEASURE);

  b.plancarrforward = fftw_plan_dft_1d(size,
          reinterpret_cast<fftw_complex*> (b.carrinforward.data()),
          reinterpret_cast<fftw_complex*> (b.carroutforward.data()),
          FFTW_FORWARD, FFTW_MEASURE);

  b.plancarrbackward = fftw_plan_dft_1d(size,
          reinterpret_cast<fftw_complex*> (b.carrinbackward.data()),
          reinterpret_cast<fftw_complex*> (b.carroutbackward.data()),
          FFTW_BACKWARD, FFTW_MEASURE);
}


void M_vocoder::freeFft(FftBufs &b)
{
  if (b.plancarrforward) fftw_destroy_plan(b.plancarrforward);
  if (b.plancarrbackward) fftw_destroy_plan(b.plancarrbackward);
  if (b.planmodforward) fftw_destroy_plan(b.planmodforward);
  if (b.planmodbackward) fftw_destroy_plan(b.planmodbackward);

  if (b.modbuf)
    for (int l1 = 0; l1 < synthdata->poly; l1++)
      free(b.modbuf[l1]);
  if (b.carrbuf)
    for (int l1 = 0; l1 < synthdata->poly; l1++)
      free(b.carrbuf[l1]);
  free(b.modbuf);
  free(b.carrbuf);
  free(b.window);
  free(b.modmap);
  free(b.armodmap);
  b = FftBufs();
}


void M_vocoder::swapFft(FftBufs &b)
{
  std::swap(fftsize, b.fftsize);
  std::swap(modbuf, b.modbuf);
  std::swap(carrbuf, b.carrbuf);
  std::swap(window, b.window);
  std::swap(modmap, b.modmap);
  std::swap(armodmap, b.armodmap);
  carrinforward.swap(b.carrinforward);
  carroutforward.swap(b.carroutforward);
  carrinbackward.swap(b.carrinbackward);
  carroutbackward.swap(b.carroutbackward);
  modinforward.swap(b.modinforward);
  modoutforward.swap(b.modoutforward);
  modinbackward.swap(b.modinbackward);
  modoutbackward.swap(b.modoutbackward);
  std::swap(planmodforward, b.planmodforward);
  std::swap(planmodbackward, b.planmodbackward);
  std::swap(plancarrforward, b.plancarrforward);
  std::swap(plancarrbackward, b.plancarrbackward);
}


/*S17: GUI thread. fftsize is written only here and in the constructor
  (both GUI thread), so reading it here needs no lock.*/
void M_vocoder::rebuildFft()
{
  unsigned int want = wantedFftsize.load(std::memory_order_relaxed);
  if (want == 0 || want == fftsize)
    return;

  FftBufs b;
  allocFft(b, want);

  pthread_mutex_lock(&synthdata->rtMutex);
  swapFft(b);
  whichwin = myFFTWindowFunc;   // window was built with it
  pthread_mutex_unlock(&synthdata->rtMutex);

  freeFft(b);                   // the old state
  qWarning("vocoder: FFT size now %u (JACK buffer size changed)", want);
}


M_vocoder::~M_vocoder() {

  //    Clean up FFTW stuff and buffers.
  FftBufs b;
  swapFft(b);
  freeFft(b);
}


void M_vocoder::generateCycle() {

  int l1;  //  l1 indexes along polyphony.
  unsigned int l2;  // l2 indexes along the cycle
  const std::complex<double> I(0.0, 1.0);

  inModulator = port_M_modulator->getinputdata();
  inPitchShift = port_M_pitchshift->getinputdata();
  inFreqShift = port_M_freqshift->getinputdata();
  inChannels = port_M_channels->getinputdata();
  inCarrier = port_M_carrier->getinputdata();

  //  S17: fftsize follows the cycle size (4x). If the JACK buffer size
  //  changed (PipeWire changes it at run time), ask the GUI thread to
  //  rebuild (rebuildFft). Until then: a smaller cycle still fits; a larger
  //  one would take the slide and splice indices below out of the buffers
  //  (F29), so output silence. Up to fftsize/2 every index stays in range.
  if (synthdata->cyclesize * 4 != fftsize)
    wantedFftsize.store(synthdata->cyclesize * 4, std::memory_order_relaxed);
  if (synthdata->cyclesize > fftsize / 2) {
    for (l1 = 0; l1 < synthdata->poly; l1++)
      for (int out = 0; out < 4; out++)
        memset(data[out][l1], 0, synthdata->cyclesize * sizeof(float));
    return;
  }

  //       *** Insuring continuity across FFTs  ***
  //    One problem with shifting, etc. is to insure
  //    that the output is continuous in position
  //    across FFT frames.  If *all* you do is forward and
  //    reverse FFT, then there's no problem.  However, if you
  //    do any manipulation of the FFT-format data, then you can
  //    (and usually do) get steps in output at the frame boundaries
  //    when you transform back.  This is audible as a series of
  //    signal-dependent pulses at the frame rate (about 48 Hz for
  //    a cycle size of 1024 and a 48 KHz sample rate. )
  //
  //    The hack fix we use here is to keep a buffer of the last
  //    cyclesize samples we saw, and append them together, then
  //    pick a chunk with level- and gradient-matching to use as
  //    our output.  This is turned on and off by the "Dynamic
  //    splicing" checkbox.
  //
  //    To keep the CPU load down, we stay with a power-of-two FFT
  //    size.  That is, 2 * cyclesize; compared to something not a
  //    power of two, say 1280, 2048 is actually a lot faster to
  //    execute and so what looks like more work is actually
  //    considerably less work.


  //   Did the user change the FFT windowing function?
  if (myFFTWindowFunc != whichwin) {
    whichwin = myFFTWindowFunc;
    for (l2 = 0; l2 < fftsize; l2++)
      window[l2] = windowcurve (whichwin, fftsize, l2, 0.25);
  }

  //  Our outside loop is the polyphony loop.
  for (l1 = 0; l1 < synthdata->poly; l1++) {

    //  copy the modulator input into inbuf (remember that fftsize is
    //   generally much larger than cyclesize, so that we actually
    //   have several cyclesize-worths of data in the FFT input buffers
    //   and we slide them down by cyclesize on every cycle.

    //  Slide down what's already in...
    for (l2 = 0; l2 < fftsize - synthdata->cyclesize; l2++) {
      modbuf[l1][l2] = modbuf [l1] [l2 + synthdata->cyclesize];
    }
    //  And pack in the new data.
    for (l2 = 0; l2 < synthdata->cyclesize; l2++) {
      modbuf[l1][l2 + fftsize - synthdata->cyclesize ] = inModulator[l1][l2];
    }

    //    window the input buffer to modinforward
    for (l2 = 0; l2 < fftsize ; l2++) {
      modinforward[l2] = modbuf[l1][l2] * window[l2];
    }

    //   QUICKCHECK just copies modulator-in to vocoder-out.  It
    //    verifies that nothing grotesque got broken.
//#define QUICKCHECK
#ifdef QUICKCHECK
    for (l2 = 0; l2 < (unsigned int) synthdata->cyclesize; l2++)
      data[1][l1][l2] = creal (modinforward[l2 + fftsize/4]);
    return;
#endif
    //   and forward FFT the modulator
    fftw_execute (planmodforward);

    //    copy the FFT of the modulator to modinbackward.
    //for (l2 = 0; l2 < fftsize; l2++)
    //  modinbackward[l2] = modoutforward[l2];
    modinbackward = modoutforward;

    //     Send the FFT of the modulator to the output for giggles
    //     and get an approximation of the first harmonic too.
    float firstharmonicval;
    int firstharmonicindex;
    firstharmonicval = 0.0;
    firstharmonicindex = 1;
    for (l2 = 1; l2 < (unsigned int) synthdata->cyclesize; l2++) {
      data[2][l1][l2] = logf(fabs(modoutforward[l2].real()) + 1.0);
      if (data[2][l1][l2] > firstharmonicval) {
	firstharmonicindex = l2;
	firstharmonicval  = data[2][l1][l2] ;
      }
    };
    data[2][l1][0] = -10.0;
    for (l2 = 0; l2 < (unsigned int) synthdata->cyclesize; l2++) {
      data[3][l1][l2] = log2 (firstharmonicindex);
    };

    //   intermediate frequency-domain munging of modulator
    //   Frequency (additive, Bode-style) shifting first
    for (l2 = 0; l2 < fftsize; l2++)
      modinbackward[l2] = 0.0;

    int lclfrq;
    for (l2 = 0; l2 < fftsize/2; l2++) {
      //   positive frequencies (first half) of the FFT result
      lclfrq = l2 + (int)freqshift + vcfreqshift * inFreqShift[l1][0];
      lclfrq = lclfrq > 0 ? lclfrq : 0;
      lclfrq = lclfrq < (int)((fftsize/2)-1) ? lclfrq : (fftsize/2)-1;
      modinbackward [lclfrq] = modoutforward [l2];
      //   Negative frequencies (second half of the fft result);
      //   DC (l2 == 0) has no mirror bin, index fftsize is out of range (F24)
      if (l2 > 0)
        modinbackward [(fftsize - lclfrq) % fftsize] = modoutforward [fftsize - l2];
    }

    // Pitchshifting (multiplicative, harmonic-retaining) shifting.
    // Note that we reuse the modoutforward as working space
    //for (l2 = 0; l2 < fftsize; l2++) {
    //  modoutforward[l2] = modinbackward[l2];
    //};
    modoutforward = modinbackward;

    for (l2 = 0; l2 < fftsize; l2++)
      modinbackward[l2] = 0.0;

    float psmod, psfactor;
    psmod = (pitchshift + vcpitch * inPitchShift[l1][0]);
    psfactor = pow (2.0, psmod);
    for (l2 = 0; l2 < fftsize/2; l2++) {
      //   positive frequencies (first half) of the FFT result
      lclfrq = l2 * psfactor;
      lclfrq = lclfrq > 0 ? lclfrq : 0;
      lclfrq = lclfrq < (int)((fftsize/2)-1) ? lclfrq : (fftsize/2)-1;
      //   Old way to pitch shift: just move the bucket.  But this puts
      //   nulls wherever the energy is split between two buckets with
      //   a 180 degree phase difference.
      if (rtheta == 0) {
            modinbackward[lclfrq] += modoutforward [l2];
            if (l2 > 0)   // DC has no mirror bin (F24)
              modinbackward[(fftsize - lclfrq) % fftsize] += modoutforward [ fftsize - l2];
      }
      else
	{
	  //
	  //   Better way: move freq. bin, multiply angle by octave motion.
	  //
	  modinbackward[lclfrq] +=
	    std::abs(modoutforward[l2])
	    * std::exp (I * ( std::arg (modoutforward [l2])
			  + (l2 * phaseshift * psfactor)));
	  if (l2 > 0)   // DC has no mirror bin (F24)
	    modinbackward[(fftsize - lclfrq) % fftsize] +=
	      std::abs (modoutforward [ fftsize - l2])
	      * std::exp (I * ( std::arg (modoutforward [ fftsize - l2])
			    + (l2 * phaseshift * psfactor)));
	};
    }
    //     The munged modulator is now in "inbackward"
    //     so inverse-FFT it and output it as altered modulator.
    fftw_execute (planmodbackward);

    //   renormalize the time-domain modulator output
    for (l2 = 0; l2 < fftsize; l2++) {
      modoutbackward [l2] = modoutbackward[l2] / (double) fftsize;
      modoutbackward [l2] = modoutbackward[l2] / (double) window[l2];
    }

    unsigned int i;
    float residual;
    int clomatch_index;


    //     Splicing the new output to the results
    if (dynsplice == 0.0) {
	//   output it as the altered modulator.
	for (l2 = 0; l2 < synthdata->cyclesize; l2++) {
	  data[0][l1][l2] =
              modoutbackward[l2 + fftsize/2 - synthdata->cyclesize/2].real();
	}
      }
    else
      {
	//   find where in our altered modulator output where a "close match"
	//   exists to our previous output value, then output one
	//   cyclesize worth starting there.  Note that since we start at the
	//   start, we get almost a complete fftsize worth of range to
	//   choose from.
	float clov_sofar;
	float tval, dtval;
	int searchstart;
	float spliceval, dspliceval;

        searchstart = fftsize/2 - synthdata->cyclesize;
        if (searchstart < 1)
            searchstart = 1;

        clomatch_index = searchstart;
	spliceval = data[0][l1][synthdata->cyclesize - 1];
	dspliceval = spliceval - data[0][l1][synthdata->cyclesize - 2];
	clov_sofar= fabs(modoutbackward[clomatch_index].real()-spliceval);
	for (l2 = searchstart;
	     l2 < (searchstart + synthdata->cyclesize);
	     l2++)
	  {
	    tval = modoutbackward[l2].real();
	    dtval = tval - modoutbackward [l2-1].real();
	    if (
		((fabs (tval - spliceval )) < clov_sofar )
		&& ((dtval * dspliceval ) >= 0)
		 )
	      {
		clov_sofar= fabs (tval - spliceval );
		clomatch_index = l2;
		// fprintf (stderr, "%f %d ", clov_sofar, clomatch_index);
	      }
	  };
	//  fprintf (stderr, "%d %f %f ",
	//      clomatch_index, clov_sofar, clodv_sofar);

	//   What's our residual error, so that we can splice this
	//   with minimal "click"?
	residual = + spliceval - modoutbackward[clomatch_index].real();

	//  Move our wave, with the best match so far established, to
	//   the output buffer area.
	for (l2 = 0; l2 < synthdata->cyclesize; l2++) {
	  data[0][l1][l2] = modoutbackward[clomatch_index + l2].real()
	    + ((1.0 - (float(l2) / float(synthdata->cyclesize))) * residual);
	};

      };

    // fprintf (stderr, "%f %d  \n", residual, clomatch_index);

    //     Now it's time to do the carrier.
    //
    for (l2 = 0; l2 < fftsize - synthdata->cyclesize; l2++) {
      carrbuf [l1][l2] = carrbuf [l1][l2 + synthdata->cyclesize];
    }

    for (l2 = 0; l2 < synthdata->cyclesize; l2++) {
      carrbuf [l1][l2 + fftsize - synthdata->cyclesize] = inCarrier[l1][l2];
    }

    for (l2 = 0; l2 < fftsize; l2++) {
      carrinforward [l2] = carrbuf [l1][l2] * window[l2];
    }

    fftw_execute (plancarrforward);

    for (l2 = 0; l2 < fftsize; l2++) {
      carrinbackward[l2] = carroutforward[l2];
    };

    //   carroutforward now has the carrier,

    //      modoutforward now has the modulator.
    //   Group the modulator into channels, and multipy the channels
    //   over the carrier.

    //   clamp in float: a negative value converted to unsigned is UB (F27)
    float lcf = channels + vcchannels * inChannels[l1][0];
    unsigned int localchannels;
    if (lcf < 1)
        localchannels = 1;
    else if (lcf > (float)(fftsize - 1))
        localchannels = fftsize - 1;
    else
        localchannels = (unsigned int) lcf;

    //   window width in bins; slider minimum is 1 (F27)
    const unsigned int nch = channels < 1 ? 1 : (unsigned int) channels;

    for (l2 = 0; l2 < fftsize; l2++) {
      modmap[l2] = 0;
      //       initial conditions...
      if (l2 == 0)
	for (i = 0; i < nch && i < fftsize; i++)
	  modmap[l2] += std::abs(modoutforward[l2 + i]);
      else
	modmap [l2] = modmap[l2 - 1];

      //    add the heads, subtract the tails; indices stay inside the
      //    buffer (F27: head index ran past fftsize, l2 - channels < 0 was
      //    converted to unsigned)
      if (l2 + nch < fftsize)
	modmap[l2] += std::abs(modoutforward[l2 + nch]);
      if (l2 >= nch)
	modmap[l2] -= std::abs(modoutforward[l2 - nch]);
    }

    //   Normalize the modmap
    for (l2 = 0; l2 < fftsize; l2++)
      modmap[l2] = modmap[l2] / localchannels;

    //   Do attack/release
    for (l2 = 0; l2 < fftsize; l2++) {
      if (modmap [l2] > armodmap[l2])
	armodmap [l2] += (1 - attack) * (modmap[l2] - armodmap[l2]);
      if (modmap [l2] < armodmap[l2])
	armodmap [l2] += (1 - release) * (modmap[l2] - armodmap[l2]);
    }

    //   multiply the carrier by the modulation map.
    for (l2 = 0; l2 < fftsize; l2++) {
      carrinbackward[l2] = carroutforward[l2] * (double) armodmap[l2];
    }

    //   reverse transform to final output, and renormalize by 1/fftsize.
    fftw_execute (plancarrbackward);

    int offset;
    for (l2 = 0; l2 < synthdata->cyclesize; l2++) {
      offset = l2 + (fftsize/2) - (synthdata->cyclesize / 2);
      data[1][l1][l2]=
	(carroutbackward[offset].real()/window[offset]) / (fftsize * 100);
    };
  };
}
