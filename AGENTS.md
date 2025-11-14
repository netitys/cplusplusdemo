This is a C++ project. For each task, write both unit and integration tests.
Use CMake as the build system.
Manage dependencies with FetchContent in CMake.
Use GoogleTest for all tests.
Source files go in `src/`. Test files go in `tests/`.
To build the project, run:

```
cmake -S . -B build
cmake --build build
```

To run tests, run:

```
ctest --test-dir build
```

Create the directories you need to complete your tasks or what you deem best considering coding best practices.

After all else is done, run the app itself.
