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

#ifndef M_VOCODER_H
#define M_VOCODER_H

#include "module.h"

#include <atomic>
#include <vector>
#include <complex>
#include <fftw3.h>

#define MODULE_VOCODER_WIDTH                 105
#define MODULE_VOCODER_HEIGHT                150

class QTimer;

class M_vocoder : public Module
{
    Q_OBJECT

    float channels, vcchannels;
    float attack, release;
    float pitchshift, vcpitch;
    float freqshift, vcfreqshift;
    float phaseshift, vcphaseshift;
    int whichwin, myFFTWindowFunc;
    float dynsplice, rtheta;

    Port *port_M_modulator, *port_M_pitchshift, *port_M_freqshift,
      *port_M_channels, *port_M_carrier;

    Port *port_modfft_out, *port_firstharmonic_out,
      *port_altmodulator_out, *port_vocoder_out;

    fftw_plan planmodforward = nullptr, planmodbackward = nullptr,
      plancarrforward = nullptr, plancarrbackward = nullptr;

    std::vector<std::complex<double>> carrinforward, carroutforward,
        carrinbackward, carroutbackward,
        modinforward, modoutforward,
        modinbackward, modoutbackward;

    unsigned int fftsize = 0;
    float **inModulator, **inPitchShift, **inFreqShift,
      **inChannels, **inCarrier;
    // the previous time-based samples, for overlapping
    float **modbuf = nullptr, **carrbuf = nullptr;
    // window for FFT; computed once and reused.
    float *window = nullptr;
    // modulation map - result of FFT + channelize of modulator
    float *modmap = nullptr;
    // modmap with attack/release filtering.
    float *armodmap = nullptr;

    //  Everything sized by fftsize (S17). Built on the GUI thread, then
    //  swapped with the members above under rtMutex.
    struct FftBufs {
      unsigned int fftsize = 0;
      float **modbuf = nullptr, **carrbuf = nullptr;
      float *window = nullptr, *modmap = nullptr, *armodmap = nullptr;
      std::vector<std::complex<double>> carrinforward, carroutforward,
          carrinbackward, carroutbackward,
          modinforward, modoutforward,
          modinbackward, modoutbackward;
      fftw_plan planmodforward = nullptr, planmodbackward = nullptr,
        plancarrforward = nullptr, plancarrbackward = nullptr;
    };
    void allocFft(FftBufs &b, unsigned int size);
    void freeFft(FftBufs &b);
    void swapFft(FftBufs &b);
    //  fftsize the audio thread asks for (4 * cycle size)
    std::atomic<unsigned int> wantedFftsize;
    QTimer *rebuildTimer;

  private slots:
    void rebuildFft();

  public:
    float windowcurve (int windowfunc, unsigned int len, int elem, float alpha );
    M_vocoder(QWidget* parent=0, int id = 0);
    ~M_vocoder();
    void generateCycle();
};

#endif
