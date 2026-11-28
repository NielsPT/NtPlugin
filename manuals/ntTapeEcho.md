# ntTapeEcho Manual

ntTapeEcho is a modulating delay effect with 2nd order high and low pass filters
and 3rd order soft clipping in the feed forward path. Modulation is sinusoid and
uses an intersample delay line for smooth operation.

![ntCompressor](img/ntTapeEcho.png)

## General Controls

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

## Controls

The plugin has the following controls.

### Mode

There are three modes:

- **Dual** mode allows separate control over the delay time for each channel.
- **Link** mode links the right side delay time to the left, allowing relative
  adjustment based on both subdevission and direct offset in delay time between
  channels.
- **Sync** mode links delay time to the host tempo.

### Time Left

Sets the delay time for the left channel in milliseconds.

### Time Right

Sets the delay time for the right channel in milliseconds.

### Feedback

Controls the feedback level of the channel with the shortest delay time.
Feedback for channel with the longest delay time will be calculated from this in
order to always match the reverberation of the two channels. This means that
this parameter does not behave exactly as one might expect.

### Drive

Controls the gain of the soft clipper, which is gain matched on the output.

### HPF

Controls the frequency of the high pass filter.

### LPF

Controls the frequency of the low pass fitler.

### Q HP and Q LP

Controls the Q of the high- and low pass filters respectively. A Q above 0.707
is underdampened, adding to the feedback at the selected cutoff frequency. It
gets dirty.

### Modulation Controls

The three mosdulation controls are placed to the right of the two Q controls.

- Mod Freq controls the frequency of the modulation.
- Mod Depth controls the amount of modulation.
- Mod Phase controls the phase offset of the modulation frequency between left
  and tight side. Set to 0 for mono modulation.

### Offset

The offset control adds extra delay time to the right side delay time for stereo
spread.

### Noise

Adds band limited pink noise to the signal for a realistic tape effect.

### Mix

Fades from dry, unprocessed to wet, processed signal.
