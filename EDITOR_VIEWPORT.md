# Engine Editor Viewport

The Android application uses a native Java editor shell around a C++ OpenGL ES 2.0 scene renderer.

## Implemented viewport controls

- One-finger drag in Select mode orbits the perspective camera.
- Pinch gestures zoom the perspective camera.
- Two-finger drag pans the camera.
- Tap a mesh in the viewport to select it using a perspective screen ray.
- The selected mesh displays a bounding outline and RGB world transform axes.
- Move, Rotate, and Scale tools modify the selected scene object's transform by dragging.
- The left tool rail selects the active transform tool.
- The World Outliner selects the scene's three mesh objects.

## Current limits

This is an in-progress native editor viewport, not a finished Unreal Engine replacement. Physics, collision, model-file import, scene save/load, production material editing, advanced lighting, and a full asset pipeline are not yet implemented.
