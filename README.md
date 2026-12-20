# Beyond the Gate

An atmospheric 3D exploration project built with **C++ and OpenGL**, bringing together interactive objects, lighting, shadows, and environmental effects.

Developed for the Computer Graphics course at the Technical University of Cluj-Napoca.

![Front view of the Victorian-style house in Beyond the Gate](docs/screenshots/house_front_view.png)

## About the Project

Beyond the Gate explores the idea of a house as a place of memory: a familiar space that remains after the people who once brought it to life are gone.

Inspired by the feeling of visiting my grandparents' home, the scene combines a Victorian-style house with a surrounding valley, vegetation, water, and everyday objects. Its warm colors and quiet atmosphere invite slow exploration rather than a predefined sequence of objectives.

The project connects my interest in visual storytelling with the technical work of preparing 3D assets in Blender and implementing a real-time rendering pipeline in OpenGL.

## Features

- **Manual exploration** with keyboard movement and mouse-controlled camera orientation.
- **Automatic camera tour** through five keyframes, using smooth interpolation.
- **Interactive objects:** an animated entrance door, gate, and gramophone with a rotating record and music playback.
- **Lighting:** a directional sunlight source and three individually switchable indoor point lights.
- **Directional shadows** using a 4096 × 4096 shadow map and 5 × 5 PCF filtering.
- **Materials and textures** loaded from OBJ/MTL assets, including material-color fallback when textures are absent.
- **Transparent windows and water**, with cubemap-based sky reflections on the water.
- **Alpha-cutout vegetation** with matching cutouts in the shadow pass.
- **Environmental effects:** distance-based fog and a 900-particle rain system.
- **Rendering modes:** solid, wireframe, points, and a depth-map visualization.
- **Movement constraints** based on map boundaries and terrain height.

## Technologies

| Area | Technologies |
| --- | --- |
| Programming | C++, GLSL |
| Graphics | OpenGL 4.1 Core |
| Window and input | GLFW |
| OpenGL function loading | GLEW |
| Mathematics | GLM |
| Model loading | tinyobjloader |
| Image loading | stb_image |
| Audio | miniaudio |
| Asset preparation | Blender |
| Development | Visual Studio |
| Large assets | Git LFS |

## My Contribution

I developed the scene composition, interaction logic, animations, and rendering features using the course's OpenGL laboratory framework as a starting point.

My work included:

- Adapting and preparing third-party assets in Blender, correcting face orientation, adjusting materials and UV mapping, and exporting components separately for animation.
- Integrating OBJ/MTL models, textures, and material properties into the application.
- Implementing lighting, shadow mapping, transparency, fog, rain, and water reflections.
- Connecting proximity-based interactions to animated objects, light switches, and audio playback.
- Building the camera tour and terrain-height checks.
- Testing the scene and resolving visual issues involving normals, shadows, and transparent surfaces.

The project combines my implementation and scene preparation with third-party assets and libraries, acknowledged below.

## Controls

| Input | Action |
| --- | --- |
| W / A / S / D | Move the camera |
| Left Shift + movement | Move faster |
| Hold right mouse button and move mouse | Look around |
| T | Start or stop the automatic camera tour |
| F | Open or close the nearby entrance door or gate |
| L | Toggle the light associated with the nearest nearby switch |
| P | Start or stop the nearby gramophone |
| J / K | Rotate the sunlight direction |
| G | Toggle fog |
| R | Toggle rain |
| 1 | Solid rendering |
| 2 | Wireframe rendering |
| 3 | Point rendering |
| M | Toggle depth-map visualization |
| Escape | Close the application |

Door, gate, light-switch, and gramophone interactions require the camera to be close to the corresponding interaction point.

## Building and Running

### Requirements

- Windows with Visual Studio and the C++ desktop development tools.
- MSVC v143 toolset and a compatible Windows SDK.
- A graphics driver supporting OpenGL 4.1 Core.
- Git LFS to download the 3D model files.

The Visual Studio project includes configuration for the dependencies in `OpenGL_dev_libs`.

### Download

Clone the repository with Git LFS enabled:

```bash
git lfs install
git clone https://github.com/teslovangeorgiana113-creator/beyond_the_gate.git
cd beyond_the_gate
git lfs pull
```

### Build

1. Open `lab2.sln` in Visual Studio.
2. Select **Release | x64**.
3. Build the solution.
4. Run the application with the repository root as its working directory.

In Visual Studio, the working directory can be set under:

**Project Properties → Configuration Properties → Debugging → Working Directory**

Use:

```text
$(ProjectDir)
```

Keep the `objects`, `shaders`, `skybox`, and `audio` folders in their original locations, as the application uses relative resource paths.

The solution retains its original laboratory project name, `lab2`.

## Project Structure

- `main.cpp` — application setup, input handling, interactions, animations, and rendering passes.
- `Camera.*` — camera movement and orientation.
- `CameraTour.hpp` — automatic camera-tour interpolation.
- `Model3D.*` — OBJ/MTL loading, texture reuse, transparent geometry, and height queries.
- `Mesh.*` — mesh buffers, materials, and drawing.
- `Shader.*` — shader compilation and linking.
- `SkyBox.*` — skybox geometry and cubemap loading.
- `objects/` — models, materials, and textures.
- `shaders/` — GLSL shader programs.
- `skybox/` — cubemap images.
- `audio/` — audio resources.
- `OpenGL_dev_libs/` — bundled graphics dependencies.

## Current Limitations

- Camera constraints cover terrain height and map boundaries; they do not provide general collision detection against walls or furniture.
- Shadows are generated for the directional light, not for the indoor point lights.
- Water reflects the static skybox rather than the surrounding scene dynamically.
- Transparent surfaces use an approximate sorting approach and may show ordering artifacts.
- Rain does not simulate splashes or water accumulation.

## What I Learned

This project helped me understand how asset preparation and rendering decisions affect each other.

The most challenging parts involved correcting normals, preserving materials during export, separating animated components, tuning shadow bias, and choosing the drawing order for transparent surfaces.

It also gave me experience combining several graphics techniques into one interactive scene with a consistent atmosphere.

## More Screenshots

[Explore the screenshot gallery](docs/screenshots)

## Acknowledgements

- **UTCN Computer Graphics course materials and laboratory framework** — the starting point for the application and rendering concepts.
- **Blend Swap** — third-party Blender models, including the Victorian-style house adapted for the scene.
- **Poly Haven** — graphical assets and textures.
- **GLFW, GLEW, GLM, tinyobjloader, stb_image, and miniaudio** — libraries used by the application.

Third-party code and assets remain subject to their respective licenses. This repository does not claim ownership of those resources.
