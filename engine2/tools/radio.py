"""Produce Tideline's radio bank offline. Pass a Kokoro v1 ONNX model and voice archive.
The model and Python tools are unnecessary for the game and normal builds.
"""
import argparse
from pathlib import Path
import json

# Eight stations per fleet. Select, move, engage or work, and hold.
lines = [
    ("af_sarah", "Azure infantry.|Double time.|Cover the advance!|Hold this ground."),
    ("am_eric", "Armor detail.|Driver, advance.|Sight them in.|Brakes on."),
    ("bf_lily", "Azure flight.|Heading out.|Weapons live.|Back to station."),
    ("bm_george", "Bridge here.|New bearing.|Engage at will.|All stop."),
    ("af_jessica", "Engineer on call.|Tools packed.|Taking control.|Standing by."),
    ("am_echo", "Hauler here.|Changing route.|Starting a run.|Idling."),
    ("af_kore", "Mobile command.|Convoy moving.|Deploy the base.|Set the brakes."),
    ("bm_lewis", "Support online.|En route.|Understood.|Position held."),
    ("am_fenrir", "Ember guard.|Boots moving.|Break their line!|Dig in."),
    ("am_onyx", "Steel column.|Engines up.|Pour it on!|Hold the line."),
    ("af_aoede", "Ember air wing.|Burners lit.|Going in hot.|Returning."),
    ("am_michael", "Ember fleet.|Full ahead.|Light them up!|Cut the engines."),
    ("am_liam", "Wrench team.|On my way.|Cracking the locks.|Tools down."),
    ("af_bella", "Cargo crew.|Hauling out.|Fill the bins.|Parking here."),
    ("am_eric", "Foundry command.|Gears engaged.|Raise the works.|Halt here."),
    ("am_adam", "Crew at the ready.|Moving up.|We'll handle it.|Wait here."),
    ("bf_isabella", "Veil patrol.|Quiet steps.|Strike now.|Go still."),
    ("bm_daniel", "Veil armor.|Through the gap.|Cut through.|Holding."),
    ("bf_emma", "Veil airborne.|Changing course.|Diving in.|Turning back."),
    ("bm_fable", "Watch on deck.|Follow the current.|Fire on my mark.|Drift here."),
    ("af_river", "Signal team.|Taking the short path.|Rewriting access.|Going quiet."),
    ("bf_alice", "Collector here.|Clear path.|Drawing crystals.|Waiting."),
    ("bm_george", "Mobile relay.|Shifting position.|Open the relay.|Anchored."),
    ("af_nova", "Veil link open.|Slipping through.|Confirmed.|Signal held."),
]
roles = ("Infantry", "Armor", "Air", "Naval", "Engineer", "Miner", "Command", "Support")
root = Path(__file__).resolve().parents[1]
dest = root / "assets/audio/Radio"

def main():
    import numpy as np
    import onnxruntime as ort
    import soundfile as sf
    from kokoro_onnx import Kokoro
    from scipy import signal
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("model")
    p.add_argument("voices")
    mode = p.add_mutually_exclusive_group()
    mode.add_argument("--construction", action="store_true", help="Render the construction announcement")
    mode.add_argument("--promotion", action="store_true", help="Render the promotion announcement")
    mode.add_argument("--story", type=Path, help="Tab-separated speaker and script, in chapter order")
    a = p.parse_args()
    opts = ort.SessionOptions()
    opts.intra_op_num_threads = 3
    session = ort.InferenceSession(a.model, sess_options=opts, providers=["CPUExecutionProvider"])
    tts = Kokoro.from_session(session, a.voices)
    dest.mkdir(parents=True,exist_ok=True)
    def record(name, line, voice, fleet, story=False):
        wave, rate = tts.create(line, voice=voice, speed=1.03 if story else 1.12,
                                lang="en-gb" if voice.startswith("b") else "en-us")
        band = [(160,5700),(190,4050),(240,6700)][fleet]
        sos = signal.butter(3,(85,8500) if story else band,btype="bandpass",fs=rate,output="sos")
        filtered = signal.sosfilt(sos, wave)
        filtered *= (.108 if story else .132) / max(.001,float(np.mean(filtered**2)**.5))
        voice_mix = np.tanh(filtered*1.7)*.76
        if not story:
            # Short, fleet-specific squelch. Fall off before the consonant.
            t = np.arange(round(rate*.033))/rate
            click = np.sin(t*2*np.pi*(880,410,1210)[fleet])*.065*np.exp(-t*95)
            voice_mix = np.concatenate([click,voice_mix])
        n=min(rate//80,len(voice_mix)//2)
        voice_mix[-n:]*=np.linspace(1,0,n)
        sf.write(dest/(name+".wav"), signal.resample_poly(voice_mix,32000,rate),32000,subtype="PCM_16")
        print(name, round(len(voice_mix)/rate,2), line, flush=True)
    if a.construction:
        record("construction", "Construction complete.", "af_kore", 0, True)
    elif a.promotion:
        record("promoted", "Unit promoted.", "af_kore", 0, True)
    elif a.story:
        for i,row in enumerate(a.story.read_text().splitlines()):
            speaker, line = row.split("\t")
            fleet = {"Mara":0, "Orrin":1, "Sen":2}[speaker]
            record("story"+str(i),line,["af_kore","am_onyx","bf_emma"][fleet],fleet,True)
    else:
        script = []
        for i,(voice,calls) in enumerate(lines):
            for line in calls.split("|"):
                record(str(len(script)),line,voice,i//8)
                script.append(json.dumps(line)+",")
        assert len(script)==96
        (root/"src/calls.inc").write_text("\n".join(script)+"\n")
if __name__=="__main__":
    main()
