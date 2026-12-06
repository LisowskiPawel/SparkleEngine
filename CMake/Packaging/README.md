# SparkleEngine inspection bundle

Extract the entire ZIP into a local folder and open `LaunchSparkle.cmd`. In **Quick Start**, select **Editor** or **Game** and **D3D12** or **Vulkan**, then open a prepared scene. Start with **Empty** to check startup and navigation. If **Cesium Man** is prepared, hold the camera still and watch one loop of its authored motion.

Hold the right mouse button over the viewport to look. Use **WASD** or the arrow keys to move, **E/Space** to rise, **Q/C** to descend, and **Shift** to move faster. Use the wheel to adjust speed and **Esc** to release mouse look. **F11** or **Alt+Enter** switches between the window and borderless fullscreen. In Editor, **File > Reload Level** restores the saved level, and **Window > Settings > Reset rendering defaults** restores the rendering settings.

Compare the ZIP's SHA-256 with the value supplied with the archive before extraction. `manifests/sparkle-package-manifest.json` lists the three Shipping products, supplied files and dependencies, system requirements, and notice paths. Keep the extracted tree together. Sparkle writes per-user settings, logs, and captures under `%LOCALAPPDATA%\SparkleEngine`.

This is an unsigned internal inspection bundle. Check its qualification record for the prepared scenes and tested graphics configurations. For source inspection, use the matching checkout identified by the manifest revision and start with `Projects/Showcase/README.md` and `Docs/Goals.md` there.
