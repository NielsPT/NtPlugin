# ntGenerator Manual

ntGenerator is a generic signal generator providing sine, saw, square and
various noise signals.

![ntGenerator](img/ntGenerator.png)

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

## Mode

To the right in the UI is a radio button set for selecting the signal to be
generated. Options are:

- **Sine Wave** for a sine wave signal.
- **Saw Wave** is a symmetrical triangle wave.
- **Square Wave** generates a square wave.
- **White Noise** for white noise output.
- **Pink Niose** for pink noise output.
- **Filtered White** selects a white noise generator and enables high and low
  pass filters on the output.
- **Filtered Pink** selects a pink noise generator and enables high and low pass
  filters on the output.

## Primary Controls

The primary controls include **Frequency** for the selected wave, not applicable
to noise signals, **Wet** and **Dry** levels. **Wet** is the level for the
output of the generator it self, **Dry** is the level for the input to the
plugin, passed directly to the output.

## Secondary Controls

Below the primary control are the high and low pass cutoff frequencies for the
filtered versions of the noise signals.
