# Architecture scheme

![Scheme](architecture.svg)

# Architecture Contract

## 1. Shared utils

Shared utils contains concepts and type traits which are not presented in the standard library.

## 2. Maths

Maths contains basic mathematical types and algorithms which are not specific to the computational geometry.

## 3. Domain

Domain contains computational geometry types, algorithms and algorithm-specific data structures.

Domain may depend on the C++ standard library, `maths` and `shared_utils`.

Domain must not depend on Qt, `application`, `presentation`, `render` or `ui`.
Domain must not depend on Qt, `application`, `presentation`, `render` or `ui`.

## 4. Application

Application coordinates application use cases and depends on `domain`.

Application must not depend on Qt, `presentation`, `render` or `ui`.

## 5. Presentation

Presentation uses the MVP pattern with Passive View.

Presenters coordinate user interactions and use `application` use cases. View contracts must not expose Qt types.

Presentation must not depend on Qt widgets, OpenGL, `render` or `ui`.

## 6. Render

Render module provides the rendering interface (`render`) and selects the graphics backend (Vulkan or OpenGL), defining `render implementation` CMake alias at build time.

`render` declares functions that are implemented by concrete backend implementations (such as `opengl` and `vulkan`).

`render backend` provides backend-agnostic graphics geometry calculations so they can be shared across concrete backend implementations.

Render module must not depend on `domain`, `application`, `presentation` or `ui` and should avoid depending on `maths`.

`render` must not depend on `render backend`, `render implementation` or any concrete graphics backend.

## 7. UI

UI implements View contracts using Qt and `render interface`.

Qt-specific event handling, widgets and painting belong to this layer.

UI depends on `render interface` and must not depend on `render` or concrete graphics backend.

## 8. App

App creates concrete objects, injects dependencies and registers application tabs. It is the designated place where concrete implementations are wired together.

App directly or transitively depends on all targets except testing. App must not reference any symbols, headers or targets from the `render` module; it only links against `render implementation`.

## 9. Testing

All handwritten production code is in the scope of automated testing.

Coverage reports must include project production code and exclude generated code and third-party implementation code.

Coverage and behavioral correctness are separate requirements.
