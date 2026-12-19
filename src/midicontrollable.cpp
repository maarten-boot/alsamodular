#include <math.h>

#include "guiwidget.h"
#include "midicontrollable.h"
#include "midiwidget.h"
#include "midislider.h"


QString MidiControllableBase::temp;

MidiControllableBase::MidiControllableBase(Module &module,
        const QString &aname)
    : name(aname), module(module), midiSign(true)
{
    midiControllableListIndex = module.midiControllables.count();
    module.midiControllables.append(this);
}

MidiControllableBase:: ~MidiControllableBase()
{
}

void MidiControllableBase::updateMGCs(MidiGUIcomponent *sender)
{
    module.mcAbleChanged(this);

    QList<MCed*>::const_iterator it;
    for (it = mcws.constBegin(); it != mcws.constEnd(); it++)
        if (*it != sender)
            (*it)->mcAbleChanged();

    if (sender)
        synthdata->midiWidget->guiComponentTouched(*this);
}


void MidiControllableBase::connectToController(MidiControllerKey midiController)
{
    if (!midiControllerList.contains(midiController)) {
        midiControllerList.append(midiController);
        synthdata->midiWidget->addMidiControllable(midiController, this);
    }
}

void MidiControllableBase::disconnect(bool *updateActiveMidiControllers)
{
  synthdata->guiWidget->remove(this);
  while (midiControllerList.count())
    disconnectController(midiControllerList.at(0), updateActiveMidiControllers);
}

void MidiControllableBase::disconnectController(
        MidiControllerKey midiController, bool * /*updateActiveMidiControllers*/)
{
    midiControllerList.removeAll(midiController);
    synthdata->midiWidget->removeMidiControllable(midiController, this);
}

QString MidiControllableBase::getCleanName()
{
    QString cleanname = name;
    /*strip keyboard shortcut control character*/
    int idx = cleanname.indexOf('&');
    if (idx >= 0)
        cleanname.remove(idx, 1);
    return cleanname;
}


QString MidiControllableBase::getName()
{
    return name;
}


/*MidiControllableDoOnce*/
void MidiControllableDoOnce::updateMGCs(MidiGUIcomponent */*sender*/)
{
    trigger();
}

bool MidiControllableDoOnce::setMidiValueRT(int control14)
{
    if (!midiSign)
        control14 = CONTROL14_MAX - control14;

    if (control14 > std::max((CONTROL14_MAX * 3) / 4, lastVal)) {
        lastVal = CONTROL14_MAX;
        return true;
    }

    if (control14 < std::min(CONTROL14_MAX / 4, lastVal))
        lastVal = control14;

    return false;
}

int MidiControllableDoOnce::getMidiValue()
{
    return 0;
}

int MidiControllableFloat::scale(float v)
{
    float r;

    if (isLog) {
        if (v < 1e-4)
            v = 1e-4;
        r = logf(v);
    } else
        r = v;

    return (int)(r * SLIDER_SCALE);
}

int MidiControllableFloat::sliderMin()
{
    return scaledMin;
}

int MidiControllableFloat::sliderMax()
{
    return scaledMax;
}

int MidiControllableFloat::sliderVal()
{
    return scale(value);
}

int MidiControllableFloat::sliderStep()
{
    return 0;
}

float MidiControllableFloat::toFloat(int val)
{
    float v = (float)val / SLIDER_SCALE;

    if (isLog)
        v = expf(v);

    return v;
}

/* Keep v inside the module's range: patch files and presets are not
 * checked (S29), and e.g. a delay past 10 reads before its buffer. */
float MidiControllableFloat::clamp(float v)
{
  if (v > max)
    v = max;
  if (v < min)
    v = min;
  return v;
}

void MidiControllableFloat::setValRT(int val) { value = clamp(toFloat(val)); }

void MidiControllableFloat::setVal(int val, MidiGUIcomponent *sender)
{
    setValRT(val);
    updateMGCs(sender);
}

void MidiControllableFloat::setLog(bool log)
{
    isLog = log;
    scaledMin = scale(varMin);
    scaledMax = scale(varMax);
    updateFloatMGCs();
    updateMGCs(NULL);
}

void MidiControllableFloat::setNewMin(int min)
{
  varMin = clamp(toFloat(min));
  scaledMin = scale(varMin);
  updateFloatMGCs();
  updateMGCs(NULL);
}

void MidiControllableFloat::setNewMax(int max)
{
  varMax = clamp(toFloat(max));
  scaledMax = scale(varMax);
  updateFloatMGCs();
  updateMGCs(NULL);
}

void MidiControllableFloat::setNewMin()
{
    varMin = value;
    scaledMin = scale(varMin);
    updateFloatMGCs();
    updateMGCs(NULL);
}

void MidiControllableFloat::setNewMax()
{
    varMax = value;
    scaledMax = scale(varMax);
    updateFloatMGCs();
    updateMGCs(NULL);
}

void MidiControllableFloat::resetMinMax()
{
    varMin = min;
    scaledMin = scale(varMin);
    varMax = max;
    scaledMax = scale(varMax);
    updateFloatMGCs();
    updateMGCs(NULL);
}

void MidiControllableFloat::updateFloatMGCs()
{
    QList<MCed*>::const_iterator it;
    for (it = mcws.constBegin(); it != mcws.constEnd(); it++) {
        MidiSlider * s = dynamic_cast<MidiSlider *>(*it);
        if (s)
            s->minMaxChanged();
    }
}

bool MidiControllableFloat::setMidiValueRT(int control14)
{
    if (!midiSign)
        control14 = CONTROL14_MAX - control14;

    int scaledVal = scaledMin + ((long long)(scaledMax - scaledMin) * control14) / CONTROL14_MAX;
    setValRT(scaledVal);

    return true;
}

int MidiControllableFloat::getMidiValue()
{
    return 0;
}

const QString &MidiControllableFloat::minString()
{
    return temp.setNum(varMin, 'g', 3);
}

const QString &MidiControllableFloat::maxString()
{
    return temp.setNum(varMax, 'g', 3);
}

const QString &MidiControllableFloat::valString()
{
    return temp.setNum(value, 'g', 3);
}
