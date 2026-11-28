# ntUtils Manual

ntUtils is a simpel utility plugin containing the most relevant utility features
that a sound tech might need on every channel. Features include:

- Phase reverse.
- Short delay for time alignment.
- 3rd order high pass filter with variable Q.
- 5th order soft clipper.
- ![ntUtils](img/ntUtils.png)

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

The UI is displayed above. It's quite self explanatory. The main features are
controlled on the three larger knobs, including **Delay Time** is milliseconds,
**HPF Frequency** and **Drive** of the soft clipper.

Below the three main controls are two secondary controls, **HPF Q**, the
resonance of the high pass filter and **Trim** in order to trim the gain level.
