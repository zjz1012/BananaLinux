"""Run with a built libdscore-menu.so and a directory of BananaOS .frag files.

On Mesa hosts use EGL_PLATFORM=surfaceless and build the bridge with
-DDSCORE_SHADER_TEST to allow libGL dispatch when libGLESv2 is unavailable.
Each subprocess represents one launch (the shader is fixed at startup).
"""
import ctypes as ct
import os
from pathlib import Path
import subprocess
import sys
import tempfile


def draw(library, width, mode):
    present = ct.CDLL(library).rgds_present_canvas
    present.restype = None
    height, pitch = width * 3 // 4, width + 1
    frame = (ct.c_uint32 * (height * pitch))()
    for screen in (0, 1):
        ct.memset(frame, 128, ct.sizeof(frame))
        frame[0] = 0xffa04010
        present(screen, frame, width, height, pitch)
        assert frame[width] == 0x80808080, "pitch padding overwritten"
        if mode == "bypass":
            assert frame[0] == 0xffa04010 and frame[100] == 0x80808080
        elif mode == "solid":
            assert frame[0] == frame[100] == 0xffff0000


def check(library, directory):
    files = sorted(Path(directory).glob("*.frag"))
    assert files, "no shaders found"
    with tempfile.TemporaryDirectory() as tmp:
        good = Path(tmp) / "solid.frag"
        good.write_text("precision mediump float; void main(){gl_FragColor=vec4(1.,0.,0.,1.);}")
        bad = Path(tmp) / "bad.frag"
        bad.write_text("not GLSL")
        for width in (640, 1024):
            for file, mode in [(good, "solid"), (bad, "bypass"), ("", "bypass"),
                               (Path(tmp) / "missing.frag", "bypass")] + [(f, "load") for f in files]:
                result = subprocess.run([sys.executable, __file__, library, str(width), mode],
                                        env=dict(os.environ, DSCORE_FRAG=str(file)),
                                        stderr=subprocess.PIPE, text=True, check=True)
                if mode != "bypass":
                    assert " on " in result.stderr and "bypassing" not in result.stderr, (file, result.stderr)
            print(width, "OK", len(files), "filters + fallback and colour checks")


if __name__ == "__main__":
    if len(sys.argv) == 4:
        draw(sys.argv[1], int(sys.argv[2]), sys.argv[3])
    else:
        check(*sys.argv[1:])
