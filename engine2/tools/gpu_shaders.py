"""Build the tactical pipelines for the target API. No runtime shader toolchain."""
import argparse
from pathlib import Path
import subprocess as sp

p = argparse.ArgumentParser()
p.add_argument("directory", type=Path)
p.add_argument("out", type=Path)
p.add_argument("--glslang", required=True)
p.add_argument("--cross")
p.add_argument("--target", choices=["spirv", "msl", "dxil"], required=True)
p.add_argument("--dxc")
args = p.parse_args()
args.out.parent.mkdir(parents=True, exist_ok=True)
with args.out.open('w') as f:
    for source in ['chart.vert', 'chart.frag', 'contacts.vert', 'contacts.frag']:
        shader = args.directory / source
        dst = args.out.parent / (source + '.spv')
        sp.run([args.glslang, '-V', str(shader), '-o', str(dst)], check=True)
        if args.target == 'msl':
            metal = sp.check_output([args.cross, str(dst), '--msl', '--msl-version', '20100'])
            data = metal + bytes([0])
        elif args.target == 'dxil':
            hlsl = dst.with_suffix('.hlsl')
            sp.run([args.cross, str(dst), '--hlsl', '--shader-model', '60', '--output', str(hlsl)], check=True)
            dst = dst.with_suffix('.dxil')
            profile = 'vs_6_0' if shader.suffix == '.vert' else 'ps_6_0'
            sp.run([args.dxc, '-E', 'main', '-T', profile, '-Fo', str(dst), str(hlsl)], check=True)
            data = dst.read_bytes()
        else:
            data = dst.read_bytes()
        f.write('alignas(4) static constexpr unsigned char '+source.replace('.', '_')+'[] = {\n')
        for i in range(0, len(data), 32):
            f.write(','.join(map(str, data[i:i+32])) + ',\n')
        f.write('};\n')
    f.write('#define TIDE_CHART_FORMAT SDL_GPU_SHADERFORMAT_'+args.target.upper()+'\n')
    f.write('#define TIDE_CHART_MAIN "' + ('main0' if args.target == 'msl' else 'main')+'"'+'\n')
