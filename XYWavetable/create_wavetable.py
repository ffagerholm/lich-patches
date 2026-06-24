from argparse import ArgumentParser
from pathlib import Path
from scipy.io import wavfile


def main():
    parser = ArgumentParser()
    parser.add_argument("--input_path", "-i", required=True)
    parser.add_argument("--output_path", "-o", default="wavetable.h")
    parser.add_argument("--size", "-s", type=int, default=256)
    parser.add_argument("--xmax", "-x", type=int, default=8)
    parser.add_argument("--ymax", "-y", type=int, default=8)
    args = parser.parse_args()

    WAVETABLE_SIZE = args.size
    XMAX = args.xmax
    YMAX = args.ymax
    input_path = Path(args.input_path).resolve()
    output_path = Path(args.output_path).resolve()
    print(f"Reading data from: {input_path}")

    # Read wav-file
    _, data = wavfile.read(input_path)
    # Calculate maximum amplitude
    max_scale = max(abs(data.max()), abs(data.min()))
    # rescale to the range [-1, 1] and reshape to and array with dimensions: (xmax, ymax, size)
    waves = (data.astype(float) / max_scale).reshape(XMAX, YMAX, WAVETABLE_SIZE)
    # Write data to a header file for the wavetable
    print(f"Writing header file to: {output_path}")
    with open(output_path, "w") as f:
        f.write("#pragma once\n")
        f.write(f"const int WAVETABLE_SIZE = {WAVETABLE_SIZE};\n")
        f.write(f"const int XMAX = {XMAX};\n")
        f.write(f"const int YMAX = {YMAX};\n")
        f.write("const float waves[XMAX][YMAX][WAVETABLE_SIZE] = {\n")
        for i in range(XMAX):
            f.write("    {\n")
            for j in range(YMAX):
                f.write("        { ")
                for k, x in enumerate(waves[i][j]):
                    f.write(f"{x:.8f}")
                    if k < WAVETABLE_SIZE - 1:
                        f.write(", ")
                    else:
                        f.write(" ")
                f.write("        },\n")
            f.write("    },\n")
        f.write("};\n")


if __name__ == "__main__":
    main()
