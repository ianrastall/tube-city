# Record a Tube City announcer

Record one woman reading the lines below, or ask a voice actor for an original recording you can use in the game. Ask for a calm station-platform delivery with a steady pace, clear destination names and a brief pause between lane choices. Keep the first junction call under five seconds and the other junction calls under seven seconds. Record one mono track in a quiet room, with the microphone about 15–20 cm away and slightly off-axis. A clean take with peaks around −12 to −6 dBFS gives you room to edit.

## Audacity settings

1. Import the dry take and keep a clean copy. Trim the lead-in to about 80 ms and leave about 200 ms after the last word. Keep normal breaths and the spaces between lane choices. [Audacity recording and editing guide](https://manual.audacityteam.org/man/basic_recording_editing_and_exporting.html)
2. Under **Effect > EQ and Filters**, apply **High-Pass Filter** at **130 Hz** and **Low-Pass Filter** at **5,500 Hz**, both at **12 dB per octave**. This gives the voice a light loudspeaker sound. Raise the low-pass cutoff to 6,500 Hz if consonants become hard to hear. [High-pass filter](https://manual.audacityteam.org/man/high_pass_filter.html) · [Low-pass filter](https://manual.audacityteam.org/man/low_pass_filter.html)
3. Under **Effect > Volume and Compression**, start **Compressor** at **−18 dB threshold**, **2:1 ratio**, **10 ms attack**, **120 ms release**, and **0 dB make-up gain**. Use **Loudness Normalization** last at **−22 LUFS** and leave **Treat mono as dual-mono** checked. If the read sounds overprocessed, soften the compression and keep the original pacing. [Compressor](https://manual.audacityteam.org/man/compressor.html) · [Loudness Normalization](https://manual.audacityteam.org/man/loudness_normalization.html)
4. Use **File > Export Audio**. Export each line as **WAV (Microsoft)**, **mono**, **48,000 Hz**, **Signed 16-bit PCM**. Use the filenames below. [Audacity export formats](https://manual.audacityteam.org/man/export_formats_supported_by_audacity.html)

In Tube City, choose **Audio**, then **Open recordings folder** and copy the exported WAVs there. You can start with `junction-color-01.wav` and listen to it in **Practice**. The file replaces the installed female Windows voice for that junction. Each remaining call uses the Windows voice until its recording is supplied. [Windows voice list](https://support.microsoft.com/en-gb/accessibility/windows/narrator/appendix-a-supported-languages-and-voices)

## Recording lines

| Filename | Read |
| --- | --- |
| `junction-color-01.wav` | Lime for Scenic Loop, white for Central, gold for Express. |
| `junction-color-02.wav` | Green for Gardens, teal for Harbor, light blue for Skyline. |
| `junction-color-03.wav` | Orange for Overpass, white for Central, blue for Canal. |
| `junction-color-04.wav` | Pink for Market, gold for Express, teal for Harbor. |
| `junction-color-05.wav` | Lime for Scenic Loop, white for Central, violet for Towers. |
| `junction-color-06.wav` | Light blue for Skyline, gold for Express, green for Gardens. |
| `junction-color-07.wav` | Blue for Canal, teal for Harbor, orange for Overpass. |
| `junction-color-08.wav` | Teal for Harbor, white for Central, blue for Canal. |
| `junction-color-09.wav` | Green for Gardens, teal for Harbor, gold for Express. |
| `junction-color-10.wav` | Blue for Canal, orange for Overpass, teal for Harbor. |
| `junction-color-11.wav` | Lime for Scenic Loop, teal for Harbor, pink for Market. |
| `junction-color-12.wav` | Orange for Overpass, blue for Canal, light blue for Skyline. |
| `junction-color-13.wav` | Green for Gardens, light blue for Skyline, gold for Express. |
| `junction-color-14.wav` | Lime for Scenic Loop, white for Central, violet for Towers. |
| `junction-color-15.wav` | Green for Gardens, light blue for Skyline, orange for Overpass. |
| `junction-color-16.wav` | Blue for Canal, gold for Express, green for Gardens. |
| `junction-color-17.wav` | Light blue for Skyline, white for Central, lime for Scenic Loop. |
| `junction-color-18.wav` | Green for Gardens, light blue for Skyline, pink for Market. |
| `junction-color-19.wav` | Pink for Market, violet for Towers, gold for Express. |
| `junction-color-20.wav` | Blue for Canal, pink for Market, violet for Towers. |
| `junction-color-21.wav` | Lime for Scenic Loop, violet for Towers, pink for Market. |
| `junction-color-22.wav` | Pink for Market, gold for Express, orange for Overpass. |
| `junction-color-23.wav` | Green for Gardens, violet for Towers, pink for Market. |
| `junction-color-24.wav` | Pink for Market, ivory for Terminal, violet for Towers. |
| `terminal.wav` | Next stop, the terminal. |
