# AGENTS.md

## State of the repo

Blank slate — only `CLAUDE.md` exists. No source code, build system, test runner, dependencies, or CI.

## Guidance

- Do **not** assume a tech stack, language, framework, or project layout. Ask the user.
- The existing `CLAUDE.md` contains general behavioral guidelines (already injected as system instructions). No need to re-read it.
- Before writing any code, establish: language, package manager, build/test/lint toolchain, and project structure.

## Development workflow

- **Editor**: VS Code on Windows, Remote - SSH extension to connect to Ubuntu VM
- **Code location**: on the Ubuntu VM filesystem (accessed via Remote SSH)
- **Build & run**: all on the Ubuntu VM terminal (CMake + ament_cmake in VM)
- **Simulation**: Gazebo runs inside the same Ubuntu VM
- **No cross-compilation needed** — code lives, builds, and runs in the same VM
