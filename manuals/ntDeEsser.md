# ntDeEsser Manual

ntDeEsser is a traditional, fixed threshold deesser with selectable filter
shape. The sensor, which measures the signal level and determines the amount of
gain reduction, is always a bell filter.

![ntDeEsser](img/ntDeEsser.png)

The figure above displays the UI for the plugin.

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
the right of this, the **?** button opens the manual for the plugin.

## Mode

To the right in the UI is the **Mode** selection. **Mode** controls the shape of
the reduction filter. The modes are:

- **Bell** is a bell shaped filter, matching the detection filter. This is the
  default.
- **Shelf** mode uses a high shelving filter with full reduction at the selected
  **Frequency**. See below for details.
- **Wideband** Applies gain reduction to the entire bandwidth of the signal.

## Primary Controls

The UI has three primary controls:

- **Frequency** controls the frequency of the filter, cutoff for shelf and
  center frequency for bell. In **Wideband** mode, the bell filter is only used
  for the sensor, so here it controls center frequency for that.
- **Threshold** controls the level at which the plugin starts introducing gain
  reduction.
- **Reduction** is comparable to ratio on a compressor and can be used to reduce
  the amount of deessing action.

## Secondary Controls

Below the three main controls are the detailed controls. These include:

- **Q** Controls the Q of the Q of the sensor filter and in **Bell** mode the Q
  of the reduction filter in the audio path as well.
- **Lookahead** controls the attack of the gain reduction. The **Lookahead** is
  linked to the attack time so that the gain reduction can occur before the peak
  in the signal, making the deessing action less aggressive.
- **Release** controls the release time of the compression of the signal.

## Filters

![Filters](img/fixedZeros.impulse.magnitude_scaled.png)

The figure above displays the response of the bell and shelving filters. It is
clear how the shelving filter digs more into the mids as reduction is increased,
ensuring gain reduction at the selected frequency matching between **Bell** and
**Shelf** modes.
