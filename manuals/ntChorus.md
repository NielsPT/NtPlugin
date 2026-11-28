# ntChorus Manual

ntChorus is a classic chorus effect using intersample delay modulation. A
user-controllable wet delay lets you use it more in as a phaser by setting to 0
or an audible delay effect by increasing the value. High and low pass filters
are first order and can be used to make the effect less obvious while a phase
control inserts an offset between left and right channel in order to increase
the stereo spread.

![ntChorus](img/ntChorus.png)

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
