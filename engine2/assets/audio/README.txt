Aurora Tideline audio • Beta 4

The bank contains 152 PCM files. The first 29 come from the project's
Breakwater Signal Suno sessions. They include two score loops from take A,
24 edited voice excerpts for Azure Bastion, Rifle Team and Kestrel, and
three effects. Take B supplies two more score loops. Wind, waves and
aircraft passes are synthesized offline. The mixer also synthesizes
short interface sounds, status alerts and additional combat effects.

The Radio directory contains 96 short commands across three fleets and
eight roles, 15 camera cues, five endings and two commander announcements. The project scripts
use synthetic English voices from Kokoro v1.0. These are shared role
voices. Individual models within a role can use the same call. The game
and its installers contain the rendered WAV files only.

Run these commands from engine2 to regenerate the bank. The input Audio
folder is in the project owner's Aurora-Tideline-Audio.zip. Use Python
with numpy, scipy, soundfile and kokoro-onnx 0.6.1 and an FFmpeg install.
Provide the Kokoro v1.0 ONNX model and voices file separately.

python3 tools/audio.py /path/to/Audio
python3 tools/atmosphere.py /path/to/Audio
python3 tools/radio.py kokoro-v1.0.onnx voices-v1.0.bin
python3 tools/radio.py kokoro-v1.0.onnx voices-v1.0.bin --story
python3 tools/radio.py kokoro-v1.0.onnx voices-v1.0.bin --construction
python3 tools/radio.py kokoro-v1.0.onnx voices-v1.0.bin --promotion

The speakers and lines come from src/campaign_script.inc. Add --only 12 13 to
record selected lines again. Sound::StoryLines must match the number of lines.
Each chapter uses three scenes followed by the last speaker's ending.
The SDL mixer takes 32 kHz signed 16-bit WAV. Voices are mono. Music
and effects are stereo. Run the audio CTest to check the generated files.

These recordings are separate from the engine source. This notice grants
no additional permission to redistribute audio.
