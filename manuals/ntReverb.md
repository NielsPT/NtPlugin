# ntReverb manual

ntReverb is a classic reverb algorithm utilizing a free delay network with 32
delay lines for reverb tail along with a discrete early reflections generator in
the form of a multitap delay line with 16 taps.

## Controls

![ntReverb](img/ntReverb.png)

The UI of the plugin is displayed above. The plugin is divided into i number of
blocks, processed in the order they are presented in the UI.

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

The two primary controls are:

- **Time** sets the reverb time for the tail portion of the output. It does not
  influence the early reflections.
- **Predelay** delays both the early reflection and tail pars of the output.
  This is good for separating the reverb from the main signal, making it less
  muddy.

### Early

The early reflections are controlled in the next section after the primary
controls. Controls for early reflections include:

**First** sets the delay time of the first early reflection. **Last** sets the
delay time for the last early reflection. The remaining delay times are selected
automatically based on prime numbers in between the two.**First** and **Last**
can be seen as a distance to the nearest wall and a room size for the early
reflections. **Decay** controls how fast the early reflections die out. At a
setting of 0, all reflections will have the same level, sounding very unnatural,
at a setting of 1, the reflections die out fast and naturally, according to the
inverse square law. This makes them disappear very fast. The behavior of the
parameter is depentant of the settings of **firs** and **last**, so one must
expect to adjust this when changing the time constants.

### Modulation

Modulation is applied to the input of the tail generator, thus it's not
modulation of the delay network itself as in a traditional reverb effect. The
modulator uses intersample delay line to achieve smooth modulation. **Depth**
control how much the signal is modulated and **Frequency** controls the speed of
the modulation.

### Tail

The tail part of the reverb has the same **First** and **Last** settings as the
early reflections, which work basically the same way. Increasing **Fist** moves
the reverb further away, increasing **Last** makes the virtual room larger.
These parameters are basically the settings that change on a traditional reverb
when you select between the classic "hall", "room" "cathedral" and so on, so
modifying them sounds like an all new algorithm. Changing these touches
basically everything, so be ready to adjust the damping and other settings after
changing these.

Besides to **First** and **Last**, the tail has a dedicated **Drive** control.
This it a soft clipper on the input of the tail, which can be used to add some
character to the tail so it's not so pretty.

### Damping

Damping affects only the tail. **Damp** reduces the high frequency energy in the
feedback loop of the tail generator. Thus, the numbers seem very small. Bear in
mind that reducing 1 dB of high frequency energy for each time around the loop
for a loop repeating ten times ends with a 10 dB reduction. **Damp Freq**
controls the frequency above which the damping is active. **Low Mult** is
similar to the damping, but in the linear domain. A setting of 0.5 will half the
reverb time at the low frequencies, a setting of 2 will double it. **Damp Freq**
controls the frequency below which the **Low Mult** is active.

### Filters

The filters section contain high- and low pass filters, which affect both early
reflections and the tail.

### Mixer

The output mixer controls relative levels of the early reflections, tail and dry
signal.
