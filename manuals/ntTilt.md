# ntTilt Manual

ntTilt is a tilting EQ, dilivering a linear, tilted frequency response from -10
to +10 dB/decade. Negative tilt is darker, positive is brighter.

![ntTilt](img/ntTilt.png)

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

## The **Tilt** control

It's quite simple. Turn clockwise for brighter, counterclockwise for darker
sound.

## Behavior

The plot below displays the frequency response at varying settings from -10 to
+10 dB/decade. As shown a tilt of 10 dB/decade equates to a 30 dB difference
over the audio spectrum.

![ntTilt](img/ntTilt.impulse.magnitude.png)
