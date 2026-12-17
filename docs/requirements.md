# Requirements

## Purpose

Trim is a utility gain plug-in: one control that adds or removes gain, in dB, with fine resolution, plus a phase
(polarity) invert switch.

## Functional requirements

| ID | Requirement | Status |
|---|---|---|
| F1 | One gain control, in dB, that adds or removes gain. 0 dB = no change. | Implemented (v0.2.0) |
| F2 | Gain resolution of 0.001 dB (thousandths of dB). The value is shown with 3 decimals. | Implemented (v0.2.0) |
| F3 | Configurable view of the gain control: **knob** (rotary) or **fader** (vertical bar). Default: knob. | Implemented (v0.2.0) |
| F4 | Configurable range of the control: ± *R* dB, default *R* = 24 dB, settable from 1 to 48 dB in 1 dB steps. | Implemented (v0.2.0) |
| F5 | Phase invert switch (polarity inversion, multiplies the signal by −1). | Implemented (v0.2.0) |
| F6 | Resizable window: drag the bottom-right corner; all controls and text scale together (75 %–300 %, fixed aspect ratio). The size is saved with the project. | Implemented (v0.2.0) |
| F7 | 64-bit float processing: the same plug-in processes both 32-bit and 64-bit float audio natively (Cubase *Processing Precision* setting), with gain computed in double precision. | Implemented (v0.3.0) |
| F8 | Selectable skin: **Classic** (default) or **Amber** (warm dark panel, amber accents, monospaced values; knob and fader). Saved with the project. | Implemented (v0.3.0) |

## Parameters

| Name | Range | Default | Unit | Automatable |
|---|---|---|---|---|
| Gain | −48 … +48 (limited by the Range setting) | 0.000 | dB | yes |
| Phase Invert | off / on | off | – | yes |

Configuration (saved with the project, not automatable):

| Setting | Values | Default |
|---|---|---|
| View | Knob, Fader | Knob |
| Skin | Classic, Amber | Classic |
| Range | ± 1 … ± 48 dB | ± 24 dB |

### Design decisions

- **Fixed host range.** A VST3 parameter cannot change its range after the plug-in is loaded. The Gain parameter
  therefore has a fixed range of ±48 dB in the host (automation lanes show ±48 dB). The Range setting limits the
  control in the plug-in window; when the range is reduced, the current gain is clamped into the new range. The
  audio processing also clamps the gain to the range.
- **Gain smoothing.** Every gain change is ramped over 20 ms, linearly in dB (multiplicative ramp), to avoid
  clicks (zipper noise).
- **Polarity switch at zero crossing.** Any continuous transition from +x to −x passes through zero, which is
  heard as a short volume dip. Instead, each channel inverts at the next zero crossing of its input, where the
  samples before and after have opposite signs: the output stays continuous, with no dip and no click.
  If no crossing arrives within 50 ms (DC, very low frequencies), the channel falls back to a 5 ms ramp through
  zero. Signals below −100 dBFS are treated as a crossing.
- **Exact 0.001 dB grid.** The host parameter is a 32-bit float; before converting to gain, the value is snapped
  in double precision to the exact 0.001 dB grid. "0.000 dB" is therefore exactly unity gain (bit-transparent),
  and every step is applied exactly in the 64-bit path.
- **No latency**, no tail.

## User interface

- Gain control, knob or fader, with an editable value box below it (click and type, e.g. `-3.125`).
- Mouse: drag to change; **Shift + drag** for fine adjustment; mouse wheel; **double click** resets to 0 dB.
- Phase invert toggle (Ø).
- Configuration rows: *View* (Knob / Fader), *Range ± dB*, *Skin* (Classic / Amber).
  - Classic: drop-down lists, range as a number with +/− buttons.
  - Amber: plain text values; click View/Skin for a menu, drag the Range value (or double-click to type).
- Bottom line: version, build commit, build date.
- Resize grip in the bottom-right corner: the whole interface scales uniformly.

## Non-functional requirements

| ID | Requirement |
|---|---|
| N1 | Runs as VST3 in Cubase on Windows (x64) and macOS (Apple Silicon and Intel). |
| N2 | Mono and stereo tracks, any sample rate and buffer size supported by the host. |
| N3 | No audible glitches: no allocations or locks on the audio thread. |
| N4 | Passes pluginval at strictness level 5. |
| N5 | Settings (gain, phase, view, range, skin, window size) are saved and restored with the Cubase project. |

## Test procedure (in Cubase)

1. **F1/F2** – Insert Trim on an audio track with a test tone. Type `+6.000`: the level rises by 6 dB on the
   channel meter. Type `-0.001`, then `0.000`: values are accepted and shown with 3 decimals.
2. **F3** – Switch *View* to Fader and back to Knob: the control changes, the value is kept.
3. **F4** – Set Range to 12: the control spans −12 … +12. With gain at +20 dB, set range to 12: gain becomes
   +12.000 dB.
4. **F5** – Duplicate the track, enable Phase invert on one copy: the sum of the two tracks is silent.
5. **N5** – Save the project with non-default settings, close and reopen: all settings are restored.
6. **F7** – Studio Setup > Audio System > Processing Precision: 64 bit float. Trim loads and behaves the same;
   at 0.000 dB a null test against the dry track is silent.
7. **F8** – Switch Skin to Amber and back, in both Knob and Fader view: values are kept, all controls work.
8. **Automation** – Write automation on Gain and Phase Invert, play back: no clicks.
