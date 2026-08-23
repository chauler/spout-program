# Spout Effects

Spout Effects is a Windows real-time visual effects pipeline. It can accept video from webcams and Spout sources, apply visual effects, and re-output the result as a virtual webcam or a Spout source.

## Installation

Clone this repo with `git clone --recurse-submodules` and open the provided solution file with Visual Studio (tested with VS 2022). Select the Release configuration and build the solution. The executable will be located in `bin/$(Platform)/Release`.

## Usage

After running the executable, the editor window will open. On the left side of this window is the Options pane. In here, you can select your input type and output type as well as some effect-specific parameters. After selecting an input type, a dropdown list will appear with existing sources of that type (for webcam, a list of webcams; for spout, a list of spout senders). Once both an input and output have been selected, you will see a preview of the input and output video streams and the output will be available for use by other programs on your system.

## Contributing

Pull requests are welcome. For major changes, please open an issue first
to discuss what you would like to change.

## License

This project uses Unlicense. Dependencies may use other licenses.

## Linux support

Linux builds via CMake, with platform backends selected at compile time:

| Feature | Windows | Linux |
|---|---|---|
| Webcam input | escapi (DirectShow) | V4L2 (`src/sources/CamSource.cpp`) |
| Spout in/out | Spout2 SDK | stubbed (protocol is DirectX-only; consider NDI) |
| Virtual camera | Softcam driver | v4l2loopback device |
| Windowing/render | GLFW + OpenGL | identical |

```bash
sudo apt install build-essential cmake libglfw3-dev libglew-dev libglm-dev libfreetype-dev
cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build
```

The Visual Studio solution is untouched and still the reference way to build on Windows.

### Headless test harness

`harness/Dockerfile` builds the app and boots it under Xvfb with software GL,
asserting the editor window renders (screenshot saved to `/out/screenshot.png`):

```bash
docker build -f harness/Dockerfile -t spout-harness .
docker run --rm -v $(pwd)/harness-out:/out spout-harness   # exits 0 on PASS
```

Note: the virtual camera output needs the `v4l2loopback` kernel module
(`sudo modprobe v4l2loopback`), and Spout targets are unavailable by design on Linux.
