# ntSoftClip Manual

ntSoftClip is a soft clipping audio plugin. It includes a number of different
wave shapers for adding harmonics to a signal.

## Controls

![ntSoftClip](img/ntSoftClip.png)

The UI of ntSoftClip is displayed above. It contains three main controls, a
**Trim** to adjust the output level and a set of radion buttons to select mode.

### General Controls

Each plugin is this bundle has a number of general controls, placed at the top
of the UI on the gray bar. These include:

- **UI Scale**: Make the GUI smaller if you need the screen real estate or
  larger if you have bad eye sight and need it larger.
- **Theme**: Dark or light theme.
- **Oversampling**: User selectable oversampling. Makes more or less sense based
  on which plugin is used. For the soft clippers (ntTransformer and ntSoftClip),
  enabling this greatly increases the audio quality. For delays and reverbs,
  such as ntChorus, the CPU and memory usage explodes without a large benefit.

To the right of the controls, the plugin name and version is displayed and to
the right of this, the **?** button opens the manual for that plugin.

### Primary Controls

The primary controls include:

- **Tilt** applies a pre-emphasis filter to the signal before and a matching
  de-emphasis filter after the wave shaper. Positive settings will generate more
  distortion at high frequencies while negative will increase distortion to the
  lower frequencies.
- **LF drive onset** Controls a pre-emphasis filter that increases distortion by
  6dB/octave below the set frequency. Useful for simulating the way a
  transformer has increasing distortion towards low frequencies.
- **Drive** controls the amount of distortion the algorithm genartes.
- **LPF** controls the cutoff frequency of the optional low pass filter on the
  output, useful for emulation guitar effects.

### Trim

Below the primary controls is the **Trim** parameter, useful for adjusting the
output level.

### Mode

To the right is the **Mode** radio button set. Modes include:

- **Third** is a basic 3rd order, symmetrical soft clipper.
- **Fifth** is a 5th order, symmetrical soft clipper.
- **Hard** is, as the name implies hard clipping.
- **Alt1** is an alternative, 2nd order asymmetrical clipper, only affecting the
  upper half of the wave.
- **Third x-over** is the 3rd order soft clipper with a crossover at sample rate
  / 8. Thus, this changes behavior based on the sample rate. Introducing this
  cross over reduces the amount of harmonic content at high frequencies,
  reducing unmusical aliasing distortion.
- **Fifth x-over** is the same as **Third x-over**, but using a 5th order soft
  clipper.

## About Aliasing Distortion

A general issue with this kind of algorithm is _aliasing distortion_. Aliasing
is when the wave shaper generates energy outside the highest frequency that can
be represented digitally. The issue with this is that the highest possible
frequency, called the Nyquist frequency, acts as a mirror to frequencies, so
that when the input frequency rises, the aliasing product lowers in frequency,
which sound very numusical and broken. In order to avoid this, this plugin has
multiple options; the optional low pass filter can be used to filter aliasing
product away from the signal, the **x-over** modes can be used, or oversampling
can be enabled, raising the Nyquist frequency, and thus solving the problem at
the cost of added CPU usage. Which makes most sense depends on the source
signal. For truly full range signals, oversampling is probably best, unless you
like the way that **x-over** modes reduces high frequency distortion. For a DI
bass or guitar, we're not really interested in the high frequency stuff, so the
LPF is probably petter.
