# arch-lightning: minimal C++ driver for controlling RGB devices without needless software

For now a hobby project :)

## Building & Running

1. Configure the compiler
```shell
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
```

2. Compile and build the project
```shell
cmake --build build
```

3. Install the executable and udev rules
```shell
sudo cmake --install build
```

4. Run the program
```shell
arch-lightning list
```

TODO:
- Basic control of static RGB lighting on Apex 9 TKL (reverse engineering **SteelSeries GG** app) – **Completed**
- Basic project scaffolding for expandability later on – **Completed**
- Add JSON config – **Completed**
- Add Razer DeathAdder V2 support – **Completed**
- Add support for looping animations
- Add reactive keys, if possible
